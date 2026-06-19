# ESP32-S31-Korvo-1 Camera Preview

This branch turns the LVGL base project into a live camera preview for the
ESP32-S31-Korvo-1 V1.1 board.

## Branches

- `base`: LVGL display base project.
- `cam`: OV3660 DVP camera capture shown on the 800x480 RGB LCD through LVGL.

## What The App Does

- Initializes the official `espressif/esp32_s31_korvo_1` BSP.
- Starts the onboard OV3660 DVP camera through `bsp_camera_start()`.
- Opens the BSP V4L2 device (`BSP_CAMERA_DEVICE`) and uses MMAP double buffering.
- Displays RGB565 camera frames on an LVGL canvas.
- Uses PPA scale/rotate support when available, matching the BSP camera rotation.
- Prints periodic preview logs with FPS, total frames, and dropped-frame count.

## Build And Flash

ESP32-S31 currently uses the ESP-IDF preview target, so keep `--preview` in the
commands when using an ESP-IDF master or preview install.

```powershell
cmd /c "cd /d D:\Espressif\frameworks\esp-idf-master && export.bat && cd /d C:\Users\user\Documents\esp32s1 && idf.py --preview build"
cmd /c "cd /d D:\Espressif\frameworks\esp-idf-master && export.bat && cd /d C:\Users\user\Documents\esp32s1 && idf.py --preview -p COM4 flash monitor"
```

Useful serial log markers:

```text
Camera format: 640x480 RGBR
LCD ready: 800x480
Camera stream started
Preview alive: fps=...
```
