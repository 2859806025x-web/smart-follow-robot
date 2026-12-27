# 智能跟随搬运机器人 — BORING H743VIT6 跟随固件（C8T6 移植版）

本工程把已调通的 C8T6 单基站 PDoA 跟随固件移植到 **BORING 科技 H743VIT6 核心板/开发板**，保留原有跟随算法参数与 F103RCT6 四路电机驱动板的**软件 I2C**控制方式。

> 当前状态：Keil 工程编译通过（0 Error / 0 Warning），**尚未在你的 H743 实车上上板验证**。上电前请按下方接线检查，先烧 dryrun 版确认数据，再烧 normal 版。

## 1. 目录与文件

- 工程目录：`h743_boring_follow/`
- Keil 工程：`MDK-ARM/follow_h743.uvprojx`（Target：`follow_h743`）
- 编译输出：`MDK-ARM/hello_world/follow_h743.hex`（目录名沿用模板，未改）
- 预编译 hex（工程根目录）：
  - `follow_h743_dryrun.hex`：**建议先用**，只计算并打印跟随输出，不驱动电机；SHA256 `468441B797BB18BF924A1D33B1763C8E64AB0673B10F7F7F43400240B08DC16A`
  - `follow_h743_normal.hex`：正常驱动电机；SHA256 `0FF2BD2475D7B824AC336BABC426143B72BA8F816392147C0E99047A78EEEE27`
- 主要源码：
  - `Core/Src/main.c`：初始化、20 ms 控制周期、500 ms 调试打印、`FOLLOW_DRY_RUN`、`PDOA_AT_INIT`
  - `Components/BSP/pdoa/`：USART2 + PDoA JSON 解析
  - `Components/BSP/follow/`：跟随控制算法（参数与 C8T6 版一致）
  - `Components/BSP/motor/`：软件 I2C（PA0/PA1，地址 0x26）+ 电机寄存器映射
  - `Components/BSP/BSP_USART.c`：USART1 `printf/fputc` 重定向、USART2 回调转接

## 2. 引脚与接线

### 2.1 PDoA 基站 → H743（USART2，115200 8N1）

| 信号 | BORING H743VIT6 引脚 | PDoA 基站（BU04） |
|---|---|---|
| 数据接收 | **PA3 / USART2_RX** | **TX2**（数据口发送） |
| 串口发送 | **PA2 / USART2_TX** | **RX2**（可选，仅接收时可不接） |
| 地 | GND | GND |

- **不要接 TX1/RX1**（那是配置/AT 口）。
- 基站和标签各自 **独立 5V 供电**，不要把 USB-TTL 的 VCC/5V 当基站电源；所有设备必须 **GND 共地**。
- H743 的 `PDOA_AT_INIT` 默认 `0`：固件不发 AT，只被动接收。先确认基站 OLED 显示 PDoA 的 D/A，并且基站已绑定标签；若基站配置丢失，先按之前的方法配置并 `AT+SAVE`，不要靠 H743 每次上电发 AT 命令。
- 上电顺序：**先基站，等 2–3 秒，再给标签上电**。

### 2.2 调试串口 → USB-TTL（USART1，115200 8N1）

| 信号 | BORING H743VIT6 | USB-TTL |
|---|---|---|
| 打印输出 | **PA9 / USART1_TX** | **RXD** |
| 可选接收 | **PA10 / USART1_RX** | **TXD**（仅看日志可不接） |
| 地 | GND | GND |

- USB-TTL 只接 **RXD、GND** 即可看日志；不要用它的 VCC 给底板/基站供电。
- 串口助手：115200，8N1，无流控。

### 2.3 电机驱动板 F103RCT6 软件 I2C（地址 0x26）

| 信号 | BORING H743VIT6 | F103RCT6 四路驱动板 |
|---|---|---|
| SCL | **PA0** | SCL |
| SDA | **PA1** | SDA |
| 地 | GND | GND |

- 电平 3.3V；I2C 地址 `0x26`；驱动板需保持商家原来的 **I2C 固件**（该板不是 UART 控制，之前 C8T6 上的 PB10/PB11 软件 I2C 方案同理）。
- **BORING 板不要用 PB10/PB11/PB12/PB13/PB14/PB15 去做软件 I2C**：原理图中这些引脚接到板载 SPI/QSPI W25Q64（PB12/PB14/PB15 为 SPI flash，PB10 为 QSPI CS 等）。本工程选 PA0/PA1，避开了片外 Flash。
- 接线尽量短，SCL/SDA 与 GND 并走；I2C 失败会打印 `i2c=0`，正常为 `i2c=1`。

### 2.4 供电与下载

