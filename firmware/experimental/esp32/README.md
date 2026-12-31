# ESP32-S3 实验桥接
两个板分别烧录同一版本 sketch；Arduino IDE ESP32S3 Dev Module，GPIO5=RX、GPIO4=TX，115200 8N1、共地。不同 Arduino-ESP32 core 版本回调签名可能不同，按实现核对。三版本独立保留：
- S3_UART_ESPNOW_DIAG：原广播诊断，IN/AIR/OUT 分层统计。
- S3_UART_ESPNOW_UNICAST：广播发现后单播 peer 锁存，频道1；稳态双向20Hz 台架及断电恢复通过。
- S3_FORM_STATUS_BRIDGE：FORM/STATUS 变长帧解析、类型/CRC/长度检查、队列与计数；只透传实验协议，无应用运动指令、身份认证或应用层重传；台架只开预期两块，非公共环境安全方案。
早期日志的 gap、cbFail、protoBad 可为历史累计，核对增量。当前最新 H7 动力台架维持本桥，不由 S3 下发运动指令。没有重新烧录或编译本归档。