# 智能跟随运输机器人 · 团队仓库

本仓库把**当前可运行固件、硬件接线、联调文档、编队方案、立项/汇报材料、工具脚本**集中管理，供项目组 5 人共同维护、评审和更新。

> 当前基线：**v0.1.0** —— 单人 PDoA 跟随已在教学四轮底盘上跑通，可直接演示；三车编队方案见 [docs/03-编队与协同](docs/03-编队与协同/)。

## 一、当前状态

| 模块 | 状态 | 说明 |
|---|---|---|
| 主控 C8T6 固件 | ✅ 可用 | PDoA（USART2）+ 跟随控制 + PWM 输出（软件 I2C PB10/PB11） |
| 电机驱动板 F103RCT6 | ✅ 可用 | 厂家固件 `FourWay_Motor_STM32.hex`，I2C 地址 `0x26` |
| PDoA 基站/标签 | ✅ 可用 | 基站 OLED 显示 D/A 正常；基线固件启动时不发 AT 指令（被动监听） |
| 单车跟随 | ✅ 实测效果好 | 目标距离 1.5 m，最大速度 165 mm/s，丢帧 500 ms 停车 |
| 三车编队 | 📋 下一阶段实施方案已定稿 | 三车同构 H743VIT6 + 2D 雷达 + PDOA 基站 + ESP32-C3；跟随/编队不建图，固定站点用轻图/示教路线；见 `docs/03-编队与协同/下一阶段实施方案-V1.0.md` |
| 视觉 / 语音 / APP / 云端 | ⏸ 本阶段暂停 | 不配置 RK3562/Astra Pro/4G/独立 APP；预留接口，后续单独立项 |
| 具身智能视觉升级计划 | 📋 计划书 V1.0（讨论稿） | 相机 + NPU + 本地小模型，视觉为主、无激光雷达/SLAM 主线；H743 实时安全层，PDOA/安全传感器兜底；保留 V1.0 保底；见 `docs/03-编队与协同/具身智能视觉搬运车队-学习与实施计划书-V1.0.*` |
| 重庆市单片机设计大赛（RT-Thread 虚拟化方向） | 📋 方向匹配评估 | 赛题要求 RK3588 上 Ubuntu/Linux + RT-Thread 虚拟化混合部署（6 TOPS NPU）。具身智能视觉方向高度吻合，但实时“小脑”需从外部 H743/FreeRTOS 迁到 RT-Thread 虚拟化侧；H743 仅保留作 IO/旧车兼容/保底。待确认赛题开发板、SDK/BSP、外设分配、截止时间与三车预算；见 `docs/07-进度日志/2026-12-26-自动同步.md` |
| H743VIT6 主控移植（BORING 板） | 🛠 已烧录运行，UART7 联调中 | C8T6 跟随固件已移植到 H743VIT6（仓库 `firmware/h743-main` 为 Keil 版，提交 `694a038`）；桌面 CubeIDE 工程 `C:\Users\wzx\Desktop\zzz\SmartFollow_H743` 已无错误构建，测试固件已烧录运行（USART1 调试口可见 `ESP_TX PING`/`D=...`）。UART7 接收改为中断+环形缓冲并修复错误回调重挂（问题 016）；两块 ESP32-S3 桥接左侧方向 `rx` 每秒 +11，右侧仍在排查（问题 017）；引脚 PDoA USART2 PA2/PA3、调试 USART1 PA9/PA10、电机软件 I2C PA0/PA1、ESP UART7 PE8=TX/PE7=RX；见 `docs/07-进度日志/2026-12-28-自动同步.md` |
| 视觉算力板选型 | 📋 讨论稿 | 建议 RK3588/RK3588S 级 6 TOPS、8GB 起（Orange Pi 5 / LubanCat-4 / Orange Pi 5 Plus 等）；先买 1 块 + 相机做 G0 检测/跟踪基准，通过后再扩展三车；赛题 RT-Thread 虚拟化方向优先按 RK3588 官方平台确认 |

基线固件发布包：[firmware/releases/v0.1.0/USART_pdoa_pwm_faster.hex](firmware/releases/v0.1.0/USART_pdoa_pwm_faster.hex)