- H743 核心板：**5V** 供电（USB/5V 排针任选其一，不要同时乱接多路电源）；板载 USB 仅供 MCU，不足以带电机。
- F103RCT6 驱动板 + 轮毂电机：按原底盘电源供电。
- PDoA 基站/标签：各自独立 5V。
- **共地**：H743、F103 驱动板、PDoA 基站、调试 USB-TTL 的 GND 必须连在一起。
- 下载/调试：SWD（SWDIO/SWCLK/GND；如板子供电则不需要接 ST-Link 的 3.3V），或按板子 USB DFU 方式。编译用 Keil MDK ARMCC V5.06 update 7。

## 3. 先烧 dryrun，再做上电检查

1. 烧录 `follow_h743_dryrun.hex`（或把 `main.c` 的 `FOLLOW_DRY_RUN` 设为 1 编译）。
2. 打开 115200 串口，应每 500 ms 看到类似：
   ```
   D=152 X=-4 Y=145 L=0 R=0 lost=0 seq=123 i2c=1
   ```
   - `seq` 持续递增：H743 已收到 PDoA 基站 JSON 帧（约 10–30 次/秒）。
   - `i2c=1`：H743 能访问 F103 驱动板（I2C 地址 0x26）。
   - `lost` 保持较小（<500 ms）；`lost=60000` 表示长时间没有新 PDoA 帧。
   - `D/X/Y` 随标签移动变化：测距/测角链路正常。
3. **dryrun 阶段轮子不会转**，这是有意的；先确认 `seq`、`i2c=1`、`D/X/Y` 稳定，再进入下一步。
4. 如果 `seq=0`：查基站 TX2→PA3（交叉）、GND、基站是否 JSON 模式、先基站后标签；如果 `i2c=0`：查 PA0/PA1→驱动板 SCL/SDA、GND、驱动板供电与地址 0x26。
5. 通过后，烧 `follow_h743_normal.hex`（或把 `FOLLOW_DRY_RUN` 设为 0 重新编译）。**第一次测试把轮子架空**：
   - 标签放在车头前方约 1.5 m；前进/转向方向应与标签方向一致，不能反；
   - 若左右/前后反向，先检查电机线序或修改 `follow.h` 的 `FOLLOW_X_SIGN` / `main.c` 中 PWM 符号（默认 `-(cmd)*5`，与 C8T6 版一致）；
   - 落地测试先从低速/空旷场地开始，随时准备急停断电。

## 4. 编译说明

- 打开 `MDK-ARM/follow_h743.uvprojx`，Target 选 `follow_h743`，直接 Build。
- 编译器：ARMCC V5.06 update 7 (build 960)；已检查本工程 0 Error / 0 Warning。
- 输出：`MDK-ARM/hello_world/follow_h743.hex`（模板遗留的输出目录名，不影响使用；根目录已放好两个预编译 hex）。
- `FOLLOW_DRY_RUN` 在 `Core/Src/main.c` 顶部：
  - `1`：只计算并打印 L/R 输出，不发电机 PWM；用于台架/上车前验证。
  - `0`：正常发送电机命令（默认）。
- 跟随参数在 `Components/BSP/follow/follow.h`，与 C8T6 已调通版一致：目标 150 cm、死区 5 cm、最小 60 cm、最大速度 165 mm/s、最大转向 82、丢帧 500 ms。

## 5. 与 C8T6 版的差异

| 项目 | C8T6 版 | H743 BORING 版 |
|---|---|---|
| PDoA 串口 | USART2 PA2/PA3 | USART2 PA2/PA3（相同） |
| 调试串口 | USART3 PB10/PB11 | USART1 PA9/PA10 |
| 电机驱动 I2C | 软件 I2C PB10/PB11 | 软件 I2C **PA0/PA1**（避开板载 W25Q64） |
| 主循环 | TIM 10 ms 计数 | `HAL_GetTick()` 20 ms 控制周期 |
| 算法/参数 | 已调通 | 原样移植（X_SIGN=-1、PWM=-cmd*5） |
| 控制周期/打印 | 20 ms / 500 ms | 20 ms / 500 ms |

## 6. 未做与注意

- 本版只包含单基站 PDoA 跟随；未加入 2D 雷达、ESP32-C3、多车编队、称重、语音/APP。
- 未上板验证，上板前务必先 dryrun；H743 电源/电机大电流地与 PDoA/调试串口共地要接好。
- 若你更换 H743 核心板，务必重新对照原理图确认 PA0/PA1、PA2/PA3、PA9/PA10 未被板载 Flash/LCD/摄像头占用（BORING 板这些 PA 引脚可引到排针）。
