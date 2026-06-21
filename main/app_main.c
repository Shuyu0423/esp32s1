#include <stdio.h>
#include <string.h>
#include <dirent.h>

#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "app/lvgl_user.h"

/* LVGL file system port */
extern void lv_port_fs_init(void);

static const char *TAG = "lvgl_gui";

/* Test: list SD card directory contents */
static void list_sdcard_dir(const char *path)
{
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "/sdcard/%s", path);

    DIR *d = opendir(full_path);
    if (!d) {
        ESP_LOGE(TAG, "Failed to open dir: %s", full_path);
        return;
    }

    ESP_LOGI(TAG, "=== Directory: %s ===", path);
    struct dirent *entry;
    int count = 0;
    while ((entry = readdir(d)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        ESP_LOGI(TAG, "  [%c] %s", entry->d_type == DT_DIR ? 'D' : 'F', entry->d_name);
        count++;
    }
    closedir(d);
    ESP_LOGI(TAG, "  Total: %d items", count);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting LVGL GUI application");

    /* Mount SD card */
    ESP_LOGI(TAG, "Mounting SD card...");
    esp_err_t sd_ret = bsp_sdcard_mount();
    if (sd_ret == ESP_OK) {
        ESP_LOGI(TAG, "SD card mounted at /sdcard");
        /* List SD card contents */
        list_sdcard_dir("");
        list_sdcard_dir("note");
        list_sdcard_dir("PICTURE");
        list_sdcard_dir("PICTURE/BOOK");
        list_sdcard_dir("PICTURE/PNG");
    } else {
        ESP_LOGE(TAG, "SD card mount failed: %s (0x%x)", esp_err_to_name(sd_ret), sd_ret);
    }

    /* Initialize BSP display */
    lv_display_t *display = bsp_display_start();
    assert(display != NULL);

    esp_err_t ret = bsp_display_backlight_on();
    if (ret != ESP_OK && ret != ESP_ERR_NOT_SUPPORTED) {
        ESP_LOGW(TAG, "Failed to enable backlight: %s", esp_err_to_name(ret));
    }

    ESP_LOGI(TAG, "Display initialized: %dx%d", BSP_LCD_H_RES, BSP_LCD_V_RES);

    /* Initialize LVGL file system port (after SD card is mounted) */
    if (sd_ret == ESP_OK) {
        lv_port_fs_init();
    }

    /* Lock display and launch GUI */
    bsp_display_lock(0);
    Root_Interfaces();
    bsp_display_unlock();

    ESP_LOGI(TAG, "GUI started, entering main loop");

    /* Main loop - keep the display task running */
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
