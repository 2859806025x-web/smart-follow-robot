/*
 * ESP32-S3 UART1 <-> ESP-NOW 透明桥
 *
 * 两块 ESP32-S3 烧同一份代码，均不需要改角色。
 * 作用：把 UART1(GPIO17=TX, GPIO18=RX) 收到的字节广播到另一块 S3，
 *       对端收到后原样写入自己的 UART1，实现 H743 <-> H743 透传测试。
 *
 * 接线（每块 S3 各自接自己的 H743）：
 *   H743 PE8 (UART7_TX) -> S3 GPIO18 (UART1_RX)
 *   S3 GPIO17 (UART1_TX) -> H743 PE7 (UART7_RX)
 *   GND <-> GND
 *
 * 测试方法：
 *   1) 两块 H743 都烧 UART7 测试固件（ESP_LINK_TEST=1）
 *   2) 两块 S3 烧本代码，串口监视器 115200
 *   3) 两块 H743 的 USART1 调试口应看到 ESP_TX PING rx=... 递增
 *   4) S3 串口监视器会打印 [BRIDGE] RX ... bytes
 *
 * 注意：这是透传测试版，不是正式 FORM/STATUS 协议版。
 */

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_mac.h>

static const uint8_t WIFI_CHANNEL = 1;
static const uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static const int LINK_RX = 18;  // 接 H743 PE8 (UART7_TX)
static const int LINK_TX = 17;  // 接 H743 PE7 (UART7_RX)

static const size_t MAX_PAYLOAD = 128;

typedef struct __attribute__((packed)) {
  uint8_t type;              // 0x10 = RAW
  uint8_t len;
  uint8_t data[MAX_PAYLOAD];
  uint16_t crc;
} RawFrame;

static HardwareSerial EspLink(1);
static uint8_t g_tx_buf[MAX_PAYLOAD];
static size_t g_tx_len = 0;
static uint32_t g_last_rx_ms = 0;

static uint16_t crc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; ++i) {
    crc ^= (uint16_t)data[i] << 8;
    for (uint8_t b = 0; b < 8; ++b) {
      if (crc & 0x8000) crc = (uint16_t)((crc << 1) ^ 0x1021);
      else crc = (uint16_t)(crc << 1);
    }
  }
  return crc;
}

static void flushUartToEspNow() {
  if (g_tx_len == 0) return;

  RawFrame f = {};
  f.type = 0x10;
  f.len = (uint8_t)g_tx_len;
  memcpy(f.data, g_tx_buf, g_tx_len);
  f.crc = 0;
  f.crc = crc16((const uint8_t *)&f, sizeof(f));

  esp_now_send(BROADCAST_MAC, (const uint8_t *)&f, sizeof(f));
  Serial.printf("[TX] UART->ESP %u bytes\n", (unsigned int)g_tx_len);
  g_tx_len = 0;
}

#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
static void onDataRecv(const esp_now_recv_info *info, const uint8_t *data, int len) {
  (void)info;
#else
static void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
  (void)mac;
#endif
  if (len != (int)sizeof(RawFrame)) return;

  RawFrame f;
  memcpy(&f, data, sizeof(f));
  uint16_t got = f.crc;
  f.crc = 0;
  if (crc16((const uint8_t *)&f, sizeof(f)) != got) return;
  if (f.type != 0x10 || f.len > MAX_PAYLOAD) return;

  EspLink.write(f.data, f.len);
  Serial.printf("[BRIDGE] RX %u bytes\n", (unsigned int)f.len);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[BOOT] ESP32-S3 UART-ESP-NOW bridge");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_ps(WIFI_PS_NONE);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  Serial.printf("[BOOT] MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.printf("[BOOT] channel=%u, UART1 TX=%d RX=%d\n",
                WIFI_CHANNEL, LINK_TX, LINK_RX);

  EspLink.begin(115200, SERIAL_8N1, LINK_RX, LINK_TX);

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ERR] esp_now_init failed");
    return;
  }
  esp_now_register_recv_cb(onDataRecv);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST_MAC, 6);
  peer.channel = WIFI_CHANNEL;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("[ERR] esp_now_add_peer failed");
    return;
  }
  Serial.println("[BOOT] ESP-NOW ready");
}

void loop() {
  uint32_t now = millis();

  // UART1 -> 缓冲 -> ESP-NOW
  while (EspLink.available()) {
    int c = EspLink.read();
    if (c < 0) break;
    g_last_rx_ms = now;
    if (g_tx_len < MAX_PAYLOAD) {
      g_tx_buf[g_tx_len++] = (uint8_t)c;
    }
    if (c == '\n' || g_tx_len >= MAX_PAYLOAD) {
      flushUartToEspNow();
    }
  }

  // 没有换行时，空闲 5ms 也把缓冲发出去
  if (g_tx_len > 0 && (uint32_t)(now - g_last_rx_ms) > 5) {
    flushUartToEspNow();
  }
}
