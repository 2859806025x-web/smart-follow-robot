# 版本记录

## 未发布（2026-12-31）— 双车实验阶段

- 分层定位 UART7/ESP-NOW 缺帧并采用发现后单播；FORM 20Hz、STATUS 10Hz 台架稳态及断电恢复通过。
- 替换供电烧损驱动板，完成八轮基础正反转速度闭环；供电故障根因未确认。
- 确定人携标签、单基站动态领航；PE9 开漏复位门控台架通过，射频静默与真实跟随待测。
- 四轮里程计、真轨迹传输及影子控制台架；B车M4计数异常待排查，动力里程计实验版仅构建及主机测试通过，不开放地面自主运动。
- 新增 12月29–31日进度、问题018–021及关键接线，源码实验版本另行审查。

## 未发布（2026-12-29）— 本会话工程资料归档同步

- 归档同步 docs/02-技术方案（跟随机器人资料总汇 V0.2 docx/pdf、旧版 V0.1、4 张技术框图、三维拆解页、交付包 zip、STEP 模型清单、参考图、路锥机器人技术框图）、docs/01-立项与汇报（采购清单、项目梳理与周度分工、模板、旧版申报书）、docs/05-软件与联调/参考协议（BU03/BU04 协议与教程）。
- 新增 firmware/pdoa-integration（接入说明、抓包脚本、STM32 示例）、firmware/releases/c8t6-dev（本轮实验 hex 按哈希去重）、firmware/h743-cubeide/history（UART7 历史构建）、firmware/archive（Keil 工程压缩包）、firmware/esp32（ESP-NOW 联调固件）。
- 更新 tools/docs-build 方案书生成脚本 9 个；新增进度日志 docs/07-进度日志/2026-12-29-同步归档.md，更新 README 结构与日志索引。
- 记忆导出与调试裁剪图属隐私/过程资料，未入库。

## 未发布（2026-12-28）— H743 UART7 桥接与 ESP32-S3 联调

- H743VIT6 测试固件已烧录运行（USART1 调试口可见 `ESP_TX PING` 与 `D=...`）；UART7 接收由主循环轮询改为中断+256 字节环形缓冲，新增 `UART7_IRQHandler`、NVIC、错误回调（`HAL_UART_AbortReceive` + 清 ORE + 重挂），修复 115200 下阻塞 printf/TX 导致的丢字节和错误后 `BUSY_RX` 无法重挂；STM32CubeIDE 1.13.2 编译 0 errors 0 warnings，HEX 为 2026-12-28 20:24 版本。
- 两块 ESP32-S3（YD-ESP32-S3 与 7.硬件资料/5.源码合集对应板，均为 ESP32-S3-WROOM-1）完成 ESP-NOW 两车收发与透明 UART 桥接测试：H743 UART7 PE8=TX/PE7=RX，S3 UART1 GPIO17=TX/GPIO18=RX，115200 8N1、共地；`H743_PING\r\n` 为 11 字节。日志可见 `[TX] UART->ESP 11 bytes` / `[BRIDGE] RX 11 bytes`；左侧 H743 `rx` 每秒 +11，右侧 H743 曾在 1196（11×108+8）停住、重烧 20:24 版后显示 0，仍在排查（问题 017）。
- ESP32-C3 经典款（CH343、4MB Flash、GPIO4/5、无 PSRAM）与两块 S3 可作为 ESP-NOW 通信节点混用，但 S3/C3 需分别编译；C3 不做视觉主算力。
- 新增进度日志 `docs/07-进度日志/2026-12-28-自动同步.md`，问题日志 016、017，更新问题/进度索引、README 状态表与 CHANGELOG；本次文档同步不改动固件源码。

## 未发布（2026-12-28）— H743VIT6 CubeIDE 跟随工程同步到仓库