## 二、仓库结构

```text
smart-follow-robot/
├─ docs/
│  ├─ 01-立项与汇报/        项目申请书、汇报 PPT
│  ├─ 02-技术方案/          技术方案、技术框图、三维拆解页、参考图（跟随机器人资料总汇 / 路锥机器人）
│  ├─ 03-编队与协同/        方案 A/B、单页对比、通信方案、v2 状态机说明
│  ├─ 04-硬件与接线/        台架联调指南、被动版说明
│  ├─ 05-软件与联调/        硬件架构、固件说明等
│  ├─ 06-问题日志/          项目踩坑日志（现象/根因/解决/预防）
│  ├─ 07-进度日志/          项目进度/里程碑/待办自动同步记录
│  └─ images/               接线/模块示意图
├─ firmware/
│  ├─ c8t6-main/            当前基线主控工程（Keil MDK）
│  ├─ experimental/         实验版本（安全状态机 + 串口遥控）
│  ├─ driver-board/         F103RCT6 驱动板固件与协议说明
│  ├─ pdoa/                 BU03/BU04 参考固件（慎刷）
│  ├─ pdoa-integration/     PDoA 接入说明、抓包脚本与 STM32 示例
│  ├─ esp32/                ESP32-S3 ESP-NOW 桥接固件（leader/follower/two_s3/uart_bridge）
│  ├─ archive/              历史 Keil 工程压缩包
│  └─ releases/             发布 hex（c8t6-dev 为实验历史，v0.1.0 为基线）
├─ tools/
│  ├─ docs-build/           方案书生成脚本（python-docx）
│  └─ pdoa-gui/             PDoA 官方上位机源码（只读参考）
├─ .github/                 PR / Issue 模板
├─ CONTRIBUTING.md          团队协作与提交规范
└─ CHANGELOG.md             版本记录
```

## 三、快速开始

### 1. 拉取与提交

```powershell
git clone <远端仓库地址> smart-follow-robot
cd smart-follow-robot
git checkout develop
git checkout -b feat/你的功能
# 修改、编译、测试
git add -A
git commit -m "feat: 简短说明"
git push -u origin feat/你的功能
```

远端仓库（GitHub/Gitee）需由管理员创建空仓库，再把成员邀请为 Collaborator。详细流程见 [CONTRIBUTING.md](CONTRIBUTING.md)。

### 2. 编译主控固件

1. 安装 **Keil MDK 5**（含 STM32F10x 器件包）。
2. 打开 `firmware/c8t6-main/USER/USART.uvprojx`。
3. 确认目标器件 `STM32F103C8`，宏 `STM32F10X_MD,USE_STDPERIPH_DRIVER`，勾选 **Use MicroLIB**。
4. Build（F7），输出 `OBJ/USART.hex`。

> 该工程已适配 ARMCC5 / ARMCLANG6（`usart.c` 已做条件编译）。如果 Keil 报 `#pragma import` 或 `struct __FILE` 重定义，请检查编译器和 MicroLIB 选项，详见 [docs/05-软件与联调/固件说明.md](docs/05-软件与联调/固件说明.md)。

### 3. 烧录主控

- 使用 USB-TTL（CH340/CP2102）接 **PA9/PA10 + GND**，打开 FlyMcu/STM32CubeProgrammer ISP；波特率 115200。
- 板上有 **NRST** 和 **BOOT** 两个按键：按住 **BOOT** → 按一下 **NRST** → 松开 BOOT，进入 BootLoader。
- **不要勾选“使用 RamIsp”**（C8T6 64 KB 易失败）；勾选“校验”“编程后执行”。
- 或使用 ST-Link 接 SWD 烧录。

### 4. 接线（基线 v0.1.0）

