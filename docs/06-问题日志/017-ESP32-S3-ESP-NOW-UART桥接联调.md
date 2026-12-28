# 017 ESP32-S3 ESP-NOW/UART7 桥接联调

| 字段 | 内容 |
|---|---|
| 日期 | 2026-12-28 |
| 阶段 | 两车 H743VIT6 + ESP32-S3 通信桥接联调 |
| 状态 | 排查中（左侧方向已通，右侧 H743 rx 仍异常） |
| 作者 | 项目组 |
| 涉及文件/硬件 | H743VIT6 ×2、ESP32-S3 ×2（YD-ESP32-S3 / 7.硬件资料板）、USB-TTL ×2；`firmware/esp32/espnow_uart_bridge/`（未入库）、`firmware/esp32/espnow_s3_leader/`、`firmware/esp32/espnow_s3_follower/`（未入库） |

## 现象

- 两块 ESP32-S3 桥接固件都能启动并读到真实 MAC：`FA:5B:1B:9B:CF:AC`、`C4:9E:7E:19:E6:4C`，打印 `[BOOT] ESP-NOW ready`。
- 两侧日志都出现过 `[TX] UART->ESP 11 bytes` / `[BRIDGE] RX 11 bytes`；左侧 H743 COM13 的 `rx` 每秒增加 11；右侧 H743 COM10 曾在 `rx=1196` 停住，恢复/重烧后出现 `rx=0`。
- 用户确认已给每块 H743 与本车 S3 直接共地；PE7 到 S3 GPIO17 导通；两块 S3 都是 ESP32-S3-WROOM-1，封装/板型不同不是根因。

## 已确认的硬件/引脚

- 两块 S3 板不同：YD-ESP32-S3（CH343P，COM19）和 7.硬件资料/5.源码合集对应板（ESP32-S3-WROOM-1 N16R8，CH340X，COM6），但核心模组同为 ESP32-S3-WROOM-1，ESP-NOW/UART1 用法相同。
- 引脚（严格交叉）：
  - H743 PE8（UART7_TX）→ S3 GPIO18（UART1_RX）；
  - S3 GPIO17（UART1_TX）→ H743 PE7（UART7_RX）；
  - GND ↔ GND；115200 8N1，3.3V TTL，不接 5V。
- 调试口：H743 USART1 PA9=TX / PA10=RX → USB-TTL RXD/TXD/GND，115200；COM13/COM10 为两块 H743 调试口，COM19/COM6 为两块 S3 串口监视器。

## 待排查

1. 先看右侧 S3（COM6）是否每秒有 `[BRIDGE] RX 11 bytes`：
   - 无：A→B 方向 ESP-NOW 未收到，查两块 S3 信道/源码/烧录版本；
   - 有：S3 B 已收到无线数据，继续下一步。
2. USB-TTL RXD 接 S3 B GPIO17、GND 接 S3 B GND，115200 看是否每秒出现 `H743_PING`。无输出说明 S3 B UART1 TX 未输出/引脚问题。
3. 断开 S3 B，USB-TTL TXD 接 H743 B PE7、GND 接 H743 B GND，发任意字节，看 COM10 的 `rx` 是否增加，确认 H743 B PE7/UART7 RX 输入是否正常。
4. 确认两块 H743 均烧录 2026-12-28 20:24 之后的 UART7 中断修复 HEX（`Debug/SmartFollow_H743.hex`）；只按复位不等于重新烧录。
5. 若单边仍异常，可对调两块 S3 / 两块 H743 做交叉验证，判断故障跟板子还是跟线走。

## 预防 / 检查清单

- [ ] 改代码后必须 Upload 烧录，不能用 RESET 代替。
- [ ] 两块 S3 统一 `ESP32S3 Dev Module`，但 USB 转串口板的 `USB CDC On Boot` 建议 Disabled；根据实际用的 Type-C 口确认 COM 口。
- [ ] `[TX] UART->ESP` 是本地 H743→S3→ESP-NOW 方向；`[BRIDGE] RX` 是收到对端 ESP-NOW 并写 UART；不要混淆。
- [ ] H743_PING = 11 字节；两边 `rx` 每秒 +11 才算双向桥接通过。
- [ ] 共地线就近连接本车 H743 与本车 S3；UART 不接 5V，仅 3.3V 逻辑。

## 关联

- [问题日志 016：H743 UART7 接收丢字节与错误恢复](016-H743-UART7接收丢字节与错误恢复.md)
- [2026-12-28 进度日志](../07-进度日志/2026-12-28-自动同步.md)
