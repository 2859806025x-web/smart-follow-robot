# 版本记录

## v0.1.0（2026-12-22）— 单车 PDoA 跟随基线

- 主控：STM32F103C8T6（Keil MDK），PDoA 基站接 USART2（PA2/PA3），调试 printf 接 USART1（PA9/PA10），电机驱动板走软件 I2C（PB10=SCL / PB11=SDA，地址 0x26）。
- 跟随控制：目标距离 150 cm，最大速度 165 mm/s，最大差速 82 mm/s，500 ms 丢帧停车；`FOLLOW_X_SIGN=-1.0f`，PWM 输出取反。
- 发布固件：`firmware/releases/v0.1.0/USART_pdoa_pwm_faster.hex`（与当时实测工程 `keil_follow_pwmctrl/OBJ/USART.hex` 一致）。
- 编队方案：方案 A（伪编队，保底）与方案 B（真实编队，ESP-NOW 通信）长版方案书、单页对比文档、通信方案。
- 已整理：立项申请书、汇报 PPT、台架联调指南、PDoA 配置说明。
- 实验版本：`firmware/experimental/c8t6-safe-remote/`（安全状态机 + 串口遥控，默认 IDLE；尚未作为验收基线）。
- 问题日志：补充 `docs/06-问题日志/012-BU04-Kit-PDOA断电后身份丢失故障复盘.md` 及原始复盘 docx；修订 001、PDoA 配置、FAQ 与 README 中的上电顺序/`AT+SAVE`/三通道说明（2026-12-22）。
- 进度日志：新增 `docs/07-进度日志/`，开始按日期记录进度与待办（含 2026-12-22 自动同步条目：RK3562 与 ESP32 替代评估、方案 B 待确认事项）。
