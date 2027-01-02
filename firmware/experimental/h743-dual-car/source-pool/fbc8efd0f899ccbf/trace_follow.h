#ifndef TRACE_FOLLOW_H
#define TRACE_FOLLOW_H
#include <stdint.h>
#include <string.h>
/* SIM ONLY. No physical actuation or odometry. millimetres, radians, +x forward, +y left.
 * Leader initially 1 m in front of aligned virtual follower; prehistory is synthetic.
 * 20 Hz sample, lag along the travelled path, not Euclidean range. */
#define TF_LAG 1000u
#define TF_END 4142u
#define TF_CAP 256u
#define TF_FRESH 150u
typedef struct {uint16_t s; int16_t x,y;} tf_point;
typedef struct {
 tf_point p[TF_CAP]; uint16_t head,count,run,leader_s;
 uint32_t last_rx; uint8_t active,bad,done,settled;
 float x,y,hx,hy,v,w,refx,refy,err;
} tf_t;
static inline float tf_abs(float a){return a<0?-a:a;}
static inline float tf_clip(float a,float l,float h){return a<l?l:(a>h?h:a);}
static inline float tf_sqrt(float a){
 if(a<=0)return 0;
 float x=a>1?a:1;
 for(unsigned i=0;i<18;i++)x=0.5f*(x+a/x);
 return x;
}
static inline tf_point tf_leader(uint16_t s){
 tf_point p={s,0,0};
 if(s<=2000u){p.x=(int16_t)s;return p;}
 if(s>=2942u){p.x=2600;p.y=(int16_t)(600+s-2942u);return p;}
 /* sin/cos Taylor on [0,pi/2], sub-mm approximation for radius=600 mm. */
 float t=(float)(s-2000u)*1.57079632679f/942.0f, z=t*t;
 float sn=t*(1.0f-z/6.0f+z*z/120.0f-z*z*z/5040.0f+z*z*z*z/362880.0f);
 float cs=1.0f-z/2.0f+z*z/24.0f-z*z*z/720.0f+z*z*z*z/40320.0f-z*z*z*z*z/3628800.0f;
 p.x=(int16_t)(2000.5f+600.0f*sn);p.y=(int16_t)(0.5f+600.0f*(1.0f-cs));return p;
}
static inline void tf_push(tf_t *f,tf_point p){
 f->p[f->head]=p;f->head=(uint16_t)((f->head+1u)%TF_CAP);if(f->count<TF_CAP)f->count++;
}
static inline void tf_stop(tf_t*f){f->active=0;f->v=f->w=0;}
static inline void tf_fail(tf_t*f){tf_stop(f);f->bad=1;}
static inline void tf_init(tf_t*f,uint16_t run,uint32_t now){
 memset(f,0,sizeof(*f));f->run=run;f->active=1;f->hx=1;f->last_rx=now;f->leader_s=TF_LAG;
 for(unsigned s=0;s<=TF_LAG;s+=100u)tf_push(f,tf_leader((uint16_t)s));
}
static inline uint8_t tf_receive(tf_t*f,uint16_t run,tf_point p,uint8_t done,uint32_t now){
 if(!run||done>1u||p.s<TF_LAG||p.s>TF_END||(done!=(p.s==TF_END)))return 0;
 if(run!=f->run){
  tf_init(f,run,now);
  if(p.s>TF_LAG+100u){tf_fail(f);return 0;}
 }
 if(!f->active||f->bad)return 0;
 tf_point last=f->p[(f->head+TF_CAP-1u)%TF_CAP];
 if(p.s<last.s||p.s-last.s>100u){tf_fail(f);return 0;}
 float ds=(float)(p.s-last.s),dx=(float)p.x-last.x,dy=(float)p.y-last.y;
 if((ds==0&&(dx!=0||dy!=0))||dx*dx+dy*dy>(ds+3)*(ds+3)){tf_fail(f);return 0;}
 if(p.s!=last.s)tf_push(f,p);
 f->leader_s=p.s;f->last_rx=now;f->done=done;return 1;
}
static inline uint8_t tf_at(const tf_t*f,uint16_t s,float*x,float*y){
 if(!f->count)return 0;
 unsigned i=(f->head+TF_CAP-f->count)%TF_CAP;
 tf_point a=f->p[i];if(s<a.s)return 0;
 if(s==a.s){*x=a.x;*y=a.y;return 1;}
 for(unsigned k=1;k<f->count;k++){
  tf_point b=f->p[(i+k)%TF_CAP];
  if(s<=b.s){
   float t=(float)(s-a.s)/(float)(b.s-a.s);
   *x=(float)a.x+t*((float)b.x-a.x);*y=(float)a.y+t*((float)b.y-a.y);return 1;
  }a=b;
 }
 return 0;
}
static inline void tf_step(tf_t*f,uint32_t now){
 f->v=f->w=0;
 if(!f->active)return;
 if(now-f->last_rx>=TF_FRESH){tf_fail(f);return;}
 uint16_t ref=(uint16_t)(f->leader_s-TF_LAG);
 uint16_t aim=(uint16_t)(ref+250u);
 if(f->done && aim>ref)aim=ref;
 float ax,ay;
 if(!tf_at(f,ref,&f->refx,&f->refy)||!tf_at(f,aim,&ax,&ay)){tf_fail(f);return;}
 float rx=f->refx-f->x,ry=f->refy-f->y, ex=ax-f->x,ey=ay-f->y;
 f->err=tf_sqrt(rx*rx+ry*ry);
 float ahead=ex*f->hx+ey*f->hy, lateral=-ex*f->hy+ey*f->hx;
 float along=rx*f->hx+ry*f->hy;
 if(f->done&&f->err<30.0f){f->settled=1;return;}
 if(ahead<=0.0f){if(f->done&&f->err<50.0f)f->settled=1;return;}
 float v=tf_clip((f->done?0.0f:200.0f)+1.4f*along,0.0f,300.0f);
 if(f->done)v=tf_clip(v,0.0f,120.0f);
 float den=ex*ex+ey*ey;
 float w=den>1.0f?tf_clip(2.0f*v*lateral/den,-1.2f,1.2f):0;
 f->v=v;f->w=w;
 /* Ideal differential-drive model. 50 ms; normalized first-order rotation. */
 float ux=f->hx-0.05f*w*f->hy,uy=f->hy+0.05f*w*f->hx;
 float n=tf_sqrt(ux*ux+uy*uy);
 if(n<0.5f){tf_fail(f);return;} 
 f->hx=ux/n;f->hy=uy/n;f->x+=0.05f*v*f->hx;f->y+=0.05f*v*f->hy;
}
#endif
