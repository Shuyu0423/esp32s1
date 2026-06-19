#include <fcntl.h>
#include <inttypes.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "bsp/esp-bsp.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_private/esp_cache_private.h"
#include "esp_video_device.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "linux/videodev2.h"
#include "lvgl.h"

#if SOC_PPA_SUPPORTED
#include "driver/ppa.h"
#endif

#define CAMERA_BUFFER_COUNT 2
#define CAMERA_TASK_STACK_SIZE (5 * 1024)
#define CAMERA_TASK_PRIORITY 6
#define ALIGN_UP(num, align) (((num) + ((align) - 1)) & ~((align) - 1))

typedef struct {
    uint8_t *addr;
    size_t len;
} camera_buffer_t;

typedef struct {
    int fd;
    uint32_t width;
    uint32_t height;
    uint32_t pixfmt;
    lv_color_format_t lv_fmt;
    size_t cache_align;
    size_t display_buf_size;
    uint8_t *display_buf[CAMERA_BUFFER_COUNT];
    camera_buffer_t capture_buf[CAMERA_BUFFER_COUNT];
    lv_obj_t *canvas;
    atomic_uint_fast32_t frames;
    atomic_uint_fast32_t dropped;
#if SOC_PPA_SUPPORTED
    ppa_client_handle_t ppa;
#endif
} camera_preview_t;

static const char *TAG = "korvo_cam";
static camera_preview_t s_preview = {
    .fd = -1,
};

static void fourcc_to_str(uint32_t fourcc, char out[5])
{
    out[0] = (char)(fourcc & 0xff);
    out[1] = (char)((fourcc >> 8) & 0xff);
    out[2] = (char)((fourcc >> 16) & 0xff);
    out[3] = (char)((fourcc >> 24) & 0xff);
    out[4] = '\0';
}

static lv_color_format_t lvgl_fmt_from_v4l2(uint32_t pixfmt)
{
    if (pixfmt == V4L2_PIX_FMT_RGB565X) {
        return LV_COLOR_FORMAT_RGB565_SWAPPED;
    }
    if (pixfmt != V4L2_PIX_FMT_RGB565) {
        char fourcc[5];
        fourcc_to_str(pixfmt, fourcc);
        ESP_LOGW(TAG, "Unexpected pixel format %s; treating it as RGB565", fourcc);
    }
    return LV_COLOR_FORMAT_RGB565;
}

static esp_err_t create_display(void)
{
    lv_display_t *display = bsp_display_start();
    ESP_RETURN_ON_FALSE(display != NULL, ESP_FAIL, TAG, "BSP display start failed");

    esp_err_t ret = bsp_display_backlight_on();
    if (ret != ESP_OK && ret != ESP_ERR_NOT_SUPPORTED) {
        ESP_RETURN_ON_ERROR(ret, TAG, "Failed to enable display backlight");
    }

    ESP_RETURN_ON_FALSE(bsp_display_lock(0), ESP_ERR_TIMEOUT, TAG, "LVGL lock timeout");
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_black(), 0);
    s_preview.canvas = lv_canvas_create(lv_screen_active());
    lv_canvas_set_buffer(s_preview.canvas, s_preview.display_buf[0], BSP_LCD_H_RES, BSP_LCD_V_RES, s_preview.lv_fmt);
    lv_obj_center(s_preview.canvas);
    bsp_display_unlock();

    ESP_LOGI(TAG, "LCD ready: %dx%d", BSP_LCD_H_RES, BSP_LCD_V_RES);
    return ESP_OK;
}

