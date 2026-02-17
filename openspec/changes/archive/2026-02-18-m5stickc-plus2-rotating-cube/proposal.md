## Why

M5StickC Plus2 是一款基于 ESP32-PICO-V3-02 的迷你 IoT 开发套件，配备 1.14 英寸 ST7789V2 TFT 显示屏（135x240）。Zephyr 目前已有 M5StickC Plus 的板级支持，但 Plus2 在 SoC（V3-02 vs D4）、电源管理（去除 AXP192）、Flash/PSRAM 容量等方面有显著差异，需要独立的板级定义。本变更为 Plus2 创建 Zephyr 板级支持，并通过一个旋转立方体 demo 验证显示驱动的正确性。

## What Changes

- 新增 M5StickC Plus2 自定义板级定义（基于 ESP32-PICO-V3-02，8MB Flash + 2MB PSRAM）
- 创建设备树（DTS），适配 Plus2 的引脚映射、ST7789V2 显示、IMU、RTC 等外设
- 去除 AXP192 PMIC 相关节点，改用 GPIO 直接控制背光（GPIO27）和电源保持（GPIO4）
- 实现旋转 3D 线框立方体渲染程序，使用纯 Zephyr Display API + 帧缓冲 + 定点数 3D 数学
- 支持通过 Bresenham 算法画线，旋转矩阵 + 透视投影实现 3D 效果

## Capabilities

### New Capabilities
- `board-support`: M5StickC Plus2 的 Zephyr 板级定义，包括 DTS、pinctrl、defconfig、Kconfig
- `display-rendering`: 基于帧缓冲的 3D 线框立方体渲染引擎，包含旋转矩阵、透视投影、Bresenham 画线

### Modified Capabilities
（无已有 capability 需要修改）

## Impact

- **新增文件**：boards/m5stack/m5stickc_plus2/ 目录下的板级定义文件
- **新增文件**：src/main.c 渲染程序、prj.conf、CMakeLists.txt
- **依赖**：Zephyr SDK、ESP32 HAL blobs（west blobs fetch hal_espressif）
- **构建**：使用 west build -b m5stickc_plus2 构建，west flash 烧录