| 外设 | C8T6 引脚 | 对方引脚 | 备注 |
|---|---|---|---|
| 调试串口 USART1 | PA9 TX / PA10 RX | USB-TTL 的 RXD / TXD | 115200，共地；3.3V 逻辑 |
| PDoA 基站 USART2 | PA2 TX / PA3 RX | 基站 **TX2→PA3，RX2→PA2** | 115200；不要接 TX1/RX1（那是 AT/烧录口） |
| 电机驱动板 | PB10 = SCL，PB11 = SDA | 驱动板 I2C SCL/SDA | 软件 I2C，7 位地址 `0x26`，共地 |
| 电源 | 3.3V / GND | 按底板供电 | 共地是前提，避免电机电源干扰信号地 |

### 5. 上电自检（轮子离地）

1. 先给基站/标签单独供电，确认基站 OLED 显示 PDoA 且有 D/A 数据；标签绑定配置必须已写入 Flash。
2. 打开串口助手，连接 **USB-TTL 对应的 COM 口**（不是基站 USB 口），波特率 **115200**，ASCII 显示。
3. 主控复位，应看到 `pdoa follow start` 等启动信息，之后每 500 ms 一行：
   `D=.. X=.. Y=.. L=.. R=.. lost=.. seq=.. i2c=1`
4. 正常判据：`seq` 递增、`i2c=1`、`lost` 周期性为 0；移动标签时 `D/X/Y` 变化、`L/R` 跟随变化。
5. 轮子架空确认转向/前进方向正确；如需反向，调整 `firmware/c8t6-main/BSP/follow/follow.h` 的 `FOLLOW_X_SIGN` 或 `USER/main.c` 的 PWM 符号，并在台架复测后再落地。

### 6. 修改常用参数

| 参数 | 位置 | 当前值 |
|---|---|---|
| 目标跟随距离 | `BSP/follow/follow.h` `FOLLOW_TARGET_CM` | 150 cm |
| 最大速度 | `FOLLOW_MAX_SPEED` | 165 mm/s |
| 最大差速 | `FOLLOW_MAX_TURN` | 82 mm/s |
| 丢帧超时 | `FOLLOW_LOST_MS` | 500 ms |
| 左右符号 | `FOLLOW_X_SIGN` | `-1.0f`（实测取反） |
| PWM 映射 | `USER/main.c` `pwm_l/pwm_r` | `mm/s × 5`，限幅 ±1500，下发取反 |
| 启动 AT 指令 | `USER/main.c` `PDOA_AT_INIT` | 0（被动，推荐保持） |

## 四、已知坑（务必先看）

1. **PDoA 输出格式**：基站需为 **JSON 模式**（GUI 里选 `JSON格式(上位机)` 或串口发 `AT+USER_CMD=0` 后 `AT+SAVE`，以实际固件/GUI 为准）。HEX 模式只会让主控收不到 JSON，**不会**让基站 OLED 不显示 D/A；“屏上只剩 PDoA”表示没有有效 TWR 测距结果。
2. **配置/绑定掉电丢失**：`AT+USER_CMD`、`AT+PDOASETCFG`、`AT+ADDTAG` 都不写入 Flash，必须 `AT+SAVE`（保存后节点复位，USB CDC 瞬断）；GUI“加入标签”代码未自动保存。实测 `AT+ADDTAG=0611022660902AF6,2AF6,1,64,0` + `AT+SAVE`；KList 只能存 1 个标签，换标签先 `AT+DELTAG`。掉电后屏只剩 PDOA 时先 `AT+GETKLIST` 判别：空→未保存；非空且标签串口打“加入网络超时或者接收错误”→上电时序问题。
3. **上电顺序**：先开基站，等 1–2 s 再给标签上电（同时上电时标签抢跑会卡在入网超时循环，屏只剩 PDOA，标签 `AT+RESTART` 约 2 s 恢复）；只有一个总开关时给标签 NRST 并 47 µF 对地或 5 V 延时模块。主控保持 `PDOA_AT_INIT=0` 被动接收，不要在运行中发 `AT+SAVE`，不要用 `AT+RESTORE`。
4. **端口选错**：UartAssist 必须选 USB-TTL 的 COM 口（调试串口 PA9/PA10），不是基站 USB 口；主控不发 AT 时它本来就不会有基线输出。
5. **I2C 接线**：驱动板是 `PB10=SCL/PB11=SDA`，不是串口；`i2c=0` 表示没收到 ACK，优先查 SCL/SDA 是否接反、共地、驱动板供电、软件 I2C 引脚是否被改回 UART。
6. **方向不对**：实测左右相反时改 `FOLLOW_X_SIGN`；前进/后退相反时改 `pwm_l/pwm_r` 负号；改完必须架空复测。
7. **烧录**：FlyMcu 用 `DTR低电平复位,RTS高电平进BootLoader` 只对带自动下载电路有效；C8T6 小板用 BOOT+NRST 手动进入，且不要勾选 RamIsp。
8. **禁止提交编译产物**：`OBJ/`、`Listings/`、`*.uvguix.*`、`*.uvoptx` 已加入 `.gitignore`。

