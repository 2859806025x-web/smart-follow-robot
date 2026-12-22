# c8t6-safe-remote · 实验版（安全状态机 + 串口遥控）

> **实验分支用途，不是当前演示基线。** 当前演示请用 `firmware/c8t6-main/` 或 `firmware/releases/v0.1.0/USART_pdoa_pwm_faster.hex`。

基于 v0.1.0 基线增加：
- 显式模式状态机：默认上电 `MODE_IDLE`（待机），不自动跟随；`AUTO_FOLLOW_ON_BOOT=0`。
- 调试串口单字符命令（USART1，115200）：
  - `F`：进入 PDoA 跟随模式（`MODE_FOLLOW`）
  - `S`：回到待机（`MODE_IDLE`）
  - `E`：软急停（`MODE_ESTOP`，停轮并忽略后续跟随/遥控）
  - `C`：解除急停（回待机，需重新 F）
  - `W`/`X`/`A`/`D`：手动前进/后退/左转/右转（均需每 500 ms 内继续收到命令/心跳，否则超时停车）
- 500 ms 无有效命令自动停车；仍保留 20 ms 跟随控制周期和 PDoA 丢帧 500 ms 停车。
- 调试输出在基线字段后增加状态/模式信息，便于台架验证。

## 接线（同基线）

- USART1（PA9/PA10）调试与命令输入（USB-TTL RXD→PA9、TXD→PA10、GND 共地）。
- USART2（PA2/PA3）PDoA 基站 UART2 TX2/RX2（115200 JSON）。
- PB10/PB11 软件 I2C → F103RCT6 驱动板（地址 `0x26`）。

## 使用建议

- 仅供台架/实验测试；默认待机，需串口发 `F` 才跟随，适合调试安全状态机与切换到后续 ESP-NOW/编队方案。
- 烧录 hex：`firmware/releases/experimental/USART_pdoa_v2_safe_remote.hex`。
- 不要把实验版当作 v0.1.0 发布基线；验证通过后再按 `CONTRIBUTING.md` 合入主干并更新发布说明。