- 新增 `firmware/h743-cubeide/`：同步桌面实际使用的 CubeIDE 工程 `SmartFollow_H743`（`.project`/`.cproject`/`.settings`、`Core`、`Components`、`Drivers`、`STM32H743VITX_FLASH.ld`、`SmartFollow_H743.ioc`）。Keil 版仍保留在 `firmware/h743-main/`。
- 随工程归档固件：`SmartFollow_H743.hex`（2026-12-27 跟随正常版）、`SmartFollow_H743_dryrun.hex`（跟随 dryrun 版）、`SmartFollow_H743_uart7test.hex/.bin`（2026-12-28 ESP32 UART7 联调测试版，`ESP_LINK_TEST=1`、`FOLLOW_DRY_RUN=1`）。
- 当前源码 `main.c` 默认处于 UART7 联调配置；重新编译跟随版需设 `ESP_LINK_TEST=0`、`FOLLOW_DRY_RUN=0`。UART7 引脚确认：H743 PE8=TX→ESP32 IO18(RX)，PE7=RX←ESP32 IO17(TX)。

## 未发布（2026-12-27）— H743VIT6 CubeIDE 构建与烧录、算力板与 YOLO+LLM 讨论

- BORING H743VIT6 移植：Keil 工程已在仓库 `firmware/h743-main`（提交 `694a038`）；桌面 CubeIDE 工程 `SmartFollow_H743` 完成正常版/dryrun 版无界面构建，均 0 错误 0 警告，生成 ELF/HEX/BIN。修复 GCC syscall 桩、`_write` 重定向与启动文件 `ExitRun0Mode` 引用。
- 烧录阻塞：ST-Link 未检测到探针；Type-C DFU 设备识别为 `DFU in FS Mode`（VID_0483/PID_DF11）但缺少驱动（Code 28）；CubeIDE 仅带 `STM32_Programmer_CLI.exe`。需安装完整 STM32CubeProgrammer（DFU 驱动）或改用 ST-Link/USART1 串口 Bootloader；已记入问题日志 014（状态：排查中）。
- 视觉算力板讨论：建议 RK3588/RK3588S 级 6 TOPS、8GB 内存起，先 1 块 + 相机做 G0 检测/跟踪基准；赛题要求 RK3588 上 RT-Thread 虚拟化混合部署，外部 H743 仅作 IO/旧车/V1.0 保底。
- “YOLO + 轻量 LLM”讨论：归类为模块化/分层具身智能（LLM as Planner / tool-augmented embodied agent），建议相机→YOLO+跟踪→结构化 JSON→轻量 LLM 受限动作→确定性状态机与安全层；LLM 放云端/PC 时本地可降至 RK3566/3568 4GB 级，本地 LLM 需更多内存；安全不依赖模型。仅讨论，未改固件。
- 新增进度日志 `docs/07-进度日志/2026-12-27-自动同步.md`；新增问题记录 `docs/06-问题日志/014-H743-CubeIDE编译与DFU烧录.md`；更新 README 状态表与 CHANGELOG。
- 同日晚间补记 PDoA 进展：新基站 AT 配置走 TTL 口；双基站由 USB-TTL VCC 供电导致只显示 PDOA，改独立 5V、USB-TTL 只接 RXD/GND、共地后恢复；两车同标签台架出现后车倒退/间距保持不住，确定 PDOA 仅做单车跟随，多车灵活切换（同一时刻一台跟随）待实现，多车编队改用 ESP-NOW/路径协同。新增问题 015。

## 未发布（2026-12-26 晚）— RT-Thread 虚拟化赛题方向评估

