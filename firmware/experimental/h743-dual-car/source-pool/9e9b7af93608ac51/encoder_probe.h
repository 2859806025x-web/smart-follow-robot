#ifndef ENCODER_PROBE_H
#define ENCODER_PROBE_H

#include <stdint.h>
#include <stdio.h>

/* Vendor 4-channel motor board I2C protocol, pages 6-7:
 * 7-bit address 0x26. M1 high/low 0x20/0x21, M2 0x22/0x23,
 * M3 0x24/0x25, M4 0x26/0x27. Each register is big-endian 16-bit.
 * No motor commands or I2C writes to control registers in this probe.
 */
typedef struct {
    uint32_t prev, prev_ms, report_ms, ok, fail, torn;
    uint8_t have_prev, report_started;
} enc_probe_state_t;
static enc_probe_state_t enc_state[4];

static int enc_word(uint8_t reg,uint32_t *value)
{
    uint8_t b[2];
    if(i2cRead(0x26u,reg,2u,b)!=0) return 0;
    *value=((uint32_t)b[0]<<8)|b[1];
    return 1;
}

/* Reject inconsistent high words across rollover. */
static int enc_sample(unsigned i,uint32_t *value)
{
    const uint8_t hreg=(uint8_t)(0x20u+2u*i);
    uint32_t h,l,h2;
    for(unsigned k=0;k<2;k++) {
        if(!enc_word(hreg,&h)||!enc_word((uint8_t)(hreg+1u),&l)||
           !enc_word(hreg,&h2)) return 0;
        if(h==h2) {
            *value=(h<<16)|l;
            return 1;
        }
    }
    return -1;
}

/* Defined wrap-safe conversion, including INT32_MIN. */
static long enc_as_signed(uint32_t x)
{
    return x<=0x7fffffffu?(long)x:-1L-(long)(~x);
}

static void enc_report(unsigned i, uint32_t value, int result, uint32_t now)
{
    enc_probe_state_t *s = &enc_state[i];
    if(!s->report_started) {
        s->report_started=1u;
        s->report_ms=now;
    }
    if(result!=1) {
        if(result==0) s->fail++;
        else s->torn++;
        s->have_prev=0;
        if((uint32_t)(now-s->report_ms)>=500u) {
            printf("[ENC] M%u INVALID ok=%lu fail=%lu torn=%lu\r\n",
                   i+1u,(unsigned long)s->ok,(unsigned long)s->fail,
                   (unsigned long)s->torn);
            s->report_ms=now;
        }
        return;
    }
    s->ok++;
    if(!s->have_prev) {
        s->prev=value;
        s->prev_ms=now;
        s->have_prev=1u;
    }
    if((uint32_t)(now-s->report_ms)>=500u) {
        uint32_t dt=now-s->prev_ms;
        if(dt!=0u) {
            printf("[ENC] M%u raw=%ld d=%ld dt=%lu ok=%lu fail=%lu torn=%lu\r\n",
                   i+1u,enc_as_signed(value),enc_as_signed(value-s->prev),
                   (unsigned long)dt,(unsigned long)s->ok,
                   (unsigned long)s->fail,(unsigned long)s->torn);
        } else {
            printf("[ENC] M%u BASE raw=%ld ok=%lu fail=%lu torn=%lu\r\n",
                   i+1u,enc_as_signed(value),(unsigned long)s->ok,
                   (unsigned long)s->fail,(unsigned long)s->torn);
        }
        s->prev=value;
        s->prev_ms=now;
        s->report_ms=now;
    }
}
/* Sample both sides before printing any of the four readings. */
static void enc_poll(uint32_t now, odometry_t *odo, float left_scale, float right_scale,
                     float track_mm)
{
    static uint32_t last;
    if (now - last < 75u) return;
    last = now;
    uint32_t values[4] = {0};
    int results[4];
    for (unsigned i=0; i<4; ++i) results[i] = enc_sample(i,&values[i]);
    const uint32_t sample_ms = HAL_GetTick();
    if (results[0]==1 && results[1]==1 && results[2]==1 && results[3]==1)
        odometry_update(odo, values[1], values[3], values[0], values[2],
                        sample_ms, left_scale, right_scale, track_mm);
    else odo->fault=1;
    for (unsigned i=0;i<4;++i) enc_report(i,values[i],results[i],sample_ms);
}
#endif
