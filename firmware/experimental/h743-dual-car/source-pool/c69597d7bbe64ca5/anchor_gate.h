#ifndef ANCHOR_GATE_H
#define ANCHOR_GATE_H
#include <stdint.h>
#include <string.h>

/* Bench evidence only: readback is H7 PE9, UART silence is not RF feedback. */
#define AG_QUIET_MS 500u
#define AG_BOOT_MS 6000u
#define AG_STREAM_LOST_MS 500u
#define AG_PIN_GRACE_MS 100u
#define AG_READY_FRAMES 5u
enum { AG_OK=0, AG_PIN_LOW=1, AG_BOOT_TIMEOUT=2, AG_STREAM_LOST=3 };
typedef struct {
 uint32_t changed,activity,last_frame,seq,bytes,errors;
 uint8_t on,pin,quiet,ready,ever_ready,fresh,fault;
} ag_t;

static inline void ag_init(ag_t *g,uint32_t now,uint32_t seq,uint32_t bytes,uint32_t errors){
 memset(g,0,sizeof(*g));g->changed=g->activity=g->last_frame=now;
 g->seq=seq;g->bytes=bytes;g->errors=errors;
}
static inline uint8_t ag_update(ag_t *g,uint8_t on,uint8_t pin,uint32_t now,
                               uint32_t seq,uint32_t bytes,uint32_t errors){
 if(on!=g->on){
  ag_init(g,now,seq,bytes,errors);g->on=on;
 }
 g->pin=pin;g->quiet=0;g->ready=0;
 if(bytes!=g->bytes || errors!=g->errors || seq!=g->seq){
  g->activity=now;g->bytes=bytes;g->errors=errors;
 }
 if(seq!=g->seq){
  g->seq=seq;g->last_frame=now;if(on && g->fresh<255u)++g->fresh;
 }
 if(!on){
  if(pin)g->activity=now;
  g->quiet=(uint8_t)(!pin && now-g->changed>=AG_QUIET_MS && now-g->activity>=AG_QUIET_MS);
  return AG_OK;
 }
 if(!pin && now-g->changed>=AG_PIN_GRACE_MS)g->fault=AG_PIN_LOW;
 if(pin && g->fresh>=AG_READY_FRAMES && now-g->last_frame<200u){g->ready=1;g->ever_ready=1;}
 if(g->ever_ready && now-g->last_frame>=AG_STREAM_LOST_MS)g->fault=AG_STREAM_LOST;
 if(!g->ever_ready && now-g->changed>=AG_BOOT_MS)g->fault=AG_BOOT_TIMEOUT;
 return g->fault;
}
#endif
