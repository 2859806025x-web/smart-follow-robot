# PDoA 基站/标签配置与协议

> 依据 BU04-Kit（BU03 标签 + BU04 双天线基站）AT V1.0.0 的实测复盘整理，完整证据见 [012 BU04-Kit PDoA 断电后身份丢失故障复盘](../06-问题日志/012-BU04-Kit-PDOA断电后身份丢失故障复盘.md)。

## 1. 硬件连接

- 模块：BU03 / BU04 PDoA 套件（基站 + 标签）。
- 主控只接基站数据口 **UART2**：
  - 基站 **TX2 → C8T6 PA3（USART2_RX）**（基站 pin 4 = PA2/UART2_TX）
  - 基站 **RX2 → C8T6 PA2（USART2_TX）**（基站 pin 5 = PA3/UART2_RX）
  - GND 共地，3.3V TTL，115200 8N1。
- 基站 **TX1/RX1（PA9/PA10、板载 TTL、排针 pin 31/32）** 只有 AT 应答，用于 PC 配置或升级，**不输出 TWR 测距数据**，不接主控数据串口。
- 基站 USB CDC（Type-C）同时输出 AT 应答与 TWR 帧；USART2 输出与 USB 相同格式的 TWR 镜像。
- 主控固件 `PDOA_AT_INIT=0`：启动时不向基站发 AT；基站通过 PC 预先配置并保存。主控运行中也不要发 `AT+SAVE` 等配置指令。

## 2. 推荐配置与上电流程

1. **先给基站上电，等 1–2 s**（OLED 亮或串口有应答），再给标签上电。两端同时上电时标签会抢跑进入入网超时循环，屏上只显示 PDOA。
2. 打开 PDoA 官方上位机（`tools/pdoa-gui/` 源码，或供应商 exe），连接基站/标签对应串口（USB CDC 或 UART1，115200 8N1）。
3. 确认固件/配置与模式：`AT+GETVER`、`AT+GETCFG`、`AT+GETUWBMODE`、`AT+PDOAGETCFG`。PDOA 模式 `twr_pdoa_mode:1`。
4. 输出格式选择 **JSON（上位机）**：`AT+USER_CMD=0`（本次 AT V1.0.0 实测；不同版本 0/1 含义可能相反，以 GUI 选项和实测 JSON 帧为准）。HEX 模式只影响主控解析，不是屏不显示 D/A 的原因。
5. 绑定标签：
   - 先用 `AT+GETDLIST`（未配对发现列表）或标签串口确认 64 位 ID；`AT+GETKLIST` 查看已配对列表（**容量只有 1 条**，换标签先 `AT+DELTAG=<ID64>`）。
   - 本次实测命令：`AT+ADDTAG=0611022660902AF6,2AF6,1,64,0`，应回 `TagAdded`（slot `0001`）；不同 GUI/手册的参数格式以实测为准。
   - **必须执行 `AT+SAVE`**：它写 NVM 并调用 `NVIC_SystemReset()` 重启节点，USB CDC 会短暂掉线，等 2 s 或拔插 USB 重新枚举。不要循环发 SAVE，也不要用 `AT+RESTORE`（会清 KList）。
6. 断电冷启动验证：不发任何 AT，直接监听 3 s，应收到约 100 帧 `JS…{"TWR":…}`（实测 6 s 178 帧，29.7 Hz），`AT+GETKLIST` 标签仍在；正常入网后 `AT+GETDLIST` 为空是正常的。
7. 配置完成后关闭上位机，接主控 USART2；主控上电被动接收。

上电顺序补救（只有一个总开关时）：标签 NRST 对地并 47 µF 电容（利用内部约 40 kΩ 上拉，约 2 s 延时，需实测），或用 5 V 延时通断模块；MCU 接入标签串口后也可上电等 2 s 再发 `AT+RESTART\r\n`。

## 3. 常用 AT 指令备忘

