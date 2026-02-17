## Context

Zephyr RTOS 已经有 M5StickC Plus（ESP32-PICO-D4）的板级支持，位于 `boards/m5stack/m5stickc_plus/`。M5StickC Plus2 使用 ESP32-PICO-V3-02（8MB Flash + 2MB PSRAM），去除了 AXP192 PMIC，改用 GPIO 直接控制电源和背光。显示屏（ST7789V2, 135x240, SPI）的引脚映射与 Plus 相同。

本项目采用 out-of-tree board 方式，板级定义放在项目自己的 `boards/` 目录中，不修改上游 Zephyr 源码。Zephyr 通过 CMake 的 `BOARD_ROOT` 机制支持这种方式。

## Goals / Non-Goals

**Goals:**
- 为 M5StickC Plus2 创建可工作的 Zephyr 板级定义
- 驱动 ST7789V2 显示屏并验证正确性
- 实现一个流畅的 3D 旋转线框立方体 demo
- 正确处理 Plus2 的电源保持（GPIO4）和背光控制（GPIO27）

**Non-Goals:**
- 不支持 Wi-Fi/BT 功能（demo 不需要）
- 不实现音频（SPM1423 麦克风）驱动
- 不实现 IMU 控制立方体旋转（保持简单自动旋转）
- 不追求上游合并（out-of-tree board）
- 不实现实体面渲染（只做线框）

## Decisions

### 1. Out-of-tree board 定义
**选择**：板级文件放在项目 `boards/m5stack/m5stickc_plus2/` 中，通过 CMakeLists.txt 设置 `BOARD_ROOT`。

**替代方案**：直接修改 Zephyr 源码树中的 boards 目录。

**理由**：out-of-tree 方式不污染上游代码，便于独立维护和版本控制。

### 2. SoC 选择 ESP32-PICO-V3-02
**选择**：DTS 引用 `esp32_pico_v3_02.dtsi`，对应 8MB Flash + 2MB PSRAM。

**理由**：Zephyr 已有此 dtsi 文件，直接使用即可。与 Plus 的 `esp32_pico_d4.dtsi`（4MB Flash，无 PSRAM）区别明确。

### 3. 渲染方案：帧缓冲 + 定点数 3D 数学
**选择**：分配 RGB565 帧缓冲（135x240x2 = 64,800 bytes），使用定点数（fixed-point）实现旋转矩阵和透视投影，Bresenham 算法画线。

**替代方案 A**：使用 LVGL Canvas widget。
- 缺点：LVGL 引入大量依赖和内存开销，对于简单 3D 线框过于重量级。

**替代方案 B**：使用 Zephyr Display API 逐行绘制，不用帧缓冲。
- 缺点：频繁的小区域 SPI 传输效率低，画面闪烁。

**理由**：帧缓冲方式可以在内存中完成所有绘制，然后一次性刷新到屏幕，画面流畅无闪烁。64KB 帧缓冲对 ESP32（520KB SRAM + 2MB PSRAM）完全可接受。定点数避免浮点运算，提高效率。

### 4. 电源管理：GPIO 直接控制
**选择**：开机后立即拉高 GPIO4（HOLD）保持供电，拉高 GPIO27 点亮背光。在 DTS 中使用 `gpio-leds` 或 `gpio-hog` 实现。

**理由**：Plus2 去除了 AXP192，电源管理简化为 GPIO 操作。GPIO4 必须在启动早期拉高，否则设备会关机。

### 5. 分区表选择
**选择**：使用 8MB Flash 分区方案 `partitions_0x1000_amp.dtsi`，通过 snippet `flash-8M` 覆盖。

**理由**：Plus2 拥有 8MB Flash，应使用完整容量。

## Risks / Trade-offs

- **[SPI 频率]** ST7789V2 datasheet 标称支持更高 SPI 频率，但保守使用 20MHz 以确保稳定。→ 如果帧率不足，可以尝试提高到 40MHz。
- **[帧缓冲内存]** 单帧缓冲 64KB 占用较多 SRAM。→ 放在 PSRAM 中虽然速度稍慢但释放 SRAM 给应用。也可以用部分刷新策略减少缓冲大小。
- **[GPIO27 背光极性]** 文档称 active-low，需实测确认。→ 如果极性反了，只需修改 DTS 中 GPIO 的 active flag。
- **[GPIO4 初始化时序]** 电源保持必须尽早执行。→ 使用 Zephyr 的 `SYS_INIT` 或板级初始化回调在最早阶段拉高 GPIO4。
