/*
 * SmartFollow H743 <-> ESP32-S3, FORM/STATUS V1 bench-only bridge.
 * Both S3s: identical sketch, channel 1, discovery broadcast then unicast.
 * Bench only: power on only the intended two S3 bridges. First CRC-valid simulated FORM or STATUS frame
 * source MAC is latched until reboot. No authentication or app-level retries.
 * Record the measurement baseline after BOTH report mode=UNICAST.
 * H743 PE8 TX -> S3 GPIO5 RX; S3 GPIO4 TX -> H743 PE7 RX; common GND.
 * Motor power OFF for bench tests. Keep both H7 on UART7_20Hz_V2.
 * UART frames are parsed by header/length/CRC. Only simulated V1 FORM/STATUS
 * frames are forwarded in this bench release. Motors must stay disconnected.
 * Do not reboot either board during a measurement window.
 */
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_mac.h>
#include <esp_idf_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

struct SeqStats;
#ifndef FORMATION_WIRE_H
#define FORMATION_WIRE_H
#include <stdint.h>
#include <stddef.h>

#define FW_VERSION 1u
#define FW_FORM 1u
#define FW_STATUS 2u
#define FW_FORM_PAYLOAD 29u
#define FW_STATUS_PAYLOAD 27u
#define FW_MAX_PAYLOAD 64u
#define FW_MAX_FRAME (9u+FW_MAX_PAYLOAD)
#define FW_SIM 0x80u
#define FW_ACK_VALID 0x40u
#define FW_WAIT 0x04u
#define FW_FORM_TIMEOUT 500u
#define FW_STATUS_TIMEOUT 1000u

/* V1: AA 55 | ver | type | payload length | seq LE16 | payload | CRC LE16.
 * CRC-16/CCITT-FALSE over version through payload, init FFFF, poly 1021.
 * ROLE: source 0 leader FORM, source 1 follower STATUS.
 * FORM: src:u8 mode:u8 flags:u8 tick:u32 x:i32 y:i32 yaw:i16
 *       v:i16 w:i16 path:u16 point:u16 slot1:u16 slot2:u16 (29 bytes).
 * STATUS: src:u8 mode:u8 flags:u8 tick:u32 x:i32 y:i32 yaw:i16
 *         battery:u16 front:u16 rear:u16 fault:u16 ack_form_seq:u16
 *         (27 bytes). 0xffff = unknown sensor, flags bit6 ACK valid.
 * All integers little-endian. Bit7 indicates simulated bench-only data.
 */
typedef struct {
  uint8_t data[FW_MAX_FRAME];
  uint8_t used;
  uint32_t last_ms;
  uint32_t bad, noise;
} fw_parser_t;