| 指令 | 作用 | 注意 |
|---|---|---|
| `AT+GETVER` / `AT+GETCFG` / `AT+GETUWBMODE` / `AT+PDOAGETCFG` | 只读查询版本和配置 | 先核对 Role、模式、Net、Rate、UserCmd、AncID |
| `AT+USER_CMD=0` | 选择 JSON 输出格式 | 需 `AT+SAVE` 才能掉电保存；以实际固件/GUI 为准 |
| `AT+GETDLIST` | 查询发现到的未配对标签 | 正常入网后为空属正常，不能作为失败判据 |
| `AT+GETKLIST` | 查询已绑定标签 | 断电后验证绑定是否保存；空 = 配置未固化 |
| `AT+ADDTAG=<ID>,<末4位>,<F>,<S>,<M>` | 加入标签到 KList | 只改 RAM，需 `AT+SAVE`；实测 `AT+ADDTAG=0611022660902AF6,2AF6,1,64,0` |
| `AT+DELTAG=<ID64>` | 删除已绑定标签 | KList 只 1 个名额，换标签先删 |
| `AT+SAVE` | 写 NVM 并复位节点 | USB CDC 瞬断；不要循环发送 |
| `AT+RESTART` | 重启节点/标签 | 标签抢跑卡住时对标签发此命令约 2 s 恢复 |
| `AT+RESTORE` | 恢复出厂 | **慎用**，会清掉 KList |
| `AT+DECA$` | 查询 PDoA 节点信息（旧固件为上位机认证） | 被动模式下主控不需要发送 |

注意：
- `AT+PDOASETCFG` / `AT+ADDTAG` 参数用 `atoi()` 十进制解析，`AT+GETCFG` 回显 `Net` 用 `%04X` 十六进制（填 1111 回读 `0457`），不要把回读值当十进制再回填。
- `AncID` 仅 0 或 1 有效（固件判断 `AncID <= 1`），其他值回 `ERR`。
- 模块固件版本不同（BU03/BU04、V1.0.0 ~ V1.0.7），AT 参数语义可能变化；改配置前先查看版本与当前设置。

## 4. 主控解析的 JSON 帧

- 物理层：115200 8N1；帧形如 `JS` + 4 位十六进制长度 + JSON 文本。
- 解析目标：JSON 中 `"TWR"` 对象：
  - `"D"`：基站到标签距离（cm）
  - `"Xcm"`、`"Ycm"`：横向/纵向坐标（cm）
  - `"P"`：PDOA 原始相位/角度（度，当前未参与控制）
  - `"a16"`：标签 ID（十六进制字符串）
- 每解析到有效 TWR 帧，`g_pdoa.seq++`；主控据此判断丢帧，超过 500 ms 停车。
- 样例帧：`JS0068{"TWR": {"a16":"2AF6","R":0,"T":8918,"D":51,"P":70,"Xcm":23,"Ycm":46,"O":0,"V":49152,"X":0,"Y":0,"Z":0}}`。

## 5. 故障排查

| 现象 | 优先检查 |
|---|---|
| 基站 OLED 只显示 `PDoA`，无 D/A | 不是屏坏，是没有有效 TWR：先 `AT+GETKLIST`；空 → 重新绑定并 `AT+SAVE`；非空且标签打“加入网络超时或者接收错误” → 对标签 `AT+RESTART` 或断电重上；确认上电顺序（基站先、标签晚 1–2 s） |
| 基站 OLED 以前正常，烧录主控后异常 | 先按上面排查上电顺序与 KList；主控是否还发 `AT+USER_CMD=1/@DECA$`（应保持 `PDOA_AT_INIT=0`，避免改输出格式/旧 hex 未更新）；启动主控本身不会清基站 Flash |
| 主控串口 `seq=0` | 基站是否在 JSON 模式；是否接 TX2/RX2 而非 TX1/RX1；TX/RX 是否交叉；共地；波特率；是否选错 COM 口 |
| 主控串口 `D/X/Y` 有变化但 `i2c=0` | 与 PDoA 无关：检查驱动板 I2C PB10/PB11、供电、共地 |
| `AT+SAVE` 后节点“消失” | 正常：保存触发 `NVIC_SystemReset()`，USB CDC 瞬断，等 2 s/拔插 USB 重新枚举 |
| 恢复后仍异常 | 参考 `firmware/pdoa/BU03_BU04_AT_V1.0.0_2024-07-26.hex` 核对模块版本；不要随意刷写基站/标签固件，先确认套件型号和版本 |

## 6. 主控与基站的边界

- 不要把我们自己的 `firmware/c8t6-main`/`releases` hex 烧到 PDoA 基站/标签（那是 C8T6 主控程序，不是 BU03/BU04 固件）。
- 基站/标签恢复参考固件见 `firmware/pdoa/`，刷写前确认模块丝印与当前版本。
- 主控只负责接收 TWR JSON 并控制电机；基站与标签的绑定、输出格式和上电顺序按本文在 PC/硬件上固化。
