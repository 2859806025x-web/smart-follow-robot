#ifndef ROLE_HANDOVER_H
#define ROLE_HANDOVER_H
#include <stdint.h>
#include <string.h>
/* Double-car BENCH state machine. A is fixed coordinator, either node can
   own logical UWB. OFF acknowledgement is logical only, not electrical sensing.
   Both endpoints stop on loss. Never treat this bench protocol as a safety relay. */
enum { RH_OFF=0, RH_A=1, RH_B=2 };
#define RH_LEASE_MS 400u
#define RH_GUARD_MS 750u
#define RH_ACQUIRE_MS 2500u
#define RH_CONFIRM_MS 700u
#define RH_MODE 0xD4u
typedef struct {
 uint32_t epoch;
 uint8_t phase,on,ack,quiet;
} rh_msg_t;
typedef struct {
 uint8_t id,phase,want,on,armed,committed,have,inhibit,quiet;
 uint16_t last_seq;
 uint32_t epoch,last_rx,started,grant_at,losses,denied;
 rh_msg_t peer;
} rh_t;
static inline void rh_init(rh_t *r,uint8_t id){
 memset(r,0,sizeof(*r)); r->id=id; r->epoch=(id==0)?1u:0u;
}
static inline uint8_t rh_live(const rh_t *r,uint32_t now){
 return r->have && (uint32_t)(now-r->last_rx)<RH_LEASE_MS;
}
static inline void rh_off(rh_t *r,uint32_t now){
 if(r->id==0){if(++r->epoch==0u) r->epoch=1u;}
 else r->epoch=0u;
 r->quiet=0;r->phase=RH_OFF;r->want=RH_OFF;r->on=0;r->armed=0;r->committed=0;
 r->started=now;r->grant_at=now;
}
/* Local B stop is latched through subsequent received messages until reboot.
   A stop cancels its pending selection and requires a new operator request. */
static inline void rh_local_stop(rh_t *r,uint32_t now){
 rh_off(r,now);if(r->id==1)r->inhibit=1;
}
/* Only A initiates; OFF always allowed. No automatic rediscovery grant. */
static inline uint8_t rh_request(rh_t *r,uint8_t want,uint32_t now){
 if(r->id!=0 || want>RH_B){++r->denied;return 0;}
 rh_off(r,now);
 if(want!=RH_OFF && !rh_live(r,now)){++r->denied;return 0;}
 r->want=want;return 1;
}
static inline rh_msg_t rh_message(const rh_t *r){
 rh_msg_t m={r->epoch,r->phase,r->on,(uint8_t)(r->id==1 && r->armed && (r->on || r->quiet)),r->quiet};
 return m;
}
static inline uint8_t rh_peer_off_ack(const rh_t *r){
 return r->peer.epoch==r->epoch && r->peer.phase==RH_OFF && !r->peer.on && r->peer.ack && r->peer.quiet;
}
static inline uint8_t rh_peer_grant_ack(const rh_t *r){
 return r->peer.epoch==r->epoch && r->peer.phase==r->phase && r->peer.ack &&
        r->peer.on==(uint8_t)(r->phase==RH_B) &&
        (r->phase==RH_B || r->peer.quiet);
}
static inline void rh_tick(rh_t *r,uint32_t now){
 if(r->have && !rh_live(r,now)){
  r->have=0;++r->losses;rh_off(r,now);return;
 }
 if(r->id==1)return;
 if(r->phase==RH_OFF && r->want!=RH_OFF){
  if(!rh_live(r,now) || (uint32_t)(now-r->started)>=RH_ACQUIRE_MS){rh_off(r,now);return;}
  if((uint32_t)(now-r->started)>=RH_GUARD_MS && r->quiet && rh_peer_off_ack(r)){
   r->phase=r->want;r->grant_at=now;r->committed=0;
  }
 }else if(r->phase!=RH_OFF){
  if(!rh_live(r,now) || (!r->on && !r->quiet)){rh_off(r,now);return;}
  if(rh_peer_grant_ack(r)){
   r->committed=1;r->on=(uint8_t)(r->phase==RH_A);if(r->on)r->quiet=0;
  }else if(r->committed || (uint32_t)(now-r->grant_at)>=RH_CONFIRM_MS){
   rh_off(r,now);
  }
 }
}
/* Returns 1 only for a fresh syntactically valid peer frame. */
static inline uint8_t rh_receive(rh_t *r,rh_msg_t m,uint16_t seq,uint32_t now){
 rh_tick(r,now);
 if(m.phase>RH_B || m.on>1 || m.ack>1 || m.quiet>1 || (m.on && m.quiet))return 0;
 if(r->id==1 && (m.ack || m.epoch==0u || (m.on && m.phase!=RH_A)))return 0;
 if(r->id==0 && m.on && (m.phase!=RH_B || !m.ack))return 0;
 if(r->have){
  uint16_t d=(uint16_t)(seq-r->last_seq);
  if(!d || d>=0x8000u)return 0;
 }
 r->have=1;r->last_seq=seq;r->last_rx=now;r->peer=m;
 if(r->id==1){
  if(r->inhibit){rh_off(r,now);return 1;}
  if(m.phase==RH_OFF){
   if(r->on)r->quiet=0;
   r->epoch=m.epoch;r->phase=RH_OFF;r->on=0;r->armed=1;r->committed=0;
  }else if(r->armed && m.epoch==r->epoch &&
           (r->phase==RH_OFF || r->phase==m.phase) &&
           (m.phase!=RH_B || (m.quiet && (r->on || r->quiet)))){
   r->phase=m.phase;r->on=(uint8_t)(m.phase==RH_B);if(r->on)r->quiet=0;
  }else{
   rh_off(r,now);
  }
 }
 rh_tick(r,now);
 return 1;
}
#endif