static esp_err_t open_camera(void)
{
    ESP_RETURN_ON_ERROR(bsp_camera_start(NULL), TAG, "Camera BSP init failed");

    s_preview.fd = open(BSP_CAMERA_DEVICE, O_RDONLY);
    ESP_RETURN_ON_FALSE(s_preview.fd >= 0, ESP_FAIL, TAG, "Open %s failed", BSP_CAMERA_DEVICE);

    struct v4l2_capability cap = {0};
    ESP_RETURN_ON_FALSE(ioctl(s_preview.fd, VIDIOC_QUERYCAP, &cap) == 0, ESP_FAIL, TAG, "VIDIOC_QUERYCAP failed");
    ESP_LOGI(TAG, "Camera driver=%s card=%s bus=%s", cap.driver, cap.card, cap.bus_info);

    struct v4l2_format fmt = {
        .type = V4L2_BUF_TYPE_VIDEO_CAPTURE,
    };
    ESP_RETURN_ON_FALSE(ioctl(s_preview.fd, VIDIOC_G_FMT, &fmt) == 0, ESP_FAIL, TAG, "VIDIOC_G_FMT failed");

    s_preview.width = fmt.fmt.pix.width;
    s_preview.height = fmt.fmt.pix.height;
    s_preview.pixfmt = fmt.fmt.pix.pixelformat;
    s_preview.lv_fmt = lvgl_fmt_from_v4l2(s_preview.pixfmt);

    char fourcc[5];
    fourcc_to_str(s_preview.pixfmt, fourcc);
    ESP_LOGI(TAG, "Camera format: %" PRIu32 "x%" PRIu32 " %s", s_preview.width, s_preview.height, fourcc);

#if defined(BSP_CAMERA_VFLIP) && defined(BSP_CAMERA_HFLIP)
    struct v4l2_ext_control control[1] = {0};
    struct v4l2_ext_controls controls = {
        .ctrl_class = V4L2_CID_USER_CLASS,
        .count = 1,
        .controls = control,
    };

    control[0].id = V4L2_CID_VFLIP;
    control[0].value = BSP_CAMERA_VFLIP;
    if (ioctl(s_preview.fd, VIDIOC_S_EXT_CTRLS, &controls) != 0) {
        ESP_LOGW(TAG, "VFLIP control is not available");
    }

    control[0].id = V4L2_CID_HFLIP;
    control[0].value = BSP_CAMERA_HFLIP;
    if (ioctl(s_preview.fd, VIDIOC_S_EXT_CTRLS, &controls) != 0) {
        ESP_LOGW(TAG, "HFLIP control is not available");
    }
#endif

    return ESP_OK;
}

static esp_err_t allocate_buffers(void)
{
    ESP_RETURN_ON_ERROR(esp_cache_get_alignment(MALLOC_CAP_SPIRAM, &s_preview.cache_align),
                        TAG, "Failed to get PSRAM cache alignment");

    s_preview.display_buf_size = ALIGN_UP(BSP_LCD_H_RES * BSP_LCD_V_RES * sizeof(uint16_t),
                                          s_preview.cache_align);
    for (int i = 0; i < CAMERA_BUFFER_COUNT; i++) {
        s_preview.display_buf[i] = heap_caps_aligned_calloc(s_preview.cache_align, 1,
                                                            s_preview.display_buf_size,
                                                            MALLOC_CAP_SPIRAM);
        ESP_RETURN_ON_FALSE(s_preview.display_buf[i] != NULL, ESP_ERR_NO_MEM,
                            TAG, "Failed to allocate display buffer %d", i);
    }

    struct v4l2_requestbuffers req = {
        .count = CAMERA_BUFFER_COUNT,
        .type = V4L2_BUF_TYPE_VIDEO_CAPTURE,
        .memory = V4L2_MEMORY_MMAP,
    };
    ESP_RETURN_ON_FALSE(ioctl(s_preview.fd, VIDIOC_REQBUFS, &req) == 0, ESP_FAIL, TAG, "VIDIOC_REQBUFS failed");
    ESP_RETURN_ON_FALSE(req.count >= CAMERA_BUFFER_COUNT, ESP_ERR_NO_MEM, TAG, "Camera did not allocate enough buffers");

    for (int i = 0; i < CAMERA_BUFFER_COUNT; i++) {
        struct v4l2_buffer buf = {
            .type = V4L2_BUF_TYPE_VIDEO_CAPTURE,
            .memory = V4L2_MEMORY_MMAP,
            .index = i,
        };
        ESP_RETURN_ON_FALSE(ioctl(s_preview.fd, VIDIOC_QUERYBUF, &buf) == 0, ESP_FAIL, TAG, "VIDIOC_QUERYBUF %d failed", i);

        s_preview.capture_buf[i].len = buf.length;
        s_preview.capture_buf[i].addr = mmap(NULL, buf.length, PROT_READ | PROT_WRITE,
                                             MAP_SHARED, s_preview.fd, buf.m.offset);
        ESP_RETURN_ON_FALSE(s_preview.capture_buf[i].addr != MAP_FAILED, ESP_ERR_NO_MEM, TAG, "mmap buffer %d failed", i);
        ESP_RETURN_ON_FALSE(ioctl(s_preview.fd, VIDIOC_QBUF, &buf) == 0, ESP_FAIL, TAG, "VIDIOC_QBUF %d failed", i);
    }

    ESP_LOGI(TAG, "Buffers ready: capture=%u, display=%u bytes",
             (unsigned)s_preview.capture_buf[0].len, (unsigned)s_preview.display_buf_size);
    return ESP_OK;
}

