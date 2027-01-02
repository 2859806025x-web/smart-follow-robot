#ifndef POWER_GUARD_H
#define POWER_GUARD_H
#include <stdint.h>
#define PG_SPEED 40
#define PG_DURATION 2000u
#define PG_WINDOW 450u
#define PG_ARM_MS 10000u
/* Raw counts decrease for forward rolling, based on the observed odometry. */
static inline int32_t pg_forward(uint32_t old,uint32_t now){
 uint32_t d=old-now;
 return d<=0x7fffffffu?(int32_t)d:-1-(int32_t)(~d);
}
/* 0 ok, 1 stall/low motion, 2 reversed, 3 gross overspeed or unequal wheel travel.
   Called on synchronized sample windows, not on asynchronous debug print samples. */
static inline unsigned pg_check(const uint32_t *old,const uint32_t *now,float mm_per_count){
 float lo=100000.0f,hi=0;
 for(unsigned i=0;i<4;i++){
  float mm=pg_forward(old[i],now[i])*mm_per_count;
  if(mm < -2.0f)return 2;
  if(mm < 3.0f)return 1;
  if(mm>hi)hi=mm;
  if(mm<lo)lo=mm;
 }
 if(hi>60.0f || hi-lo>6.0f+0.35f*hi)return 3;
 return 0;
}
#endif