static inline uint16_t fw_get16(const uint8_t *p) {
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1]<<8));
}
static inline uint32_t fw_get32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static inline void fw_put16(uint8_t *p,uint16_t v) {
  p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
}
static inline void fw_put32(uint8_t *p,uint32_t v) {
  p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static inline uint16_t fw_crc16(const uint8_t *p, size_t n) {
  uint16_t crc=0xffffu;
  for(size_t i=0;i<n;++i) {
    crc ^= (uint16_t)p[i]<<8;
    for(unsigned j=0;j<8;++j)
      crc=(uint16_t)((crc&0x8000u)?((crc<<1)^0x1021u):(crc<<1));
  }
  return crc;
}
static inline size_t fw_expected(uint8_t type) {
  return type==FW_FORM?FW_FORM_PAYLOAD:type==FW_STATUS?FW_STATUS_PAYLOAD:0u;
}
static inline size_t fw_encode(uint8_t *out,uint8_t type,uint16_t seq,const uint8_t *payload,size_t n) {
  if(!n || n!=fw_expected(type) || n>FW_MAX_PAYLOAD) return 0;
  out[0]=0xAA;out[1]=0x55;out[2]=FW_VERSION;out[3]=type;out[4]=(uint8_t)n;
  fw_put16(out+5,seq);
  for(size_t i=0;i<n;++i) out[7+i]=payload[i];
  fw_put16(out+7+n,fw_crc16(out+2,5+n));
  return 9+n;
}
static inline int fw_valid(const uint8_t *p,size_t n) {
  if(n<9 || n>FW_MAX_FRAME || p[0]!=0xaa || p[1]!=0x55 || p[2]!=FW_VERSION) return 0;
  size_t sz=fw_expected(p[3]);
  if(!sz || p[4]!=sz || n!=sz+9) return 0;
  if(p[7]!=(p[3]==FW_FORM?0u:1u) || !(p[9]&FW_SIM)) return 0;
  return fw_crc16(p+2,sz+5)==fw_get16(p+sz+7);
}
/* Byte stream parser: validate fixed type length at header, CRC at full frame.
 * Inter-frame gap >30 ms discards an incomplete frame. A valid frame remains
 * in data[] until the next feed. Return the frame length or zero.
 */
static inline size_t fw_feed(fw_parser_t *s,uint8_t c,uint32_t now) {
  if(s->used && (uint32_t)(now-s->last_ms)>30u) { s->used=0; ++s->bad; }
  s->last_ms=now;
  if(s->used==0) {
    if(c==0xaa) {s->data[0]=c;s->used=1;} else ++s->noise;
    return 0;
  }
  if(s->used==1) {
    if(c==0x55) {s->data[1]=c;s->used=2;}
    else { ++s->bad;s->used=(uint8_t)(c==0xaa); }
    return 0;
  }
  s->data[s->used++]=c;
  if(s->used==5) {
    size_t sz=fw_expected(s->data[3]);
    if(s->data[2]!=FW_VERSION || !sz || s->data[4]!=sz) {
      ++s->bad;s->used=0; if(c==0xaa){s->data[0]=c;s->used=1;}return 0;
    }
  }
  if(s->used>=5 && s->used==(size_t)s->data[4]+9u) {
    size_t n=s->used;s->used=0;
    if(fw_valid(s->data,n)) return n;
    ++s->bad;
  }
  return 0;
}
#endif

static constexpr uint8_t CHANNEL = 1;
static constexpr int LINK_RX = 5, LINK_TX = 4;
static constexpr size_t MAX_PAYLOAD = 128;
static const uint8_t BROADCAST[6] = {0xff,0xff,0xff,0xff,0xff,0xff};
static uint8_t localMac[6], unicastDest[6];
static bool peerActive;
static uint32_t bcastTx, uniTx, pairFail, lastPairAttempt;
struct __attribute__((packed)) RawFrame {
  uint8_t type, len;
  uint8_t data[MAX_PAYLOAD];
  uint16_t crc;
};
static_assert(sizeof(RawFrame) == 132, "RawFrame wire format changed");
struct SeqStats {
  uint32_t n, gap, back, other, last;
  bool have;
};
struct RadioStats {
  SeqStats seq;
  uint32_t cbok, cbfail, rx, sizebad, crcbad, typebad, qdrop;
  int32_t rssi;
  uint8_t peer[6];
  bool hasPeer;
  uint32_t foreign, discoveryOther, protoBad;
};
static portMUX_TYPE radioMux = portMUX_INITIALIZER_UNLOCKED;
static RadioStats radio = {};
static SeqStats input = {}, output = {};
static uint32_t inBytes, outBytes, sendOK, sendFail, uartShort;
static uint32_t reportMs, previousIn, previousAir, previousOut;
static esp_err_t lastSendErr = ESP_OK;
static HardwareSerial EspLink(1);
static QueueHandle_t rxQueue;
static fw_parser_t uartParser;
static bool ready;

static uint16_t crc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xffff;
  for (size_t i=0; i<len; ++i) {
    crc ^= (uint16_t)data[i] << 8;
    for (unsigned b=0; b<8; ++b)
      crc = crc & 0x8000 ? (uint16_t)((crc<<1)^0x1021) : (uint16_t)(crc<<1);
  }
  return crc;
}
static void countSeq(SeqStats &s, const uint8_t *p, size_t n) {
  if(!fw_valid(p,n)) { ++s.other; return; }
  uint16_t v=fw_get16(p+5);
  if(s.have) {
    uint16_t d=(uint16_t)(v-(uint16_t)s.last);
    if(d==0 || d>=0x8000u) ++s.back;
    else s.gap += d-1u;
  }
  s.last=v; s.have=true; ++s.n;
}
static void sendPacket(const uint8_t *data,size_t len) {
  if(!len || len>MAX_PAYLOAD) return;
  RawFrame f={};
  f.type=0x10; f.len=(uint8_t)len;
  memcpy(f.data,data,len);
  countSeq(input,f.data,f.len);
  f.crc=crc16((const uint8_t*)&f,sizeof(f));
  const uint8_t *dest=peerActive ? unicastDest : BROADCAST;
  if(peerActive) ++uniTx; else ++bcastTx;
  esp_err_t r=esp_now_send(dest,(const uint8_t*)&f,sizeof(f));
  if(r==ESP_OK) ++sendOK;
  else { ++sendFail; lastSendErr=r; }
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5,5,0)
static void onSent(const esp_now_send_info_t *, esp_now_send_status_t status) {
#else
static void onSent(const uint8_t *, esp_now_send_status_t status) {
#endif
  portENTER_CRITICAL(&radioMux);
  if(status==ESP_NOW_SEND_SUCCESS) ++radio.cbok; else ++radio.cbfail;
  portEXIT_CRITICAL(&radioMux);
}

#if ESP_IDF_VERSION_MAJOR >= 5
static void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  const uint8_t *src=info ? info->src_addr : nullptr;
  int32_t rssi=(info && info->rx_ctrl) ? info->rx_ctrl->rssi : 0;
#else
static void onReceive(const uint8_t *src, const uint8_t *data, int len) {
  int32_t rssi=0; // unavailable via this callback on IDF4
#endif
  if(len!=(int)sizeof(RawFrame)) {
    portENTER_CRITICAL(&radioMux); ++radio.sizebad; portEXIT_CRITICAL(&radioMux); return;
  }
  RawFrame f;
  memcpy(&f,data,sizeof(f));
  uint16_t got=f.crc; f.crc=0;
  if(crc16((const uint8_t*)&f,sizeof(f))!=got) {
    portENTER_CRITICAL(&radioMux); ++radio.crcbad; portEXIT_CRITICAL(&radioMux); return;
  }
  if(f.type!=0x10 || f.len==0 || f.len>MAX_PAYLOAD) {
    portENTER_CRITICAL(&radioMux); ++radio.typebad; portEXIT_CRITICAL(&radioMux); return;
  }
  if(!fw_valid(f.data,f.len)) {
    portENTER_CRITICAL(&radioMux); ++radio.protoBad; portEXIT_CRITICAL(&radioMux); return;
  }
  portENTER_CRITICAL(&radioMux);
  // CRC-valid discovery only. Reject self, multicast and unrelated senders.
  if(!src || (src[0]&1) || memcmp(src,localMac,6)==0) {
    ++radio.foreign; portEXIT_CRITICAL(&radioMux); return;
  }
  if(!radio.hasPeer) {
    SeqStats probe={};
    countSeq(probe,f.data,f.len);
    if(probe.n!=1) {
      ++radio.discoveryOther; portEXIT_CRITICAL(&radioMux); return;
    }
    memcpy(radio.peer,src,6);
    radio.hasPeer=true;
  } else if(memcmp(src,radio.peer,6)!=0) {
    ++radio.foreign; portEXIT_CRITICAL(&radioMux); return;
  }
  ++radio.rx; radio.rssi=rssi;
  countSeq(radio.seq,f.data,f.len);
  portEXIT_CRITICAL(&radioMux);
  // Wi-Fi callback runs in task context. Never block on UART or USB here.
  if(xQueueSend(rxQueue,&f,0)!=pdTRUE) {
    portENTER_CRITICAL(&radioMux); ++radio.qdrop; portEXIT_CRITICAL(&radioMux);
  }
}

static bool check(const char *name,esp_err_t r) {
  if(r==ESP_OK) return true;
  Serial.printf("[ERR] %s: %s (%d)\n",name,esp_err_to_name(r),(int)r);
  return false;
}
static void updatePeer() {
  if(peerActive) return;
  uint32_t now=millis();
  if(lastPairAttempt && (uint32_t)(now-lastPairAttempt)<1000) return;
  uint8_t candidate[6]={};
  bool have=false;
  portENTER_CRITICAL(&radioMux);
  have=radio.hasPeer;
  if(have) memcpy(candidate,radio.peer,6);
  portEXIT_CRITICAL(&radioMux);
  if(!have) return;
  lastPairAttempt=now;
  esp_now_peer_info_t peer={};
  memcpy(peer.peer_addr,candidate,6);
  peer.channel=CHANNEL; peer.ifidx=WIFI_IF_STA; peer.encrypt=false;
  esp_err_t result=esp_now_add_peer(&peer);
  if(result!=ESP_OK && result!=ESP_ERR_ESPNOW_EXIST) {
    ++pairFail;
    Serial.printf("[PAIR] add-peer error=%d; still discovering\n",(int)result);
    return;
  }
  memcpy(unicastDest,candidate,6);
  peerActive=true;
  Serial.printf("[PAIR] mode=UNICAST peer=%02X:%02X:%02X:%02X:%02X:%02X\n",
    candidate[0],candidate[1],candidate[2],candidate[3],candidate[4],candidate[5]);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n[BOOT] S3 FORM/STATUS V1 BENCH (auto-pair unicast)");
  EspLink.setRxBufferSize(1024);
  EspLink.begin(115200,SERIAL_8N1,LINK_RX,LINK_TX);
  rxQueue=xQueueCreate(32,sizeof(RawFrame));
  if(!rxQueue) { Serial.println("[ERR] rxQueue allocation failed"); return; }
  if(!WiFi.mode(WIFI_STA)) { Serial.println("[ERR] WiFi.mode failed"); return; }
  WiFi.disconnect();
  if(!check("power-save",esp_wifi_set_ps(WIFI_PS_NONE))) return;
  if(!check("channel",esp_wifi_set_channel(CHANNEL,WIFI_SECOND_CHAN_NONE))) return;
  if(!check("MAC",esp_read_mac(localMac,ESP_MAC_WIFI_STA))) return;
  Serial.printf("[BOOT] MAC %02X:%02X:%02X:%02X:%02X:%02X channel=%u UART1 TX=%d RX=%d\n",
    localMac[0],localMac[1],localMac[2],localMac[3],localMac[4],localMac[5],CHANNEL,LINK_TX,LINK_RX);
  if(!check("init",esp_now_init())) return;
  if(!check("recv-cb",esp_now_register_recv_cb(onReceive))) return;
  if(!check("send-cb",esp_now_register_send_cb(onSent))) return;
  esp_now_peer_info_t peer={};
  memcpy(peer.peer_addr,BROADCAST,6);
  peer.channel=CHANNEL; peer.ifidx=WIFI_IF_STA; peer.encrypt=false;
  if(!check("add-peer",esp_now_add_peer(&peer))) return;
  reportMs=millis();
  ready=true;
  Serial.println("[BOOT] ESP-NOW ready");
}
void loop() {
  if(!ready) { delay(500); return; }
  updatePeer();
  for(unsigned i=0; i<512 && EspLink.available(); ++i) {
    int c=EspLink.read(); if(c<0) break;
    ++inBytes;
    size_t n=fw_feed(&uartParser,(uint8_t)c,millis());
    if(n) sendPacket(uartParser.data,n);
  }
  RawFrame f;
  for(unsigned i=0; i<32 && xQueueReceive(rxQueue,&f,0)==pdTRUE; ++i) {
    size_t written=EspLink.write(f.data,f.len);
    outBytes+=(uint32_t)written;
    if(written==f.len) countSeq(output,f.data,f.len);
    else ++uartShort;
  }
  uint32_t now=millis();
  if((uint32_t)(now-reportMs)>=1000) {
    RadioStats r;
    portENTER_CRITICAL(&radioMux); r=radio; portEXIT_CRITICAL(&radioMux);
    Serial.printf("[IN] n=%lu fps=%lu gap=%lu back=%lu other=%lu bytes=%lu sendOK=%lu sendFail=%lu lastErr=%d cbOK=%lu cbFail=%lu\n",
      (unsigned long)input.n,(unsigned long)(input.n-previousIn),(unsigned long)input.gap,
      (unsigned long)input.back,(unsigned long)input.other,(unsigned long)inBytes,
      (unsigned long)sendOK,(unsigned long)sendFail,(int)lastSendErr,
      (unsigned long)r.cbok,(unsigned long)r.cbfail);
    Serial.printf("[AIR] n=%lu fps=%lu gap=%lu back=%lu other=%lu packets=%lu sizeBad=%lu crcBad=%lu typeBad=%lu qDrop=%lu rssi=%ld peer=%02X:%02X:%02X:%02X:%02X:%02X\n",
      (unsigned long)r.seq.n,(unsigned long)(r.seq.n-previousAir),(unsigned long)r.seq.gap,
      (unsigned long)r.seq.back,(unsigned long)r.seq.other,(unsigned long)r.rx,
      (unsigned long)r.sizebad,(unsigned long)r.crcbad,(unsigned long)r.typebad,
      (unsigned long)r.qdrop,(long)r.rssi,r.peer[0],r.peer[1],r.peer[2],r.peer[3],r.peer[4],r.peer[5]);
    Serial.printf("[OUT] n=%lu fps=%lu gap=%lu back=%lu other=%lu bytes=%lu short=%lu queue=%u interval=%lu\n",
      (unsigned long)output.n,(unsigned long)(output.n-previousOut),(unsigned long)output.gap,
      (unsigned long)output.back,(unsigned long)output.other,(unsigned long)outBytes,
      (unsigned long)uartShort,(unsigned)uxQueueMessagesWaiting(rxQueue),(unsigned long)(now-reportMs));
    Serial.printf("[MODE] mode=%s bcastTx=%lu uniTx=%lu pairFail=%lu foreign=%lu discoveryOther=%lu protoBad=%lu frameBad=%lu noise=%lu\n",
      peerActive?"UNICAST":"DISCOVERY",(unsigned long)bcastTx,(unsigned long)uniTx,
      (unsigned long)pairFail,(unsigned long)r.foreign,(unsigned long)r.discoveryOther,(unsigned long)r.protoBad,
      (unsigned long)uartParser.bad,(unsigned long)uartParser.noise);
    previousIn=input.n; previousAir=r.seq.n; previousOut=output.n; reportMs=now;
  }
  delay(1);
}