#if SOC_PPA_SUPPORTED
static void calc_aspect_fit(uint32_t src_w, uint32_t src_h, uint32_t dst_w, uint32_t dst_h,
                            uint32_t *out_w, uint32_t *out_h)
{
    const uint64_t scaled_h = ((uint64_t)dst_w * src_h) / src_w;
    if (scaled_h <= dst_h) {
        *out_w = dst_w;
        *out_h = (uint32_t)scaled_h;
    } else {
        *out_h = dst_h;
        *out_w = (uint32_t)(((uint64_t)dst_h * src_w) / src_h);
    }
}

static esp_err_t init_ppa(void)
{
    ppa_client_config_t cfg = {
        .oper_type = PPA_OPERATION_SRM,
    };
    ESP_RETURN_ON_ERROR(ppa_register_client(&cfg, &s_preview.ppa), TAG, "PPA register failed");
    ESP_LOGI(TAG, "PPA scale/rotate path enabled");
    return ESP_OK;
}

static esp_err_t render_frame(uint8_t *camera_buf, uint8_t buf_index, uint32_t *out_w, uint32_t *out_h)
{
    ppa_srm_rotation_angle_t rotation = PPA_SRM_ROTATION_ANGLE_0;
    uint32_t fit_src_w = s_preview.width;
    uint32_t fit_src_h = s_preview.height;

    switch (BSP_CAMERA_ROTATION) {
    case 90:
        rotation = PPA_SRM_ROTATION_ANGLE_90;
        fit_src_w = s_preview.height;
        fit_src_h = s_preview.width;
        break;
    case 180:
        rotation = PPA_SRM_ROTATION_ANGLE_180;
        break;
    case 270:
        rotation = PPA_SRM_ROTATION_ANGLE_270;
        fit_src_w = s_preview.height;
        fit_src_h = s_preview.width;
        break;
    default:
        break;
    }

    calc_aspect_fit(fit_src_w, fit_src_h, BSP_LCD_H_RES, BSP_LCD_V_RES, out_w, out_h);

    ppa_srm_oper_config_t cfg = {
        .in.buffer = camera_buf,
        .in.pic_w = s_preview.width,
        .in.pic_h = s_preview.height,
        .in.block_w = s_preview.width,
        .in.block_h = s_preview.height,
        .in.srm_cm = PPA_SRM_COLOR_MODE_RGB565,
        .out.buffer = s_preview.display_buf[buf_index],
        .out.buffer_size = s_preview.display_buf_size,
        .out.pic_w = *out_w,
        .out.pic_h = *out_h,
        .out.srm_cm = PPA_SRM_COLOR_MODE_RGB565,
        .rotation_angle = rotation,
        .scale_x = (rotation == PPA_SRM_ROTATION_ANGLE_90 || rotation == PPA_SRM_ROTATION_ANGLE_270)
                   ? (float)(*out_h) / s_preview.width
                   : (float)(*out_w) / s_preview.width,
        .scale_y = (rotation == PPA_SRM_ROTATION_ANGLE_90 || rotation == PPA_SRM_ROTATION_ANGLE_270)
                   ? (float)(*out_w) / s_preview.height
                   : (float)(*out_h) / s_preview.height,
        .mode = PPA_TRANS_MODE_BLOCKING,
    };
    return ppa_do_scale_rotate_mirror(s_preview.ppa, &cfg);
}
#else
static esp_err_t render_frame(uint8_t *camera_buf, uint8_t buf_index, uint32_t *out_w, uint32_t *out_h)
{
    *out_w = s_preview.width;
    *out_h = s_preview.height;
    memcpy(s_preview.display_buf[buf_index], camera_buf,
           MIN(s_preview.capture_buf[buf_index].len, s_preview.display_buf_size));
    return ESP_OK;
}
#endif

