# ESP32-S31-Korvo-1 LVGL Benchmark

这是面向 `ESP32-S31-Korvo-1 V1.1` 的 ESP-IDF + LVGL 显示工程，使用 Espressif 官方 BSP：

- `espressif/esp32_s31_korvo_1`
- `espressif/esp_lvgl_port`

LCD、触摸、RGB 时序和 IO 均由官方 BSP 初始化，应用层运行 LVGL 官方 benchmark demo。

## 当前交付状态

- ESP-IDF: `D:\Espressif\frameworks\esp-idf-master`
- Target: `esp32s31`
- Serial port: `COM4`
- Build: passed
- Flash: passed
- Boot: LCD `800x480` 初始化成功，GT1151 触摸识别成功
- LVGL demo: official benchmark

已验证没有以下异常：

- `Not enough memory`
- `Rebooting`
- `assert failed`
- `Guru Meditation`
- `no valid measurements`

## 性能配置

当前交付版采用稳定性能配置：

```c
.buffer_size = BSP_LCD_H_RES * 50,
.double_buffer = false,
.flags = {
    .buff_dma = true,
    .buff_spiram = false,
    .sw_rotate = false,
},
```

关键配置：

- `CONFIG_LV_DEF_REFR_PERIOD=16`
- `CONFIG_LV_USE_SYSMON=y`
- `CONFIG_LV_USE_PERF_MONITOR=y`
- `CONFIG_LV_USE_DEMO_BENCHMARK=y`
- `CONFIG_COMPILER_OPTIMIZATION_PERF=y`
- `CONFIG_LV_MEM_SIZE_KILOBYTES=256`
- `CONFIG_LV_DRAW_LAYER_SIMPLE_BUF_SIZE=49152`
- `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`

尝试过内部 DMA 50 行双缓冲和 RGB bounce buffer，但这两种方案都会因为内部 DMA 内存不足导致启动断言复位，因此未作为交付配置。

## Benchmark 结果

最终烧录版本完整跑完一轮 LVGL benchmark：

```text
LVGL benchmark summary: scenes=16, avg_fps=25, avg_cpu=82%, avg_render=37ms, avg_flush=5ms
```

部分场景结果：

```text
Empty screen: fps=32
Single rectangle: fps=49
Multiple rectangles: fps=48
Multiple RGB images: fps=34
Multiple arcs: fps=48
Containers: fps=34
Widgets demo: fps=6
```

官方 BSP 的 RGB 时序为 `800x480 @ 18 MHz`。轻量场景已经能接近或超过该 benchmark 的刷新调度上限，复杂文本、透明层和 widgets 场景仍然主要受 LVGL 软件渲染开销限制。

## 常用命令

ESP32-S31 当前使用 ESP-IDF master / v6.2 preview target，命令需要带 `--preview`。

```powershell
cmd /c "cd /d D:\Espressif\frameworks\esp-idf-master && export.bat && cd /d C:\Users\user\Documents\esp32s1 && idf.py --preview build"
cmd /c "cd /d D:\Espressif\frameworks\esp-idf-master && export.bat && cd /d C:\Users\user\Documents\esp32s1 && idf.py --preview -p COM4 flash"
```

Windows 控制台如果出现编码问题，可先执行：

```powershell
$env:PYTHONUTF8=1
chcp 65001
```
