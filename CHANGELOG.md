# 版本记录

## 未发布（2026-12-24）— 下一阶段实施方案 V1.0

- 敲定下一阶段主线：三车同构 STM32H743VIT6 + F103RCT6 + T-mini Plus 2D 雷达 + PDOA 基站 + ESP32-C3 + 安全/称重；不配置 RK3562、Astra Pro、4G 和独立 APP/云端。
- 明确三种模式：领航 PDOA 跟人、三车 ESP-NOW 动态编队、单车固定站点独立取货；避障不依赖地图，独立取货用轻量底图/示教路线 + 实时动态层，永久布局变化再重图/重示教。
- 完成 5 周实施计划、H743 引脚规划、UART4/ESP-NOW 协议帧、安全降级表、验收指标、成本（基础约 1,844~2,094 元）和团队分工。
- 新增 `docs/03-编队与协同/下一阶段实施方案-V1.0.md`、`.docx`、`.pdf`；README 状态表与文档索引同步更新。

## 未发布（2026-12-23）— 方案 B 文档更新

- 方案 B 升级为：三车统一 H743VIT6 实时主控，领航车加 RK3562 高层计算，每车 ESP32-C3 做 ESP-NOW；从车不配 RK3562/Astra Pro/2D 雷达/4G。
- PDoA 采购口径修正：不再补 2 套完整套件，改为补 2 个 PDoA 基站、复用现有标签；方案 B 基础成本区间更新为约 1,244–1,494 元（基站单价按原套件价折半估算，实际以单卖询价为准）。
- 方案 B 引脚规划：PDoA USART2（PA2/PA3）、调试 USART1（PA9/PA10）、驱动板软件 I2C（PB12/PB13）、领航 2D 雷达 USART3（PB10/PB11）、ESP32-C3 UART4（PA0/PA1）、领航 RK3562 USART6（PC6/PC7）。
- 新增进度日志 `docs/07-进度日志/2026-12-23-自动同步.md`；固件源码未改动，v0.1.0 基线保持不变。

## v0.1.0（2026-12-22）— 单车 PDoA 跟随基线

- 主控：STM32F103C8T6（Keil MDK），PDoA 基站接 USART2（PA2/PA3），调试 printf 接 USART1（PA9/PA10），电机驱动板走软件 I2C（PB10=SCL / PB11=SDA，地址 0x26）。
- 跟随控制：目标距离 150 cm，最大速度 165 mm/s，最大差速 82 mm/s，500 ms 丢帧停车；`FOLLOW_X_SIGN=-1.0f`，PWM 输出取反。
- 发布固件：`firmware/releases/v0.1.0/USART_pdoa_pwm_faster.hex`（与当时实测工程 `keil_follow_pwmctrl/OBJ/USART.hex` 一致）。
- 编队方案：方案 A（伪编队，保底）与方案 B（真实编队，ESP-NOW 通信）长版方案书、单页对比文档、通信方案。
- 已整理：立项申请书、汇报 PPT、台架联调指南、PDoA 配置说明。
- 实验版本：`firmware/experimental/c8t6-safe-remote/`（安全状态机 + 串口遥控，默认 IDLE；尚未作为验收基线）。
- 问题日志：补充 `docs/06-问题日志/012-BU04-Kit-PDOA断电后身份丢失故障复盘.md` 及原始复盘 docx；修订 001、PDoA 配置、FAQ 与 README 中的上电顺序/`AT+SAVE`/三通道说明（2026-12-22）。
- 进度日志：新增 `docs/07-进度日志/`，开始按日期记录进度与待办（含 2026-12-22 自动同步条目：RK3562 与 ESP32 替代评估、方案 B 待确认事项）。
