/*
 * 两块 ESP32-S3 的 ESP-NOW 两车编队通信测试
 *
 * 使用方法：
 *   1) 两块板都先烧 ROLE_LEADER = 1 的版本（领航车）
 *   2) 再把从车那块改成 ROLE_LEADER = 0 重新烧录
 *   3) 两块板用同一信道（默认 1），串口监视器 115200
 *   4) 领航板：周期性发 FORM，接收并打印 STATUS
 *      从车板：接收并打印 FORM，周期性发 STATUS
 *
 * 说明：这是 ESP-NOW 通信联调版，不含电机控制；x/y/yaw/speed 为模拟数据。
 *       调通后把 UART1 接 H743 UART7，把模拟数据换成 H743 的位姿/状态帧。
 */

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ===== 只改这里：1 = 领航车，0 = 从车 =====
#define ROLE_LEADER 0

static const uint8_t WIFI_CHANNEL = 1;  // 三车必须一致
static const uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef struct __attribute__((packed)) {
  uint8_t type;        // 1=FORM, 2=STATUS, 3=CMD
  uint16_t seq;
  int16_t x_mm;
  int16_t y_mm;
  int16_t yaw_deg;
  uint16_t speed_mms;
  uint16_t crc;
} Frame;

static uint16_t g_seq = 0;
static uint32_t g_last_form = 0;
static uint32_t g_last_status = 0;
static uint32_t g_last_print = 0;
static uint32_t g_rx_form = 0;
static uint32_t g_rx_status = 0;
static Frame g_last_rx;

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

static bool sendFrame(Frame &f) {
  f.crc = 0;
  f.crc = crc16((const uint8_t *)&f, sizeof(f));
  esp_err_t err = esp_now_send(BROADCAST_MAC, (const uint8_t *)&f, sizeof(f));
  return err == ESP_OK;
}

#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
static void onDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  (void)info;
  if (status != ESP_NOW_SEND_SUCCESS) {
    Serial.println("[TX] fail");
  }
}

static void onDataRecv(const esp_now_recv_info *info, const uint8_t *data, int len) {
  (void)info;
  if (len != (int)sizeof(Frame)) return;
#else
static void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  (void)mac_addr;
  if (status != ESP_NOW_SEND_SUCCESS) {
    Serial.println("[TX] fail");
  }
}

static void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
  (void)mac;
  if (len != (int)sizeof(Frame)) return;
#endif

  Frame f;
  memcpy(&f, data, sizeof(f));
  uint16_t got_crc = f.crc;
  f.crc = 0;
  if (crc16((const uint8_t *)&f, sizeof(f)) != got_crc) {
    Serial.println("[RX] CRC error");
    return;
  }

  g_last_rx = f;
  if (f.type == 1) g_rx_form++;
  else if (f.type == 2) g_rx_status++;
}

void setup() {
  Serial.begin(115200);
  delay(300);

#if ROLE_LEADER
  Serial.println("\n[BOOT] ESP32-S3 LEADER (领航车)");
#else
  Serial.println("\n[BOOT] ESP32-S3 FOLLOWER (从车)");
#endif
  Serial.print("[BOOT] MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.printf("[BOOT] channel=%u\n", WIFI_CHANNEL);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_ps(WIFI_PS_NONE);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ERR] esp_now_init failed");
    return;
  }
  esp_now_register_send_cb(onDataSent);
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

#if ROLE_LEADER
  // 领航：20Hz 发送 FORM（模拟位姿）
  if (now - g_last_form >= 50) {
    g_last_form = now;
    Frame f = {};
    f.type = 1;
    f.seq = g_seq++;
    f.x_mm = (int16_t)((g_seq * 5) % 1000);
    f.y_mm = 0;
    f.yaw_deg = 0;
    f.speed_mms = 150;
    sendFrame(f);
  }
#else
  // 从车：10Hz 发送 STATUS
  if (now - g_last_status >= 100) {
    g_last_status = now;
    Frame f = {};
    f.type = 2;
    f.seq = g_seq++;
    f.x_mm = 0;
    f.y_mm = 0;
    f.yaw_deg = 0;
    f.speed_mms = 0;
    sendFrame(f);
  }
#endif

  // 每 500ms 打印一次接收状态，避免刷屏
  if (now - g_last_print >= 500) {
    g_last_print = now;
#if ROLE_LEADER
    Serial.printf("[LEADER] RX_STATUS=%lu  last type=%u seq=%u x=%d y=%d yaw=%d speed=%d\n",
                  (unsigned long)g_rx_status, g_last_rx.type, g_last_rx.seq,
                  g_last_rx.x_mm, g_last_rx.y_mm, g_last_rx.yaw_deg, g_last_rx.speed_mms);
#else
    Serial.printf("[FOLLOWER] RX_FORM=%lu  last type=%u seq=%u x=%d y=%d yaw=%d speed=%d\n",
                  (unsigned long)g_rx_form, g_last_rx.type, g_last_rx.seq,
                  g_last_rx.x_mm, g_last_rx.y_mm, g_last_rx.yaw_deg, g_last_rx.speed_mms);
#endif
  }
}
