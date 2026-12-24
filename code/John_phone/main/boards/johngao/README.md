# JohnGao (ESP32-S3 N8R2 / N16R8)

Both John_phone hardware variants use the same board drivers.\
John_phone 的两个硬件变体共用同一套板级驱动。

Choose the build variant that matches the markings on your module:\
按模组丝印选择对应的构建变体：

| Module<br>模组 | Build variant<br>构建变体 | Flash / partition table<br>Flash / 分区表 | PSRAM | LCD SCK | LCD MOSI | LCD MISO |
| --- | --- | --- | --- | --- | --- | --- |
| ESP32-S3-WROOM-1-N8R2 | `johngao-n8r2` | 8 MB / `partitions/v2/8m.csv` | 2 MB Quad SPI | GPIO36 | GPIO35 | GPIO37 |
| ESP32-S3-WROOM-1-N16R8 | `johngao-n16r8` | 16 MB / `partitions/v2/16m.csv` | 8 MB Octal SPI | GPIO13 | GPIO12 | Not connected<br>未接 |

On N16R8, GPIO35–37 are reserved for Octal PSRAM and cannot be used for the LCD.\
N16R8 的 GPIO35–37 保留给 Octal PSRAM，不能接 LCD。

N16R8 also cannot read an SD card over SPI2 because MISO is not connected.\
N16R8 的 SPI2 没有连接 MISO，因此也不能通过 SPI2 读取 SD 卡。

Both boards use GPIO21 for LCD CS and GPIO14 for LCD DC.\
两块板的 LCD CS 都是 GPIO21，DC 都是 GPIO14。

## Select the hardware, build, and flash
**选择硬件、编译与烧录**

In VS Code, open an ESP-IDF terminal (ESP-IDF 6.0.1 or later) and go to the `John_phone` project directory.\
在 VS Code 中打开 ESP-IDF 终端（ESP-IDF 6.0.1 或更新版本），进入 `John_phone` 项目目录。

Run only the build command for your hardware:\
按实际硬件只运行其中一条构建命令：

```powershell
# Build for JohnGao-N8R2
# 编译 JohnGao-N8R2
python .\scripts\build.py johngao --name johngao-n8r2

# Build for JohnGao-N16R8
# 编译 JohnGao-N16R8
python .\scripts\build.py johngao --name johngao-n16r8
```

The script selects the board type, Flash size, partition table, PSRAM mode, and firmware board name together.\
脚本会一起选择板型、Flash 容量、分区表、PSRAM 模式和固件板名。

N16R8 uses the default 16 MB Flash and Octal PSRAM settings; N8R2 overrides them with 8 MB Flash and Quad PSRAM.\
N16R8 使用默认的 16 MB Flash 和 Octal PSRAM 配置；N8R2 覆盖为 8 MB Flash 和 Quad PSRAM。

When switching boards, rerun the matching build command instead of changing only the board type in `menuconfig`.\
切换硬件时重新运行对应的构建命令，不要只在 `menuconfig` 里切换板型。

The script regenerates the configuration from defaults, so back up any custom `menuconfig` changes before running it.\
脚本会从默认配置重新生成配置，因此运行前请备份在 `menuconfig` 里做过的自定义修改。

Both variants share a build directory. Before flashing, make sure the last successful build matches the connected board.\
两个变体共用构建目录，烧录前确认最后一次成功构建的变体与接入的板子一致。

```powershell
idf.py -p COM5 flash monitor
```

Replace `COM5` with your actual serial port.\
将 `COM5` 换成实际串口。

After the first flash, check that the board name, PSRAM size, and SPI2 pins in the serial log match the table above, and confirm the screen displays correctly.\
首次烧录后，在串口日志里确认板名、PSRAM 容量和 SPI2 引脚与上表一致，并检查屏幕是否正常显示。

## Board code organization
**板级代码组织**

The BSP, buses, peripheral drivers, desktop, PNG decoder, and camera app are written in C. Driver functions take an explicit object pointer, such as `gpba02b_write_pin(extender, pin, level)`. Their types, declarations, and function comments are in the headers.\
BSP、总线、外设驱动、桌面、PNG 解码器和相机应用都用 C 编写。驱动函数显式接收对象指针，例如 `gpba02b_write_pin(extender, pin, level)`。类型、声明和函数注释放在头文件中。

Only the adapters to shared C++ APIs remain in C++: [johngao_board.cc](./johngao_board.cc) registers the board and provides the audio codec, and [c_c++_bridge.cc](./bridge/c_c++_bridge.cc) looks up embedded PNG data.\
只有连接公共 C++ 接口的适配代码保留 C++：[johngao_board.cc](./johngao_board.cc) 注册板型并提供音频编解码器，[c_c++_bridge.cc](./bridge/c_c++_bridge.cc) 查找内置 PNG 数据。

## Signal bus
**消息总线**

The board starts the [signal bus](./bus/signal/signal_bus.h) during BSP initialization. It uses a dedicated ESP-IDF event loop with a 16-message queue.\
板级初始化时会启动[消息总线](./bus/signal/signal_bus.h)。它使用独立的 ESP-IDF 事件循环，队列最多容纳 16 条消息。

