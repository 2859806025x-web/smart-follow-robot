# firmware · 固件目录说明

| 目录 | 内容 | 是否演示基线 |
|---|---|---|
| `c8t6-main/` | STM32F103C8T6 单车 PDoA 跟随主控工程（Keil MDK） | ✅ v0.1.0 基线 |
| `h743-main/` | BORING H743VIT6 单基站 PDoA 跟随移植工程（Keil MDK；PA0/PA1 软件 I2C、USART1 调试、预编译 dryrun/normal hex） | 🚧 已编译，待上板验证 |
| `h743-cubeide/` | 同一套 H743 跟随代码的 CubeIDE 工程（实际编译/调试用；含 2026-12-27 normal/dryrun hex 和 2026-12-28 UART7→ESP32 联调 hex） | 🚧 编译通过，UART7 联调中 |
| `experimental/` | 实验版（`c8t6-safe-remote`：状态机 + 串口遥控） | ❌ 仅台架实验 |
| `driver-board/` | F103RCT6 四路电机驱动板厂家固件 hex + 协议说明 | ✅ 参考恢复文件 |
| `pdoa/` | BU03/BU04 PDoA 基站/标签参考固件（慎刷） | ⚠️ 恢复用，先核对型号/版本 |
| `releases/` | 已整理发布 hex（基线/实验） | — |

## 版本信息

- 当前稳定基线：`v0.1.0` → `releases/v0.1.0/USART_pdoa_pwm_faster.hex`
- 实验版本：`releases/experimental/USART_pdoa_v2_safe_remote.hex`

## 注意

- **不要把主控 hex 烧到 PDoA 基站/标签**，也不要把 PDoA/驱动板 hex 烧到 C8T6 主控。
- 重新编译会生成 `OBJ/`、`Listings/`、`*.uvoptx` 等，已在根目录 `.gitignore` 忽略；如需提交构建产物，改用 `releases/` 放入带版本的 hex。
- 固件改动需在 PR 中写明测试记录（架空台架 + 低速落地），见根目录 `CONTRIBUTING.md`。
