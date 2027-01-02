#ifndef PATH_SHADOW_H
#define PATH_SHADOW_H
#include <stdint.h>
#include <string.h>
/* Bench geometry: common frame, A starts at (0,0), B at (-500,0).
 * All distances are mm. Positive yaw/omega is left. No actuator access. */
#define PS_GAP 500
#define PS_LOOKAHEAD 200
#define PS_CAP 256u
typedef struct { int16_t s,x,y; } ps_point;
typedef struct {
    ps_point path[PS_CAP], latest;
    unsigned head,count;
    uint8_t started,fault,reason;
    float x,y,progress,remaining,target_x,target_y,v,w,left,right;
} ps_t;
static inline float ps_abs(float x){return x<0?-x:x;}
static inline float ps_min(float a,float b){return a<b?a:b;}
static inline float ps_clip(float x,float a,float b){return x<a?a:(x>b?b:x);}
static inline void ps_zero(ps_t*f,uint8_t reason){
    f->v=f->w=f->left=f->right=0; f->reason=reason;
}
static inline void ps_push(ps_t*f,ps_point p){
    f->path[f->head]=p; f->head=(f->head+1u)%PS_CAP;
    if(f->count<PS_CAP)++f->count;
}
static inline void ps_begin(ps_t*f){
    memset(f,0,sizeof(*f)); f->started=1;
    ps_point p={-PS_GAP,-PS_GAP,0};ps_push(f,p);
    p.s=p.x=0;ps_push(f,p);f->latest=p;
}
static inline void ps_receive(ps_t*f,ps_point p){
    if(!f->started||f->fault)return;
    float ds=(float)p.s-f->latest.s;
    float dx=(float)p.x-f->latest.x,dy=(float)p.y-f->latest.y;
    if(ds < -10 || ds > 100 || dx*dx+dy*dy>(ps_abs(ds)+10)*(ps_abs(ds)+10)){
        f->fault=1;ps_zero(f,7);return;
    }
    if(ds<=0)return;
    f->latest=p;
    if(p.s-f->path[(f->head+PS_CAP-1u)%PS_CAP].s>=10)ps_push(f,p);
}
static inline int ps_at(const ps_t*f,float s,float*x,float*y){
    if(!f->count||s>f->latest.s)return 0;
    unsigned i=(f->head+PS_CAP-f->count)%PS_CAP;
    ps_point a=f->path[i];
    if(s<a.s)return 0;
    if(s==a.s){*x=a.x;*y=a.y;return 1;}
    for(unsigned k=1;k<=f->count;++k){
        ps_point b=k==f->count?f->latest:f->path[(i+k)%PS_CAP];
        if(b.s==a.s)continue;
        if(s<=b.s){
            float t=(s-a.s)/(b.s-a.s);
            *x=a.x+t*(b.x-a.x); *y=a.y+t*(b.y-a.y);return 1;
        }
        a=b;
    }
    return 0;
}
/* Approximate progress along path from B's signed odometry. This is a
 * straight-alignment bench; large lateral departures are rejected. */
static inline void ps_compute(ps_t*f,float distance,float local_x,float local_y,
                              float hx,float hy,float track){
    ps_zero(f,0);
    f->x=local_x-PS_GAP; f->y=local_y; f->progress=distance-PS_GAP;
    f->remaining=f->latest.s-PS_GAP-f->progress;
    f->target_x=f->x;f->target_y=f->y;
    if(!f->started||f->fault){ps_zero(f,7);return;}
    if(f->remaining<=30){ps_zero(f,2);return;}
    float rx,ry;
    float ref=f->progress < -PS_GAP ? -PS_GAP : f->progress;
    float aim=ps_min(ref+PS_LOOKAHEAD,(float)f->latest.s);
    if(!ps_at(f,ref,&rx,&ry)||!ps_at(f,aim,&f->target_x,&f->target_y)){
        ps_zero(f,4);return;
    }
    float cross_x=rx-f->x,cross_y=ry-f->y;
    if(cross_x*cross_x+cross_y*cross_y>200.0f*200.0f){ps_zero(f,5);return;}
    float dx=f->target_x-f->x,dy=f->target_y-f->y;
    float ahead=hx*dx+hy*dy,lateral=-hy*dx+hx*dy;
    float den=dx*dx+dy*dy;
    if(ahead<40||den<1600){ps_zero(f,3);return;}
    float v=ps_clip(0.8f*(f->remaining-30),0,120);
    float max_w=ps_min(0.9f,2*v/track);
    float w=ps_clip(2*v*lateral/den,-max_w,max_w);
    float left=v-w*track*0.5f,right=v+w*track*0.5f;
    float peak=left>right?left:right;
    float scale=peak>150?150/peak:1;
    f->v=v*scale;f->w=w*scale;f->left=left*scale;f->right=right*scale;
    f->reason=1;
}
#endif
