## ADDED Requirements

### Requirement: Board identity and SoC selection
板级定义 SHALL 将 board name 设为 `m5stickc_plus2`，vendor 设为 `m5stack`，SoC 设为 `esp32`（ESP32-PICO-V3-02）。DTS 文件 SHALL 引用 `espressif/esp32/esp32_pico_v3_02.dtsi` 以获得正确的 8MB Flash 和 2MB PSRAM 配置。

#### Scenario: Board identification
- **WHEN** 使用 `west build -b m5stickc_plus2` 构建
- **THEN** Zephyr 构建系统 SHALL 正确识别板级并选择 ESP32-PICO-V3-02 SoC

### Requirement: Out-of-tree board location
板级定义文件 SHALL 位于项目的 `boards/m5stack/m5stickc_plus2/` 目录中。CMakeLists.txt SHALL 设置 `BOARD_ROOT` 指向项目根目录，使 Zephyr 能找到板级定义。

#### Scenario: Out-of-tree board discovery
- **WHEN** 项目通过 `west build` 构建
- **THEN** Zephyr SHALL 从项目的 `boards/` 目录中加载 m5stickc_plus2 板级定义，而非从上游 Zephyr 源码树中查找

### Requirement: ST7789V2 display configuration
DTS SHALL 配置 ST7789V2 显示屏，通过 SPI3 连接，引脚映射为：CLK=GPIO13, MOSI=GPIO15, CS=GPIO5, DC=GPIO23, RST=GPIO18。显示分辨率 SHALL 为 135x240，像素格式为 RGB565（colmod=0x55）。display 节点 SHALL 被设为 `zephyr,display` chosen。

#### Scenario: Display device ready
- **WHEN** 系统启动完成
- **THEN** `DEVICE_DT_GET(DT_CHOSEN(zephyr_display))` SHALL 返回已就绪的 ST7789V2 设备

#### Scenario: Display pixel format
- **WHEN** 调用 `display_get_capabilities()`
- **THEN** `current_pixel_format` SHALL 为 `PIXEL_FORMAT_RGB_565`，`x_resolution` SHALL 为 135，`y_resolution` SHALL 为 240

### Requirement: Power hold GPIO4
系统 SHALL 在启动早期将 GPIO4 配置为输出并拉高，以保持设备供电。此操作 MUST 在所有其他外设初始化之前完成。

#### Scenario: Device stays powered on after boot
- **WHEN** 设备通过按钮上电
- **THEN** GPIO4 SHALL 被拉高，设备 SHALL 保持供电不会自动关机

### Requirement: Backlight control GPIO27
DTS SHALL 配置 GPIO27 为背光控制引脚。系统启动后 SHALL 激活背光使屏幕可见。

#### Scenario: Backlight turns on
- **WHEN** 显示驱动初始化完成
- **THEN** 屏幕背光 SHALL 点亮，用户 SHALL 能看到屏幕内容

### Requirement: Button configuration
DTS SHALL 配置两个按键：Button A（GPIO37，低电平有效）和 Button B（GPIO39，低电平有效），使用 `gpio-keys` compatible。

#### Scenario: Button press detection
- **WHEN** 用户按下 Button A 或 Button B
- **THEN** 系统 SHALL 能通过 input 子系统检测到按键事件

### Requirement: LED configuration
DTS SHALL 配置 GPIO19 作为 LED 输出，使用 `gpio-leds` compatible。

#### Scenario: LED alias
- **WHEN** 应用代码引用 `led0` alias
- **THEN** SHALL 对应到 GPIO19 上的 LED

### Requirement: I2C bus with IMU and RTC
DTS SHALL 配置 I2C0 总线（SDA=GPIO21, SCL=GPIO22, 400kHz），并注册 MPU6886 IMU（地址 0x68）和 BM8563 RTC（地址 0x51）。

#### Scenario: IMU device available
- **WHEN** 系统启动
- **THEN** MPU6886 设备 SHALL 在 I2C 总线上可用，使用 `invensense,mpu6050` compatible

#### Scenario: RTC device available
- **WHEN** 系统启动
- **THEN** BM8563 RTC 设备 SHALL 在 I2C 总线上可用，使用 `nxp,pcf8563` compatible

### Requirement: UART console
DTS SHALL 配置 UART0（TX=GPIO1, RX=GPIO3, 115200 baud）作为控制台输出。

#### Scenario: Serial output available
- **WHEN** 设备通过 USB 连接到主机
- **THEN** 用户 SHALL 能通过串口终端看到 Zephyr 的日志输出
