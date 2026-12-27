# 013 基站 AT 配置必须走 TTL 口

| 字段 | 内容 |
|---|---|
| 日期 | 2026-12-27 |
| 阶段 | 新 BU04-Kit 基站接入 / AT 配置 |
| 状态 | 已解决 |
| 作者 | 项目组 |
| 涉及文件/硬件 | BU04-Kit 基站（AT V1.0.0）、基站 TTL 口（UART1，TX1/RX1）、USB-TTL 适配器、USB Type-C 口 |

## 现象

通过 USB Type-C 口（COM12，STM32 VCP）给新基发送 AT 配置时，`AT+SETCFG=0,1,1,1` 能回 `setcfg ID:0, Role:1`，但随后 `AT+SETUWBMODE=1` 无回复；断电后配置也没有保存，OLED 长时间停在 `PLEASE SEND AT COMMAND`。

## 根因

把 USB 数据口当成了 AT 配置口。按商家演示视频和教程，基站 AT 配置/绑定必须连接 **TTL 口（UART1，TX1/RX1）**；USB Type-C 口用于数据/上位机输出，不能作为本套件的基站配置通道。之前基于 USB VCP 截图得出的“先 SETUWBMODE 再 SETCFG”等排查结论不适用。

## 解决

1. 用 USB-TTL 适配器接基站 **TTL 口**：适配器 RXD → 基站 TX1，适配器 TXD → 基站 RX1，GND 共地；串口助手 115200 8N1。
2. 按商家教程重新配置基站（角色、PDOA 模式、参数与标签绑定）并执行 `AT+SAVE`。
3. 配置完成后打开 PDOA 界面 / 数据输出；数据接线改接 **UART2（TX2/RX2）**，不接 TTL 配置口。

## 预防 / 检查清单

- [ ] 配置基站前先确认接的是 **TTL 口（TX1/RX1）**，不是 Type-C USB 口。
- [ ] 数据输出接 **UART2（TX2/RX2）**，与主控 USART2 交叉并共地。
- [ ] 每次改配置后用 `AT+SAVE` 保存，等待 1–2 s 复位后再读回确认。
- [ ] 遇到 AT 无回复，先确认物理口是否正确，再讨论指令顺序。

## 关联

- 相关文档：[PDoA 配置与协议](../05-软件与联调/PDoA配置与协议.md)、[009 基站 TX1/RX1 与 TX2/RX2 接线](009-PDoA基站TX1RX1与TX2RX2接线.md)
- 关联经历：[012 BU04-Kit PDoA 断电后身份丢失故障复盘](012-BU04-Kit-PDOA断电后身份丢失故障复盘.md)