- 评估重庆市单片机设计大赛“RT-Thread 虚拟化混合部署与具身智能”方向：赛题基于 RK3588（8 核 64 位 + 6 TOPS NPU），要求 Ubuntu/Linux（大脑）与 RT-Thread 实时内核（小脑）通过虚拟化混合部署，必须使用 RT-Thread 虚拟化方案开发完整行业应用案例。
- 结论：现有具身智能视觉搬运车队方向高度吻合，但原“外部 H743VIT6/FreeRTOS 实时层”方案需调整为 RK3588 上的 RT-Thread 虚拟化实时层；H743 仅保留作 IO 扩展、旧车兼容或 V1.0 保底，不作为赛题实时层主角。
- 记录建议比赛版架构（Linux 视觉/NPU/规划 + RT-Thread 电机/安全/通信 + F103RCT6/ESP32-C3/PDOA/安全外设）、G0–G3 阶段与待确认问题（官方文档、开发板/SDK、外设与 IPC 分配、三车是否都需要 RK3588、预算与截止时间）；H743 采购暂缓，V1.0 基线不变。
- 新增进度日志 `docs/07-进度日志/2026-12-26-自动同步.md`，更新进度日志索引、README 状态表与 CHANGELOG。

## 未发布（2026-12-26）— 端侧具身智能视觉学习与实施计划 V1.0

- 新增 `docs/03-编队与协同/具身智能视觉搬运车队-学习与实施计划书-V1.0.md/.docx/.pdf`：将主线升级为“相机 + NPU + 本地小模型”的端侧具身智能视觉系统，视觉为主、无激光雷达/SLAM 主线；H743 保留实时安全层，PDOA/ToF/超声/碰撞条/急停兜底。
- 计划包含 8 周阶段（G0–G3）、知识学习地图与 P0/P1/P2 优先级、5 人分工建议、验收指标与测试场景、增量 BOM 估算（约 2,400–4,500 元，不含已有硬件）、风险与决策门；明确 V1.0 作为工程保底。
- README 状态表与文档索引同步；本计划为讨论稿，当前 V1.0 执行基线不变。

## 未发布（2026-12-25）— PDOA 扩展功能与基站切换讨论

- 记录 PDOA 辅助功能候选：标签存在联锁/电子围栏、标签 ID 白名单、目标速度/方向前馈、`RETURN_TO_TAG` 召回、传感器交叉校验；需额外标签的车—车 UWB 备份、站点信标、防丢、多基站一标签试验列为后续/备选。
- 明确标签不保存所属基站，绑定/白名单在基站 KList（当前每基站 1 个标签）；多个基站可预绑同一标签，同网同信道/速率、不同 AncID，切换领航基站只需启停基站，标签无需重绑；三基站同时测同一标签是否互扰需台架验证。
- 约束：PDOA 资料标称约 ±5cm/±5°，遮挡/多径会变差，不作安全传感器、厘米级停靠或通用障碍物检测；急停、碰撞条、2D 雷达、ToF 仍为主安全；运行中不要 `AT+SAVE`。
- 进度日志新增 `docs/07-进度日志/2026-12-25-自动同步.md`，更新进度日志索引；固件与 V1.0 方案基线未改动。

## 未发布（2026-12-24）— 下一阶段实施方案 V1.0

- 敲定下一阶段主线：三车同构 STM32H743VIT6 + F103RCT6 + T-mini Plus 2D 雷达 + PDOA 基站 + ESP32-C3 + 安全/称重；不配置 RK3562、Astra Pro、4G 和独立 APP/云端。
- 明确三种模式：领航 PDOA 跟人、三车 ESP-NOW 动态编队、单车固定站点独立取货；避障不依赖地图，独立取货用轻量底图/示教路线 + 实时动态层，永久布局变化再重图/重示教。
- 完成 5 周实施计划、H743 引脚规划、UART4/ESP-NOW 协议帧、安全降级表、验收指标、成本（基础约 1,844~2,094 元）和团队分工。
- 新增 `docs/03-编队与协同/下一阶段实施方案-V1.0.md`、`.docx`、`.pdf`；README 状态表与文档索引同步更新。
- 晚间同步：H743 板型对比与选型——旧 87 元 LXB743VIT6 先做 C8T6→H743 移植验证，后续三车统一新 68 元 STM32H750/743 KIT（已确认 H743VIT6）；新板需将软件 I2C 改 PE7/PE8、雷达 USART3 改 PD8/PD9、PDOA 电源开关改 PD5；F4 内存不足，不替换 H743。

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

