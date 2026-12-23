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

## Signal bus
**消息总线**

The board starts the [signal bus](./bus/signal/signal_bus.h) during BSP initialization. It uses a dedicated ESP-IDF event loop with a 16-message queue.\
板级初始化时会启动[消息总线](./bus/signal/signal_bus.h)。它使用独立的 ESP-IDF 事件循环，队列最多容纳 16 条消息。

Choose a unique, nonnegative event ID and agree on its payload type. Register each interested callback with `signal_subscribe_event(id, callback, context)` before publishing.\
为事件选一个唯一的非负 ID，并约定对应的数据类型。发布前，用 `signal_subscribe_event(id, callback, context)` 注册每个订阅回调。

Publish a small value with `signal_publish_event(id, data)`, or call `signal_publish_event(id)` for an event without a payload. The bus copies up to 64 bytes; it does not copy data that a payload pointer refers to.\
用 `signal_publish_event(id, data)` 发布小型数据，无数据的事件用 `signal_publish_event(id)`。总线会复制最多 64 字节，但不会复制数据中指针所指向的内容。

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

Each button is debounced for 30 ms. A short press produces one `kClick` after release; holding for 600 ms produces one `kHold` with no repeat or additional click.\
每个按键独立进行 30 ms 消抖。短按在松手后产生一次 `kClick`；按住 600 ms 产生一次 `kHold`，不会连发，松手也不会再产生点击。

Subscribe to `kButtonEventId` from [keyboard.h](./device/keyboard/keyboard.h) to receive a `ButtonEvent` containing the button and action. Subscribers do not need to access SPI or the GPBA02B.\
订阅 [keyboard.h](./device/keyboard/keyboard.h) 中的 `kButtonEventId`，即可收到带有按键和动作的 `ButtonEvent`。订阅者不需要访问 SPI 或 GPBA02B。

The desktop handles UP/DOWN clicks as previous/next on the LVGL task. It does not assign an action to holds.\
桌面在 LVGL 任务中处理上下键的点击，对应上一项／下一项。桌面不为长按绑定动作。