Define new event IDs in `SignalEventId` in [signal_bus.h](./bus/signal/signal_bus.h). Add them before `kSignalEventCount` without assigning a number, and agree on the payload type. Register each interested callback with `signal_subscribe_event(id, callback, context)` before publishing.\
在 [signal_bus.h](./bus/signal/signal_bus.h) 的 `SignalEventId` 中统一定义事件 ID。新增事件放在 `kSignalEventCount` 前，不手写编号，并约定对应的数据类型。发布前，用 `signal_subscribe_event(id, callback, context)` 注册每个订阅回调。

Publish a small value with `signal_publish_event(id, &data, sizeof(data))`, or use `signal_publish_event(id, NULL, 0)` for an event without a payload. The bus copies up to 64 bytes; it does not copy data that a payload pointer refers to.\
用 `signal_publish_event(id, &data, sizeof(data))` 发布小型数据，无数据的事件用 `signal_publish_event(id, NULL, 0)`。总线会复制最多 64 字节，但不会复制数据中指针所指向的内容。

The queue lets the publisher return without waiting for callbacks, and buffers short bursts while the dispatcher catches up. If it fills, publishing returns `ESP_ERR_TIMEOUT` instead of waiting for a slot.\
队列让发布者不必等回调执行完，并能在分发器处理消息时吸收短时突发。队列满时，发布会返回 `ESP_ERR_TIMEOUT`，不会等待空位。

Callbacks for an event run one at a time in the signal task. Keep them short, treat payloads as read-only, and do not retain the payload pointer after a callback returns.\
同一事件的回调会在消息任务中依次执行。回调要尽量短，只读消息数据，并且不要在回调返回后继续持有消息数据指针。

Subscriptions last for the lifetime of the board. Keep the callback context valid, check registration and publish results, and do not publish directly from an interrupt.\
订阅在板子整个运行期间有效。请保证回调上下文持续有效，检查注册和发布的返回结果，不要从中断直接发布。

## UP and DOWN buttons
**上／下按键**

The [button peripheral](./device/keyboard/keyboard.h) uses the GPBA02B through composition. Its task polls PA0 and PA1 together over SPI every 10 ms without enabling interrupts or changing PA4.\
[按键外设](./device/keyboard/keyboard.h)通过组合使用 GPBA02B 驱动。后台任务每 10 ms 通过 SPI 一次读取 PA0 和 PA1，不启用中断，也不改动 PA4。

Each button is debounced for 30 ms. A short press produces one `kBtnClick` after release; holding for 600 ms produces one `kBtnHold` with no repeat or additional click.\
每个按键独立进行 30 ms 消抖。短按在松手后产生一次 `kBtnClick`；按住 600 ms 产生一次 `kBtnHold`，不会连发，松手也不会再产生点击。

Subscribe to `kSignalEventButton` to receive a [ButtonEvent](./device/keyboard/keyboard.h) containing the button and action. Subscribers do not need to access SPI or the GPBA02B.\
订阅 `kSignalEventButton`，即可收到带有按键和动作的 [ButtonEvent](./device/keyboard/keyboard.h)。订阅者不需要访问 SPI 或 GPBA02B。

On the desktop, briefly press UP or DOWN to move to the previous or next app. Hold either key on the Camera card to open it.\
在桌面上，短按上键或下键可以选择上一个或下一个应用。选中相机卡片后，长按任一键即可打开相机。

## BF20A6 camera
**BF20A6 摄像头**

The [BF20A6 driver](./device/camera/bf20a6/bf20a6_camera.h) uses the `esp_camera` C API, the module's external 24 MHz clock, and one YUV422 frame buffer in PSRAM.\
[BF20A6 驱动](./device/camera/bf20a6/bf20a6_camera.h) 使用 `esp_camera` 的 C 接口和模组外部 24 MHz 时钟，并在 PSRAM 中使用一个 YUV422 帧缓冲区。

### Camera app
**相机应用**

The app center-crops and scales the image to fill the top 320×320 pixels. The controls occupy the bottom 320×160 pixels.\
相机应用将图像居中裁剪并缩放，填满上方 320×320 像素；下方 320×160 像素是操作区。

N16R8 captures VGA (640×480). N8R2 captures QVGA (320×240) to leave more room in its 2 MiB PSRAM. The sensor and preview pixel buffers use about 1000 KiB on N16R8 and 550 KiB on N8R2.\
N16R8 采集 VGA（640×480）；N8R2 采集 QVGA（320×240），为 2 MiB PSRAM 留出更多空间。相机采集缓冲区和预览像素缓冲区在 N16R8 上约占 1000 KiB，在 N8R2 上约占 550 KiB。

The screen does not show key hints. Briefly press UP or DOWN to select **Capture**, **Live**, or **Exit**. Hold either key to confirm. **Capture** freezes the displayed frame in RAM, **Live** resumes preview, and **Exit** discards the frame and returns to the desktop.\
屏幕不显示按键提示。短按上键或下键，可以选择 **Capture（拍照）**、**Live（预览）** 或 **Exit（退出）**；长按任一键确认。**Capture** 把当前画面留在内存中，**Live** 恢复实时预览，**Exit** 丢弃画面并返回桌面。

