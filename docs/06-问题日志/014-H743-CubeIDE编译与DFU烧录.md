# 014 H743 CubeIDE 编译通过但无法烧录：ST-Link 未识别与 DFU 驱动缺失

| 字段 | 内容 |
|---|---|
| 日期 | 2026-12-27 |
| 阶段 | H743VIT6 移植 / CubeIDE 构建与烧录 |
| 状态 | 排查中（编译已完成，烧录未验证） |
| 作者 | 项目组 |
| 涉及文件/硬件 | BORING H743VIT6；`C:\Users\wzx\Desktop\zzz\SmartFollow_H743`；STM32CubeIDE 1.13.2；Type-C USB DFU；ST-Link |

## 现象

- CubeIDE 无界面构建正常版和 dryrun 版均返回 **0 Error(s), 0 Warning(s)**，能生成 `Debug/SmartFollow_H743.elf/.hex/.bin`，但无法把固件写入芯片：
  - ST-Link 调试器：`No debug probe detected`（未检测到调试探针）；
  - Type-C DFU：Windows 设备管理器显示 `DFU in FS Mode`（VID_0483 / PID_DF11），带黄色感叹号 **Code 28（驱动未安装）**；
  - CubeIDE 自带的 `STM32_Programmer_CLI.exe -c port=USB1` 报 `Target device not found`；
  - 系统中没有图形版 `STM32CubeProgrammer.exe`，无法直接安装 DFU 驱动。

## 环境与版本

- 主控：STM32H743VIT6（BORING 科技开发板）。
- 工具：STM32CubeIDE 1.13.2（仅带命令行 programmer）；STM32CubeProgrammer 图形版未安装。
- 工程：`C:\Users\wzx\Desktop\zzz\SmartFollow_H743`（由 Boring 工程源码 + CubeIDE GCC 模板组装）。
- 输出：`Debug/SmartFollow_H743.hex`（正常，`FOLLOW_DRY_RUN=0`）、dryrun 版 hex（`FOLLOW_DRY_RUN=1`）。
- 引脚：PDoA USART2 PA2/PA3；调试 USART1 PA9/PA10；电机软件 I2C PA0=SCL / PA1=SDA（地址 0x26）；SWD PA13/PA14；基站独立 5V，TX2/RX2 交叉接 USART2。

## 排查过程

1. 先用 CubeIDE 的 headless build 验证编译：正常版/dryrun 版均 0 错误 0 警告，ELF/HEX/BIN 均生成，排除编译链问题。
2. 尝试 ST-Link：CubeIDE/工具报 `No debug probe detected`；尚未确认是 ST-Link 未接入、SWD 接线（SWDIO/SWCLK/GND/3.3V）问题还是驱动问题。
3. 尝试 Type-C DFU：设备管理器能识别 `DFU in FS Mode`，但未安装驱动（Code 28）；`STM32_Programmer_CLI -c port=USB1` 无法找到目标。
4. 检查 CubeIDE 安装目录：只有 `STM32_Programmer_CLI.exe`，没有 `STM32CubeProgrammer.exe` 图形版/DFU 驱动安装器，所以不能通过 CubeIDE 内直接补 DFU 驱动。

## 根因

- **编译成功 ≠ 可烧录**：当前阻塞在下载链路，不在固件本身。
- ST-Link 路径：未检测到调试探针（需检查 ST-Link 连接与 SWD 接线/驱动）。
- DFU 路径：Windows 缺少 STM32 DFU 驱动（Code 28），CubeIDE 附带的 CLI 不能自动安装该驱动。

## 解决（待验证）

1. 安装官方完整 **STM32CubeProgrammer**（含 DFU 驱动与 `STM32_Bootloader.bat`），再测试 DFU 或 ST-Link。
2. 或使用 ST-Link，按 SWD 接 PA13/PA14/GND/3.3V，确认设备管理器/驱动后烧录：
   - `STM32_Programmer_CLI.exe -c port=SWD -w SmartFollow_H743.hex -v -rst`
3. 或使用 USB-TTL 接 USART1（PA9/PA10），BOOT0=1 后复位进入 UART Bootloader，再用：
   - `STM32_Programmer_CLI.exe -c port=COMx br=115200 -w SmartFollow_H743.hex -v -rst`
4. 烧录后先架空轮子测 dryrun，确认 USART1 115200 输出 `D/X/Y/L/R/lost/seq`、PDoA 基站 OLED 显示 D/A，再测正常版电机转向与跟随。

## 预防 / 检查清单

- [ ] 先确认 ST-Link/DFU 在设备管理器正常、无 Code 28 再烧录。
- [ ] 烧录前确认 COM 口未被串口助手占用；USART1 与 USB-TTL 交叉接 TX/RX、共地。
- [ ] 首次上车先架空轮子，用 dryrun 验证 PDoA 数据和日志，再启用电机。
- [ ] PDoA 基站独立 5V 供电，不与 H743 共用 3.3V。
- [ ] 记录正常版/dryrun 版 HEX 文件与哈希，避免烧错版本。

## 关联

- 进度日志：[2026-12-27-自动同步](../07-进度日志/2026-12-27-自动同步.md)
- 相关提交：`694a038`（C8T6→H743VIT6 移植）
- 相关文档：[PDoA 配置与协议](../05-软件与联调/PDoA配置与协议.md)
