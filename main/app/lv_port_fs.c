/**
 * @file lv_port_fs.c
 * @brief LVGL file system port for ESP32 FATFS (SD card)
 *
 * Registers an LVGL file system driver using letter 'S' that maps to /sdcard/
 * Uses standard C file I/O which ESP-IDF redirects to FATFS
 */

#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>

static const char *TAG = "lv_port_fs";

#define SD_MOUNT_POINT "/sdcard"

/* File open callback */
static void *fs_open_cb(lv_fs_drv_t *drv, const char *path, lv_fs_mode_t mode)
{
    (void)drv;
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", SD_MOUNT_POINT, path);

    const char *flags = "rb";
    if (mode == LV_FS_MODE_WR)
        flags = "wb";
    else if (mode == (LV_FS_MODE_WR | LV_FS_MODE_RD))
        flags = "rb+";

    FILE *f = fopen(full_path, flags);
    if (!f) {
        ESP_LOGW(TAG, "Open failed: %s (errno=%d)", full_path, errno);
    }
    return (void *)f;
}

/* File close callback */
static lv_fs_res_t fs_close_cb(lv_fs_drv_t *drv, void *file_p)
{
    (void)drv;
    fclose((FILE *)file_p);
    return LV_FS_RES_OK;
}

/* File read callback */
static lv_fs_res_t fs_read_cb(lv_fs_drv_t *drv, void *file_p, void *buf, uint32_t btr, uint32_t *br)
{
    (void)drv;
    *br = fread(buf, 1, btr, (FILE *)file_p);
    return LV_FS_RES_OK;
}

/* File write callback */
static lv_fs_res_t fs_write_cb(lv_fs_drv_t *drv, void *file_p, const void *buf, uint32_t btw, uint32_t *bw)
{
    (void)drv;
    *bw = fwrite(buf, 1, btw, (FILE *)file_p);
    return LV_FS_RES_OK;
}

/* File seek callback */
static lv_fs_res_t fs_seek_cb(lv_fs_drv_t *drv, void *file_p, uint32_t pos, lv_fs_whence_t whence)
{
    (void)drv;
    int origin;
    switch (whence) {
    case LV_FS_SEEK_SET: origin = SEEK_SET; break;
    case LV_FS_SEEK_CUR: origin = SEEK_CUR; break;
    case LV_FS_SEEK_END: origin = SEEK_END; break;
    default: return LV_FS_RES_INV_PARAM;
    }
    int res = fseek((FILE *)file_p, (long)pos, origin);
    return (res == 0) ? LV_FS_RES_OK : LV_FS_RES_FS_ERR;
}

/* File tell callback */
static lv_fs_res_t fs_tell_cb(lv_fs_drv_t *drv, void *file_p, uint32_t *pos_p)
{
    (void)drv;
    long pos = ftell((FILE *)file_p);
    if (pos < 0) return LV_FS_RES_FS_ERR;
    *pos_p = (uint32_t)pos;
    return LV_FS_RES_OK;
}

/* Directory open callback */
static void *fs_dir_open_cb(lv_fs_drv_t *drv, const char *path)
{
    (void)drv;
    char full_path[512];
    if (path[0] == '\0') {
        snprintf(full_path, sizeof(full_path), "%s", SD_MOUNT_POINT);
    } else {
        snprintf(full_path, sizeof(full_path), "%s/%s", SD_MOUNT_POINT, path);
    }

    DIR *d = opendir(full_path);
    if (!d) {
        ESP_LOGW(TAG, "Dir open failed: %s", full_path);
    }
    return (void *)d;
}

/* Directory read callback */
static lv_fs_res_t fs_dir_read_cb(lv_fs_drv_t *drv, void *rddir_p, char *fn, uint32_t fn_len)
{
    (void)drv;
    DIR *d = (DIR *)rddir_p;
    struct dirent *entry;

    while (1) {
        entry = readdir(d);
        if (!entry) {
            fn[0] = '\0';
            return LV_FS_RES_OK;
        }
        /* Skip . and .. */
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        /* Add '/' prefix for directories */
        if (entry->d_type == DT_DIR) {
            snprintf(fn, fn_len, "/%s", entry->d_name);
        } else {
            snprintf(fn, fn_len, "%s", entry->d_name);
        }
        return LV_FS_RES_OK;
    }
}

/* Directory close callback */
static lv_fs_res_t fs_dir_close_cb(lv_fs_drv_t *drv, void *rddir_p)
{
    (void)drv;
    closedir((DIR *)rddir_p);
    return LV_FS_RES_OK;
}

/* Register the file system driver */
void lv_port_fs_init(void)
{
    static lv_fs_drv_t fs_drv;
    lv_fs_drv_init(&fs_drv);

    fs_drv.letter = 'S';
    fs_drv.open_cb = fs_open_cb;
    fs_drv.close_cb = fs_close_cb;
    fs_drv.read_cb = fs_read_cb;
    fs_drv.write_cb = fs_write_cb;
    fs_drv.seek_cb = fs_seek_cb;
    fs_drv.tell_cb = fs_tell_cb;
    fs_drv.dir_open_cb = fs_dir_open_cb;
    fs_drv.dir_read_cb = fs_dir_read_cb;
    fs_drv.dir_close_cb = fs_dir_close_cb;

    lv_fs_drv_register(&fs_drv);

    ESP_LOGI(TAG, "LVGL FS driver registered (letter='S', mount=%s)", SD_MOUNT_POINT);
}