static void update_canvas(uint8_t buf_index, uint32_t width, uint32_t height)
{
    if (bsp_display_lock(10)) {
        lv_canvas_set_buffer(s_preview.canvas, s_preview.display_buf[buf_index], width, height, s_preview.lv_fmt);
        lv_obj_center(s_preview.canvas);
        lv_obj_invalidate(s_preview.canvas);
        bsp_display_unlock();
    } else {
        atomic_fetch_add(&s_preview.dropped, 1);
    }
}

static void camera_stream_task(void *arg)
{
    (void)arg;

    const int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(s_preview.fd, VIDIOC_STREAMON, &type) != 0) {
        ESP_LOGE(TAG, "VIDIOC_STREAMON failed");
        vTaskDelete(NULL);
    }

    ESP_LOGI(TAG, "Camera stream started");
    int64_t last_log_ms = esp_log_timestamp();
    uint32_t last_frames = 0;

    while (true) {
        struct v4l2_buffer buf = {
            .type = V4L2_BUF_TYPE_VIDEO_CAPTURE,
            .memory = V4L2_MEMORY_MMAP,
        };

        if (ioctl(s_preview.fd, VIDIOC_DQBUF, &buf) != 0) {
            ESP_LOGW(TAG, "VIDIOC_DQBUF failed; retrying");
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        if ((buf.flags & V4L2_BUF_FLAG_DONE) == 0) {
            atomic_fetch_add(&s_preview.dropped, 1);
        } else {
            uint32_t out_w = s_preview.width;
            uint32_t out_h = s_preview.height;
            if (render_frame(s_preview.capture_buf[buf.index].addr, buf.index, &out_w, &out_h) == ESP_OK) {
                update_canvas(buf.index, out_w, out_h);
                atomic_fetch_add(&s_preview.frames, 1);
            } else {
                atomic_fetch_add(&s_preview.dropped, 1);
            }
        }

        if (ioctl(s_preview.fd, VIDIOC_QBUF, &buf) != 0) {
            ESP_LOGE(TAG, "VIDIOC_QBUF failed");
            break;
        }

        const int64_t now_ms = esp_log_timestamp();
        if (now_ms - last_log_ms >= 3000) {
            const uint32_t frames = atomic_load(&s_preview.frames);
            const uint32_t fps = (frames - last_frames) * 1000 / (uint32_t)(now_ms - last_log_ms);
            ESP_LOGI(TAG, "Preview alive: fps=%" PRIu32 ", frames=%" PRIu32 ", dropped=%" PRIu32,
                     fps, frames, (uint32_t)atomic_load(&s_preview.dropped));
            last_frames = frames;
            last_log_ms = now_ms;
        }
    }

    ioctl(s_preview.fd, VIDIOC_STREAMOFF, &type);
    vTaskDelete(NULL);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32-S31-Korvo-1 camera preview");

    ESP_ERROR_CHECK(open_camera());
    ESP_ERROR_CHECK(allocate_buffers());
#if SOC_PPA_SUPPORTED
    ESP_ERROR_CHECK(init_ppa());
#endif
    ESP_ERROR_CHECK(create_display());

    BaseType_t ok = xTaskCreatePinnedToCore(camera_stream_task, "camera_stream",
                                            CAMERA_TASK_STACK_SIZE, NULL,
                                            CAMERA_TASK_PRIORITY, NULL, 0);
    ESP_ERROR_CHECK(ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
