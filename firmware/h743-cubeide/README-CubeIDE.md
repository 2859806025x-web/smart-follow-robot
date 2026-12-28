# SmartFollow_H743 CubeIDE 工程说明

本工程把 C8T6 的 PDoA 跟随控制移植到 Boring 科技 STM32H743VIT6 开发板，CubeIDE 可直接编译。

## 打开与编译
1. STM32CubeIDE → File → Import → General → Existing Projects into Workspace。
2. 选择本目录（包含 `.project`、`.cproject`），Finish。
3. 点击 Build（锤子）编译 Debug 配置，生成 `Debug/SmartFollow_H743.elf`。
4. 本目录已附 `Debug/SmartFollow_H743.hex`、`.bin`、`.elf` 供烧录和验证。

当前构建结果：**0 errors, 0 warnings**（2026-12-27）。

## 烧录方式
- **ST-Link SWD**：SWDIO=PA13，SWCLK=PA14，另接 GND 和 3V3。BOOT0=0（按下 BOOT 键是进入 DFU，正常下载不按）。
- 供电：5V/USB 给核心板供电；不要同时从 3V3 引脚和 5V 反向供电。
- CubeIDE 中右键工程 → Debug As → STM32 C/C++ Application，选择 ST-Link (SWD)。
- 也可用 STM32CubeProgrammer 打开 `Debug/SmartFollow_H743.hex` 烧录，再复位运行。

## 引脚与接线
| 功能 | H743 引脚 | 对方 | 参数 |
|---|---|---|---|
| 调试串口 USART1 | PA9 TX / PA10 RX | USB-TTL RXD/TXD（交叉），GND 共地 | 115200 8N1 |
| PDoA 基站 USART2 | PA2 TX / PA3 RX | 基站 TX2→PA3，RX2→PA2（仅接收可只接 TX2→PA3 + GND） | 115200 8N1 |
| 电机驱动板软件 I2C | PA0 SCL / PA1 SDA | F103RCT6 四路驱动板 SCL/SDA，地址 0x26 | 3.3 V 逻辑，GND 共地 |
| ST-Link | PA13 SWDIO / PA14 SWCLK | ST-Link | SWD |

注意：PDOA 基站用独立 5V/1A 电源；USB-TTL 只接 RXD/GND 观察数据，不要用 USB-TTL 的 5V 给基站供电。基站上电 2–3 s 后再给标签上电。

## 固件行为
- `Core/Src/main.c`：`PDOA_AT_INIT = 0`（被动接收 JSON，不下发 AT 命令）；`FOLLOW_DRY_RUN` 控制是否驱动电机。
- 当前随附 `SmartFollow_H743.hex` 为正常跟随版（`FOLLOW_DRY_RUN=0`）；`SmartFollow_H743_dryrun.hex` 为安全调试版（`FOLLOW_DRY_RUN=1`，只计算并打印 L/R，不驱动电机），首次台架测试建议先烧 dryrun。
- 串口每 500 ms 打印：`D=距离cm X= Xcm Y= Ycm L=左命令 R=右命令 lost=失联ms seq=序列 i2c=0/1`。
- 失联 500 ms 停车；目标 150 cm；死区 ±5 cm；最大速度命令 165；使用 `Contrl_Pwm(-cmd*5)`，限幅 ±1500。
- 如有需要，把 `main.c` 中 `FOLLOW_DRY_RUN` 改 1 后重新编译即可得到 dryrun 版。

## 工程拼装脚本（可重复生成）
源工程在 `C:\Users\wzx\Documents\deepseek\output\pdoa_car\h743_boring_follow`，本 CubeIDE 工程由 `C:\Users\wzx\Documents\deepseek\output\pdoa_car\make_cubeide_project.py` 拼装生成；修改源码后可用该脚本重建工程骨架，但会覆盖本目录 Core/Drivers 等文件，请先保存自定义改动。