Select a setting the same way. Hold either key to enter adjustment, briefly press UP to increase or enable it and DOWN to decrease or disable it, then hold either key again to leave adjustment. The preview stays live and settings reset the next time the camera opens.\
调节功能用同样的方式选择。长按任一键进入调节，短按上键增加或开启，短按下键减少或关闭，再长按任一键退出调节。调节时保持实时预览，下次打开相机时恢复默认值。

Available settings are brightness, contrast, saturation, auto-exposure target, gain, white balance, sharpness on/off, mirror, flip, and test bars. Gain level 0 and white balance level 0 select automatic mode; white balance goes from cooler to warmer. Focus, frame size, and pixel format are not live controls.\
可调项目包括亮度、对比度、饱和度、自动曝光目标、增益、白平衡、锐化开关、镜像、翻转和彩条。增益和白平衡的 0 档为自动模式，白平衡可从偏冷调到偏暖。对焦、分辨率和像素格式不在实时调节菜单中。

This version does not record video or save files. The app opens the driver only on entry. On exit it waits for the current capture to end, then releases the sensor and its buffers.\
这一版不录像，也不保存文件。只在进入应用时打开驱动；退出时等待当前采集结束，再释放相机和缓冲区。

[camera_ui.c](./app/camera/camera_ui.c) draws the screen. [camera_phy.c](./app/camera/camera_phy.c) controls RESET/PWDN via the GPBA02B and converts the sensor image. [camera_runtime.c](./app/camera/camera_runtime.c) manages the worker and two 200 KiB preview buffers in PSRAM.\
[camera_ui.c](./app/camera/camera_ui.c) 绘制界面；[camera_phy.c](./app/camera/camera_phy.c) 通过 GPBA02B 控制 RESET/PWDN，并转换相机图像；[camera_runtime.c](./app/camera/camera_runtime.c) 管理采集任务和 PSRAM 中的两个 200 KiB 预览缓冲区。

### First hardware bring-up
**首次硬件调试**

**Leave camera access disabled until you verify DOVDD and signal levels on your board.** The module drawing specifies 1.8 V DOVDD, but the v0.02 schematic connects it to 3.3 V. Do not connect or power the module until this mismatch is resolved.\
**确认实板的 DOVDD 供电和信号电平之前，请保持相机访问禁用。** 模组图纸标注 DOVDD 为 1.8 V，但 v0.02 原理图接的是 3.3 V。解决这个不一致之前，不要连接相机模组或给它上电。

The v0.02 camera shares GPIO19/20 with USB and GPIO15–17 with the printer. Use a UART console with no secondary USB console, and disconnect the shared USB data and printer connections during camera use.\
v0.02 相机与 USB 共用 GPIO19/20，与打印机共用 GPIO15–17。使用 UART 控制台并禁用 USB 辅助控制台；使用相机时，断开共用这些引脚的 USB 数据线和打印机连接。

After verifying the hardware, open [config.json](./config.json) and change `build_options.camera_io_verified` from `false` to `true` under the variant for your board.\
确认硬件后，打开 [config.json](./config.json)，在对应的硬件版本下把 `build_options.camera_io_verified` 从 `false` 改为 `true`。

Run only the matching command from an ESP-IDF Command Prompt. No PowerShell or extra JSON arguments are needed.\
在 ESP-IDF 命令提示符中只运行与你的板子对应的命令。不需要 PowerShell，也不需要额外的 JSON 参数。

```cmd
python scripts\build.py johngao --name johngao-n8r2
python scripts\build.py johngao --name johngao-n16r8
```

The script applies the manifest setting and regenerates `build\merged-binary.bin`. Check that the build log shows `CONFIG_JOHNGAO_CAMERA_IO_VERIFIED=y`. Plain `idf.py build`, `app-flash`, and VS Code's standard ESP-IDF Build command use the existing `sdkconfig`; they do not read the board manifest.\
版本构建脚本会应用配置并重新生成 `build\merged-binary.bin`。检查构建日志中是否有 `CONFIG_JOHNGAO_CAMERA_IO_VERIFIED=y`。单独运行 `idf.py build`、`app-flash` 或点击 VS Code 的 ESP-IDF 标准编译按钮，只会使用现有的 `sdkconfig`，不会读取板级配置文件。

Alternatively, enable **Xiaozhi Assistant → Camera Configuration → Enable JohnGao camera after verifying module I/O** in `idf.py menuconfig`. Save and run `idf.py build`. If you flash a merged image, also run `idf.py merge-bin` and use the newly generated `build\merged-binary.bin`; building alone does not refresh it.\
也可以在 `idf.py menuconfig` 中启用 **Xiaozhi Assistant → Camera Configuration → Enable JohnGao camera after verifying module I/O**，保存后运行 `idf.py build`。如果要烧录合并固件，还需运行 `idf.py merge-bin`，并使用新生成的 `build\merged-binary.bin`；只编译不会更新它。
