#include "bsp/esp-bsp.h"
#include "demos/music/lv_demo_music.h"
#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "korvo_lvgl";

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32-S31-Korvo-1 official BSP display");

    lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl_cfg.task_priority = 6;
    lvgl_cfg.task_max_sleep_ms = 16;
    lvgl_cfg.timer_period_ms = 2;

    const bsp_display_cfg_t cfg = {
        .lvgl_port_cfg = lvgl_cfg,
        .buffer_size = BSP_LCD_H_RES * 50,
        .double_buffer = false,
        .flags = {
            .buff_dma = true,
            .buff_spiram = false,
            .sw_rotate = false,
        },
    };

    lv_display_t *display = bsp_display_start_with_config(&cfg);
    if (display == NULL) {
        ESP_LOGE(TAG, "BSP display start failed");
        return;
    }

    if (bsp_display_lock(0)) {
        ESP_LOGI(TAG, "Starting LVGL music demo");
        lv_demo_music();
        bsp_display_unlock();
    } else {
        ESP_LOGE(TAG, "LVGL lock timeout");
    }
}