## 五、团队协作

- `main`：稳定基线，只接受评审通过的 PR；每次演示/答辩打 tag。
- `develop`：日常集成分支；功能分支从 `develop` 切出，完成后 PR 合回 `develop`，阶段稳定后由负责人合入 `main`。
- 分工建议（可按实际调整）：结构与人机、电气与能源、感知与算法、软件与云端、测试与文档；每次合并至少 1 人 review。
- 详细规范见 [CONTRIBUTING.md](CONTRIBUTING.md)；当前版本记录见 [CHANGELOG.md](CHANGELOG.md)。

## 六、文档索引

- [docs/03-编队与协同/具身智能视觉搬运车队-学习与实施计划书-V1.0.md](docs/03-编队与协同/具身智能视觉搬运车队-学习与实施计划书-V1.0.md)（2026-12-26 讨论稿：相机+NPU+本地小模型，无激光雷达/SLAM 主线；保留 V1.0 保底）
- [docs/03-编队与协同/具身智能视觉搬运车队-学习与实施计划书-V1.0.docx](docs/03-编队与协同/具身智能视觉搬运车队-学习与实施计划书-V1.0.docx)
- [docs/03-编队与协同/下一阶段实施方案-V1.0.md](docs/03-编队与协同/下一阶段实施方案-V1.0.md)（2026-12-24 敲定执行版：三车同构、无视觉、轻图路线）
- [docs/03-编队与协同/下一阶段实施方案-V1.0.docx](docs/03-编队与协同/下一阶段实施方案-V1.0.docx)
- [docs/03-编队与协同/三车编队方案对比-伪编队vs真实编队.docx](docs/03-编队与协同/三车编队方案对比-伪编队vs真实编队.docx)
- [docs/03-编队与协同/方案A-伪编队-阶段性选择方案书.docx](docs/03-编队与协同/方案A-伪编队-阶段性选择方案书.docx)
- [docs/03-编队与协同/方案B-真实编队-阶段性选择方案书.docx](docs/03-编队与协同/方案B-真实编队-阶段性选择方案书.docx)
- [docs/03-编队与协同/编队通信方案.md](docs/03-编队与协同/编队通信方案.md)
- [docs/04-硬件与接线/台架联调指南.md](docs/04-硬件与接线/台架联调指南.md)
- [docs/05-软件与联调/硬件架构与接线.md](docs/05-软件与联调/硬件架构与接线.md)
- [docs/05-软件与联调/固件说明.md](docs/05-软件与联调/固件说明.md)
- [docs/05-软件与联调/项目路线与分工.md](docs/05-软件与联调/项目路线与分工.md)
- [docs/05-软件与联调/PDoA配置与协议.md](docs/05-软件与联调/PDoA配置与协议.md)
- [docs/06-问题日志/README.md](docs/06-问题日志/README.md)（项目日志索引；含 012 断电后身份/入网故障复盘）
- [docs/07-进度日志/README.md](docs/07-进度日志/README.md)（项目进度与待办自动同步索引）
- [docs/01-立项与汇报/智能跟随运输机器人-申请书.docx](docs/01-立项与汇报/智能跟随运输机器人-申请书.docx)
- [docs/01-立项与汇报/智能跟随运输机器人项目汇报(8)_修正.pptx](docs/01-立项与汇报/智能跟随运输机器人项目汇报(8)_修正.pptx)
