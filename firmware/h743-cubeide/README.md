# H743VIT6 CubeIDE 跟随工程（同步版）

本目录是 BORING 科技 STM32H743VIT6 板上实际编译和调试过的 **CubeIDE 工程**，由桌面工程 `C:\Users\wzx\Desktop\zzz\SmartFollow_H743` 同步而来（2026-12-28）。

> Keil 版在 `firmware/h743-main/`；两份工程都是同一套 C8T6→H743 跟随代码，本目录保留 CubeIDE 工程配置、GCC 启动/链接文件和实际使用的 hex。

## 目录与打开方式

- CubeIDE 工程文件：`.project`、`.cproject`、`.settings/`
- 源码：`Core/`、`Components/`
- 外设库：`Drivers/`
- 链接脚本：`STM32H743VITX_FLASH.ld`
- 图形配置：`SmartFollow_H743.ioc`
- 编译输出说明见下方；`Debug/` 构建目录未提交，只保留可用的 hex/bin。

打开：STM32CubeIDE → File → Import → Existing Projects into Workspace → 选择本目录 → Build Debug 配置。

## 预编译固件

| 文件 | 生成时间 | 用途 |
|---|---|---|
| `SmartFollow_H743.hex` | 2026-12-27 19:42 | **跟随正常版**，`FOLLOW_DRY_RUN=0`，驱动电机 |
| `SmartFollow_H743_dryrun.hex` | 2026-12-27 19:41 | **跟随 dryrun 版**，`FOLLOW_DRY_RUN=1`，只打印不驱动电机，首次台架先用 |
| `SmartFollow_H743_uart7test.hex` / `.bin` | 2026-12-28 14:35 | **ESP32 UART7 联调测试版**，`ESP_LINK_TEST=1`、`FOLLOW_DRY_RUN=1`；每秒发 `H743_PING`，并统计从 ESP32 收到的字节数；**不驱动电机** |

注意：当前仓库源码里的 `Core/Src/main.c` 顶部是联调配置：

```c
#define FOLLOW_DRY_RUN    1
#define ESP_LINK_TEST     1
```

要重新编译**跟随正常版**，把 `ESP_LINK_TEST` 改为 `0`、`FOLLOW_DRY_RUN` 改为 `0`；要编译 dryrun 跟随版，把 `ESP_LINK_TEST` 改为 `0`、`FOLLOW_DRY_RUN` 保持 `1`。仓库根的 `SmartFollow_H743.hex` 是联调前（2026-12-27）编译的正常跟随版。

## 引脚与接线

| 功能 | H743 引脚 | 对方 | 参数 |
|---|---|---|---|
| 调试串口 USART1 | PA9 TX / PA10 RX | USB-TTL RXD / TXD（交叉），GND 共地 | 115200 8N1 |
| PDoA 基站 USART2 | PA2 TX / PA3 RX | 基站 TX2→PA3，RX2→PA2（仅接收可只接 TX2→PA3 + GND） | 115200 8N1 |
| 电机驱动板软件 I2C | PA0 SCL / PA1 SDA | F103RCT6 四路驱动板 SCL/SDA，地址 0x26 | 3.3V 逻辑，GND 共地 |
| ESP32-S3 通信 UART7 | **PE8 UART7_TX / PE7 UART7_RX** | **PE8→ESP32 IO18（RX），PE7←ESP32 IO17（TX）**，GND 共地 | 115200 8N1 |
| ST-Link SWD | PA13 SWDIO / PA14 SWCLK | ST-Link | SWD |

注意：
- PDoA 基站、标签各自**独立 5V/1A** 供电；USB-TTL 只接 RXD/GND 观察数据，**不要用 USB-TTL 的 VCC/5V 给基站供电**；先给基站上电 2–3 s，再给标签上电。
- H743 的 PA0/PA1 软件 I2C 避开了板载 SPI/QSPI Flash，不要改成 PB10~PB15。
- UART7 的 PE7=RX、PE8=TX（以 `Core/Src/usart.c` 为准）；ESP32 IO17=UART1_TX、IO18=UART1_RX。

## 跟随参数与行为

- 目标距离 150 cm，死区 ±5 cm，最小距离 60 cm，最大速度 165 mm/s，最大转向 82，相对定位失效 500 ms 停车；`FOLLOW_X_SIGN=-1.0f`，PWM = `-cmd*5`（限幅 ±1500）。
- 串口每 500 ms 打印：`D=... X=... Y=... L=... R=... lost=... seq=... i2c=1/0`。
- `ESP_LINK_TEST=1` 时，UART7 每 1 s 发送 `H743_PING\r\n`，并在 USART1 打印 `ESP_TX PING rx=<count>`（`rx` 为从 ESP32 收到的累计字节数）；不逐字节回显，避免阻塞导致 UART7 接收溢出。

## 构建状态与已知问题

- CubeIDE 无界面构建：`SmartFollow_H743/Debug`，**0 errors, 0 warnings**（2026-12-27、2026-12-28）。
- 烧录：ST-Link SWD 未检测到探针；Type-C DFU 需要正确进入 BOOT 模式并安装 CubeProgrammer DFU 驱动，或用 USART1（PA9/PA10）串口 Bootloader；详见 `docs/06-问题日志/014-H743-CubeIDE编译与DFU烧录.md`。
- 目前只包含单基站 PDoA 跟随 + ESP32 UART7 联调测试，不含 2D 雷达、ESP-NOW 编队、称重、视觉/APP。
