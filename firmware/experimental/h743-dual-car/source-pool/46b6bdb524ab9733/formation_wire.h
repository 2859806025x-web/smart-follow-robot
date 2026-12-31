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