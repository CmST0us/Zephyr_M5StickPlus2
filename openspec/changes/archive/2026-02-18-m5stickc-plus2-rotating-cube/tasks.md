## 1. 项目脚手架

- [x] 1.1 创建 CMakeLists.txt，设置 BOARD_ROOT 指向项目根目录，引入 Zephyr 构建系统
- [x] 1.2 创建 prj.conf，启用 display、GPIO、I2C、SPI、console 等必要配置

## 2. 板级定义（boards/m5stack/m5stickc_plus2/）

- [x] 2.1 创建 board.yml（name: m5stickc_plus2, vendor: m5stack, soc: esp32）
- [x] 2.2 创建 Kconfig.m5stickc_plus2（select SOC_ESP32_PICO_V3_02）
- [x] 2.3 创建 Kconfig.defconfig（初始化优先级等默认配置）
- [x] 2.4 创建 Kconfig（板级菜单入口）
- [x] 2.5 创建 m5stickc_plus2-pinctrl.dtsi（SPI3 显示引脚、I2C 引脚、UART 引脚定义）
- [x] 2.6 创建 m5stickc_plus2_procpu.dts（完整设备树：SoC 引用、display/ST7789V2、GPIO keys、LED、I2C 外设、电源 hold、背光）
- [x] 2.7 创建 m5stickc_plus2_procpu_defconfig（默认 Kconfig 选项）
- [x] 2.8 创建 board.cmake（ESP32 烧录配置）

## 3. 电源和背光初始化

- [x] 3.1 在板级或应用中实现 GPIO4 电源保持（SYS_INIT 或 board init 回调，尽早拉高）
- [x] 3.2 实现 GPIO27 背光控制（在显示初始化后点亮背光）

## 4. 3D 渲染引擎（src/main.c）

- [x] 4.1 实现帧缓冲分配和清屏函数（RGB565, 135x240）
- [x] 4.2 定义立方体的 8 个顶点和 12 条边数据结构
- [x] 4.3 实现定点数工具（定点乘法、sin/cos 查找表或 CORDIC）
- [x] 4.4 实现 3x3 旋转矩阵变换（绕 X、Y、Z 轴旋转）
- [x] 4.5 实现透视投影函数（3D → 2D 屏幕坐标，居中显示）
- [x] 4.6 实现 Bresenham 画线算法（含边界裁剪）
- [x] 4.7 实现主渲染循环（清屏 → 旋转 → 投影 → 画线 → display_write 刷屏）

## 5. 构建验证

- [x] 5.1 执行 west build 编译，修复编译错误
- [x] 5.2 执行 west flash 烧录到设备，验证显示效果
