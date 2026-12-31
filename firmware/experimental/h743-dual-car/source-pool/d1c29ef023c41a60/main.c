#include <stdio.h>
#include <string.h>
#include "main.h"
#include "usart.h"
#include "gpio.h"
#include "BSP_USART.h"
#include "bsp_pdoa.h"
#include "bsp_motor_usart.h"
#include "odometry_probe.h"
#include "encoder_probe.h"
#include "formation_wire.h"
#include "role_handover.h"
#include "anchor_gate.h"
#include "trace_follow.h"
#include "path_shadow.h"

#ifndef NODE_ID
#define NODE_ID 0
#endif
#if NODE_ID!=0 && NODE_ID!=1
#error invalid node id
#endif
#define NODE_NAME (NODE_ID==0?"A-NODE":"B-NODE")
#define TX_TYPE (NODE_ID==0?FW_FORM:FW_STATUS)
#define RX_TYPE (NODE_ID==0?FW_STATUS:FW_FORM)
#define LINK_MS 50u
#define ODO_TRACK_MM 130.0f
#define ODO_CALIBRATION_DISTANCE_MM 500.0f
/* Straight ground push, average absolute M2/M4 deltas.
 * A: 12.dat, 4035 and 4128. B: train21(1).dat, 4275 and 4245.
 * B's 500 mm run length is inferred from the test instructions.
 */
static const float odo_mm_per_count =
    ODO_CALIBRATION_DISTANCE_MM / (NODE_ID == 0 ? 4081.5f : 4260.0f);
static odometry_t odo;
static rh_t role;
static ag_t anchor;
static uint8_t anchor_gpio_initialized,anchor_last_fault;
static fw_parser_t parser;
static volatile uint8_t rx[64],head,tail,rx_error,kill;
static char cmd[12];
static unsigned cmdlen;
static uint8_t discard;
static uint32_t good,ignored,txfail,tx,seen,report_n;
static uint32_t last_sensor_seq,last_sensor_time,valid_run;
static uint8_t previous_on;
static tf_t tf;
static uint8_t trace_on,trace_peer_state;
static uint16_t trace_run, trace_s, trace_peer_s;
static int16_t trace_peer_x,trace_peer_y,trace_peer_v,trace_peer_w;
static uint32_t trace_epoch,trace_tick_ms,trace_peer_ms;

static uint8_t trace_safe(uint32_t now){
 if(!rh_live(&role,now)||role.phase!=RH_A||role.inhibit)return 0;
 if(NODE_ID==0)return role.on&&role.committed&&anchor.ready&&role.peer.quiet&&!role.peer.on;
 return !role.on&&role.quiet&&role.peer.on&&role.peer.epoch==role.epoch;
}
static void trace_stop(void){trace_on=0;tf_stop(&tf);trace_peer_state=0;}
static void trace_tick(uint32_t now){
 if(NODE_ID==0){
  if(!trace_on)return;
  if(!trace_safe(now)||trace_epoch!=role.epoch||now-trace_tick_ms>=TF_FRESH){trace_stop();return;}
  if(now-trace_tick_ms>=50u){
   trace_tick_ms=now;
   if(trace_s<TF_END){unsigned next=trace_s+10u;trace_s=(uint16_t)(next>TF_END?TF_END:next);}
  }
 }else{
  if(!trace_safe(now)){tf_stop(&tf);return;}
  if(now-trace_tick_ms>=50u){trace_tick_ms=now;tf_step(&tf,now);}
 }
}
static void trace_pack(uint8_t*p,uint32_t now){
 if(NODE_ID==0&&trace_on&&trace_safe(now)){
  tf_point q=tf_leader(trace_s);p[13]=1;fw_put16(p+14,trace_run);fw_put16(p+16,q.s);
  fw_put16(p+18,(uint16_t)q.x);fw_put16(p+20,(uint16_t)q.y);
  fw_put16(p+22,q.s==TF_END?0:200);p[26]=(uint8_t)(q.s==TF_END?2:1);
 }else if(NODE_ID==1&&tf.run&&trace_safe(now)){
  p[13]=2;fw_put16(p+14,tf.run);fw_put16(p+16,tf.leader_s);
  fw_put16(p+18,(uint16_t)(int16_t)tf.x);fw_put16(p+20,(uint16_t)(int16_t)tf.y);
  fw_put16(p+22,(uint16_t)(int16_t)tf.v);fw_put16(p+24,(uint16_t)(int16_t)(tf.w*1000.0f));
  p[26]=(uint8_t)(tf.bad?4:tf.active?(tf.settled?2:1):3);
 }
}
static int16_t trace_i16(const uint8_t*p){
 uint16_t v=fw_get16(p);return (int16_t)(v<=32767u?(int32_t)v:(int32_t)v-65536);
}
/* Real pose transport bench. Both anchors stay reset; B echoes the received
 * pose for comparison. Signed mm and centidegrees. No motor control. */
typedef struct { int16_t s,x,y,yaw; } real_pose_t;
static uint8_t real_on,real_peer;
static uint16_t real_run;
static uint32_t real_epoch,real_rx_ms,real_points,real_frames;
static real_pose_t real_last,real_echo;
static ps_t shadow;
static uint8_t shadow_armed;
static void shadow_cancel(void){
 shadow_armed=0;shadow.started=0;ps_zero(&shadow,6);
}
static uint8_t real_safe(uint32_t now){
 return rh_live(&role,now)&&role.phase==RH_OFF&&role.want==RH_OFF&&
        !role.on&&!role.peer.on&&role.peer.phase==RH_OFF&&
        role.peer.epoch==role.epoch&&role.quiet&&role.peer.quiet&&!role.inhibit;
}
static uint8_t real_valid(uint32_t now){
 return odo.started&&!odo.fault&&now-odo.last_ms<=300u&&
        tf_abs(odo.distance_mm)<32000.0f&&tf_abs(odo.x_mm)<32000.0f&&tf_abs(odo.y_mm)<32000.0f;
}
#include "power_guard.h"
#include "app_motor_usart.h"
static uint8_t power_armed,power_run,power_fault;
static uint32_t power_arm_ms,power_start,power_win_ms,power_zero_ms;
static uint32_t power_initial[4],power_window[4];
static void power_snapshot(uint32_t *p){
 p[0]=odo.last_left_front;p[1]=odo.last_left;p[2]=odo.last_right_front;p[3]=odo.last_right;
}
static int power_write(uint8_t reg,int target){
 uint8_t data[8]={0};
 if(reg==0x06u && target==-PG_SPEED){
  const uint16_t v=(uint16_t)(int16_t)target;
  for(unsigned i=0;i<4;i++){data[i*2]=(uint8_t)(v>>8);data[i*2+1]=(uint8_t)v;}
 }else if(reg!=0x07u || target!=0)return 0;
 return i2cWrite(0x26,reg,8,data)==0;
}
static void power_stop(const char *reason,unsigned fault){
 unsigned running=power_run;
 power_armed=power_run=0;
 if(fault)power_fault=1;
 unsigned ack=power_write(0x07,0);
 power_zero_ms=HAL_GetTick();
 if(!ack)power_fault=1;
 if(running){
  uint32_t n[4];power_snapshot(n);
  printf("[POWER] END reason=%s fault=%u zeroAck=%u elapsed=%lu M1=%ld M2=%ld M3=%ld M4=%ld\r\n",reason,(unsigned)power_fault,ack,(unsigned long)(power_zero_ms-power_start),(long)pg_forward(power_initial[0],n[0]),(long)pg_forward(power_initial[1],n[1]),(long)pg_forward(power_initial[2],n[2]),(long)pg_forward(power_initial[3],n[3]));
 }else printf("[POWER] STOP reason=%s fault=%u zeroAck=%u\r\n",reason,(unsigned)power_fault,ack);
}
static void power_init(void){
 if(!power_write(0x07,0)){power_fault=1;return;}
 /* Same 310 configuration as the previously tested speed bench. */
 send_motor_type(MOTOR_310);if(!g_i2c_ok)power_fault=1;HAL_Delay(100);
 send_pulse_phase(20);if(!g_i2c_ok)power_fault=1;HAL_Delay(100);
 send_pulse_line(13);if(!g_i2c_ok)power_fault=1;HAL_Delay(100);
 send_wheel_diameter(48.00f);if(!g_i2c_ok)power_fault=1;HAL_Delay(100);
 send_motor_deadzone(1600);if(!g_i2c_ok)power_fault=1;HAL_Delay(100);
 power_stop("BOOT",power_fault);
}
static int power_safe(uint32_t now){
 return !power_fault&&!kill&&!rx_error&&real_safe(now)&&real_valid(now)&&
  now-odo.last_ms<=150u&&!real_on&&!shadow_armed&&!trace_on;
}
static void power_tick(uint32_t now){
 if(power_run){
  if(!power_safe(now)){power_stop("GUARD",1);return;}
  uint32_t n[4];power_snapshot(n);
  for(unsigned i=0;i<4;i++)if(pg_forward(power_initial[i],n[i])*odo_mm_per_count < -3.0f){power_stop("REVERSE",1);return;}
  if(odo.last_ms-power_win_ms>=PG_WINDOW){
   unsigned e=pg_check(power_window,n,odo_mm_per_count);
   if(e){power_stop(e==1?"WHEEL_STALL":e==2?"REVERSE":"WHEEL_MISMATCH",1);return;}
   printf("[POWER] WINDOW ms=%lu M1=%ld M2=%ld M3=%ld M4=%ld guard=%u\r\n",(unsigned long)(odo.last_ms-power_win_ms),(long)pg_forward(power_window[0],n[0]),(long)pg_forward(power_window[1],n[1]),(long)pg_forward(power_window[2],n[2]),(long)pg_forward(power_window[3],n[3]),e);
   memcpy(power_window,n,sizeof(n));power_win_ms=odo.last_ms;
  }
  if(now-power_start>=PG_DURATION){power_stop("TIMEOUT",0);return;}
 }else{
  if(power_armed&&(!power_safe(now)||now-power_arm_ms>=PG_ARM_MS))power_stop("ARM_CANCEL",0);
  if(now-power_zero_ms>=100u){
   if(!power_write(0x07,0)){if(!power_fault)printf("[POWER] ZERO_FAILED CUT POWER\r\n");power_fault=1;power_armed=0;}
   power_zero_ms=HAL_GetTick();
  }
 }
}
static int power_command(const char *s,uint32_t now){
 if(!strcmp(s,"STOP")){power_stop("CMD",0);return 1;}
 if(power_run){power_stop("UNEXPECTED_CMD",1);return -1;}
 if(!strcmp(s,"ARM")){
  power_armed=0;
  if(!power_safe(now)||!power_write(0x07,0)){printf("[POWER] ARM DENIED\r\n");return -1;}
  power_arm_ms=HAL_GetTick();power_armed=1;printf("[POWER] ARMED 10s\r\n");return 1;
 }
 if(!strcmp(s,"FWD")){
  if(!power_armed||now-power_arm_ms<100u||now-power_arm_ms>=PG_ARM_MS||!power_safe(now)){power_stop("FWD_DENIED",0);return -1;}
  power_armed=0;power_snapshot(power_initial);memcpy(power_window,power_initial,sizeof(power_window));
  power_win_ms=odo.last_ms;power_start=HAL_GetTick();power_run=1;
  if(!power_write(0x06,-PG_SPEED)){power_stop("SPEED_I2C",1);return -1;}
  printf("[POWER] START all=-40 duration=2000\r\n");return 1;
 }
 if(power_armed)power_stop("OTHER_CMD",0);
 return 0;
}

static real_pose_t real_local(void){
 real_pose_t p={(int16_t)odo.distance_mm,(int16_t)odo.x_mm,(int16_t)odo.y_mm,
                (int16_t)(odo.yaw_rad*5729.57795f)};
 return p;
}
static void real_stop(void){
 real_on=0;real_peer=0;
 if(NODE_ID==1&&shadow.started)shadow_cancel();
}
static void real_tick(uint32_t now){
 if(real_on&&(!real_safe(now)||real_epoch!=role.epoch||
      (NODE_ID==0?(!real_valid(now)&&(odo.started||odo.fault||now-real_rx_ms>=300u)):now-real_rx_ms>=250u)))real_stop();
 if(real_peer&&now-real_rx_ms>=250u)real_peer=0;
 if(NODE_ID==1&&shadow_armed){
  if(!real_safe(now)||odo.fault){shadow_cancel();return;}
  if(shadow.started){
   if(!real_on||!real_valid(now)||now-real_rx_ms>=250u){shadow_cancel();return;}
   ps_compute(&shadow,odo.distance_mm,odo.x_mm,odo.y_mm,odo.heading_x,odo.heading_y,ODO_TRACK_MM);
  }
 }
}
static void real_pack(uint8_t*p,uint32_t now){
 if(!real_on||!real_safe(now)||real_epoch!=role.epoch)return;
 if(NODE_ID==0&&!real_valid(now))return;
 if(NODE_ID==1&&now-real_rx_ms>=250u)return;
 real_pose_t q=NODE_ID==0?real_local():real_last;
 p[13]=(uint8_t)(NODE_ID==0?3:4);
 fw_put16(p+14,real_run);fw_put16(p+16,(uint16_t)q.s);
 fw_put16(p+18,(uint16_t)q.x);fw_put16(p+20,(uint16_t)q.y);
 fw_put16(p+22,(uint16_t)q.yaw);p[26]=1;
}
static void real_receive(const uint8_t*p,uint32_t now){
 if(!real_safe(now)||p[26]!=1||!fw_get16(p+14)){
  if(NODE_ID==1)real_stop();return;
 }
 real_pose_t q={trace_i16(p+16),trace_i16(p+18),trace_i16(p+20),trace_i16(p+22)};
 if(q.yaw<-18000||q.yaw>18000)return;
 uint16_t run=fw_get16(p+14);
 if(NODE_ID==0){
  if(real_on&&p[13]==4&&run==real_run&&real_epoch==role.epoch){
   real_echo=q;real_peer=1;real_rx_ms=now;++real_frames;
  }
 }else if(p[13]==3){
  if(real_epoch!=role.epoch||real_run!=run||!real_on){
   if(q.s<-5||q.s>5||q.x<-5||q.x>5||q.y<-5||q.y>5||q.yaw<-200||q.yaw>200)return;
   real_epoch=role.epoch;real_run=run;real_points=0;real_frames=0;
   real_on=1;real_last=q;
   if(shadow.started)shadow_cancel();
   if(shadow_armed){
    if(real_valid(now)&&tf_abs(odo.distance_mm)<10&&tf_abs(odo.x_mm)<10&&
       tf_abs(odo.y_mm)<10&&tf_abs(odo.yaw_rad)<0.05f)ps_begin(&shadow);
    else shadow_cancel();
   }
  }
  if(!real_points||q.s!=real_last.s||q.x!=real_last.x||q.y!=real_last.y||q.yaw!=real_last.yaw)
   ++real_points;
  real_last=q;real_rx_ms=now;++real_frames;
  if(shadow_armed&&shadow.started){
   ps_point point={q.s,q.x,q.y};ps_receive(&shadow,point);
  }
 }else real_stop();
}
static void trace_receive(const uint8_t*p,uint32_t now){
 if(NODE_ID==0){
  if(trace_on&&trace_safe(now)&&p[13]==2&&fw_get16(p+14)==trace_run){
   trace_peer_state=p[26];trace_peer_s=fw_get16(p+16);
   trace_peer_x=trace_i16(p+18);trace_peer_y=trace_i16(p+20);
   trace_peer_v=trace_i16(p+22);trace_peer_w=trace_i16(p+24);trace_peer_ms=now;
   if(trace_peer_state==4)trace_stop();
  }
  return;
 }
 if(trace_epoch!=role.epoch){memset(&tf,0,sizeof(tf));trace_epoch=role.epoch;}
 if(!trace_safe(now)||!p[12]||p[13]!=1){tf_stop(&tf);return;}
 if(p[26]!=1&&p[26]!=2){tf_fail(&tf);return;}
 tf_point q={fw_get16(p+16),trace_i16(p+18),trace_i16(p+20)};
 tf_receive(&tf,fw_get16(p+14),q,(uint8_t)(p[26]==2),now);
}

void SystemClock_Config(void);
/* Existing USART1 IRQ vector entry. New firmware has NO motor commands. */
void motor_bench_rx_irq(void){
 uint32_t isr=USART1->ISR;
 if(isr&(USART_ISR_ORE|USART_ISR_FE|USART_ISR_NE|USART_ISR_PE)){
  USART1->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF|USART_ICR_PECF;
  USART1->RQR=USART_RQR_RXFRQ;rx_error=1;return;
 }
 if(isr&USART_ISR_RXNE_RXFNE){
  uint8_t c=(uint8_t)USART1->RDR;
  if(c=='!'){kill=1;return;}
  uint8_t n=(uint8_t)((head+1u)&63u);
  if(n==tail) rx_error=1;
  else {rx[head]=c;head=n;}
 }
}
static void debug_rx_start(void){
 HAL_NVIC_DisableIRQ(USART1_IRQn);
 USART1->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF|USART_ICR_PECF;
 USART1->RQR=USART_RQR_RXFRQ;
 USART1->CR3|=USART_CR3_EIE;
 USART1->CR1|=USART_CR1_RXNEIE_RXFNEIE;
 HAL_NVIC_ClearPendingIRQ(USART1_IRQn);
 HAL_NVIC_EnableIRQ(USART1_IRQn);
}
static void command(uint32_t now){
 uint8_t w=0,ok=0;
 cmd[cmdlen]=0;
 int pc=power_command(cmd,now);
 if(pc){printf("[CMD] %s accepted=%u request=0\r\n",cmd,(unsigned)(pc>0));return;}
  if(!strcmp(cmd,"ODOZERO")){shadow_cancel();real_stop();odometry_reset(&odo);ok=1;}
 else if(!strcmp(cmd,"ALIGN")){
  if(NODE_ID==1&&!real_on&&real_safe(now)&&real_valid(now)){
   memset(&shadow,0,sizeof(shadow));shadow_armed=1;odometry_reset(&odo);ok=1;
  }
 }
 else if(!strcmp(cmd,"REAL")){
  if(NODE_ID==0&&real_safe(now)&&real_valid(now)){
   trace_stop();real_stop();odometry_reset(&odo);
   if(++real_run==0)++real_run;
   real_epoch=role.epoch;real_on=1;real_frames=0;real_rx_ms=now;ok=1;
  }
 }
 else if(!strcmp(cmd,"TRACE")){
  if(NODE_ID==0&&trace_safe(now)){
   if(++trace_run==0)++trace_run;
   trace_on=1;trace_s=TF_LAG;trace_tick_ms=now;trace_epoch=role.epoch;trace_peer_state=0;ok=1;
  }
 }
 else if(!strcmp(cmd,"TRSTOP")){shadow_cancel();real_stop();trace_stop();ok=1;}
 else if(!strcmp(cmd,"OFF")){shadow_cancel();real_stop();trace_stop();rh_local_stop(&role,now);ok=1;}
 else if(!strcmp(cmd,"LEADA")){shadow_cancel();real_stop();trace_stop();w=RH_A;ok=rh_request(&role,w,now);}
 else if(!strcmp(cmd,"LEADB")){shadow_cancel();real_stop();trace_stop();w=RH_B;ok=rh_request(&role,w,now);}
 printf("[CMD] %s accepted=%u request=%u\r\n",cmd,(unsigned)ok,(unsigned)w);
}
static void debug_poll(uint32_t now){
 if(kill||rx_error){
  HAL_NVIC_DisableIRQ(USART1_IRQn);
  kill=rx_error=0;tail=head;cmdlen=discard=0;
  HAL_NVIC_EnableIRQ(USART1_IRQn);
  power_stop("RX_STOP",1);shadow_cancel();real_stop();trace_stop();rh_local_stop(&role,now);
  return;
 }
 while(tail!=head){
  uint8_t c=rx[tail];tail=(uint8_t)((tail+1u)&63u);
  if(c=='\r'||c=='\n')continue;
  if(c=='#'){
   if(!discard&&cmdlen)command(now);
   cmdlen=discard=0;continue;
  }
  if(cmdlen<sizeof(cmd)-1u && !discard)cmd[cmdlen++]=(char)c;
  else discard=1;
 }
}
/* V1 SIM envelope retained so existing S3 bridge can remain untouched.
   Mode 0xD4 adds simulated spatial trace; motor writes remain zero.
   Physical identity A=FORM, B=STATUS never changes. */
static size_t role_wire(uint8_t *packet){
 uint8_t p[FW_FORM_PAYLOAD]={0};
 rh_msg_t m=rh_message(&role);
 p[0]=NODE_ID;p[1]=RH_MODE;p[2]=FW_SIM;
 fw_put32(p+3,m.epoch);p[7]=m.phase;p[8]=m.on;p[9]=m.ack;
 p[10]=(uint8_t)(role.on && valid_run>=5u && HAL_GetTick()-last_sensor_time<150u);
 p[11]=m.quiet;
 p[12]=anchor.ready;
 trace_pack(p,HAL_GetTick());
 real_pack(p,HAL_GetTick());
 return fw_encode(packet,TX_TYPE,(uint16_t)tx,p,fw_expected(TX_TYPE));
}
static void link_poll(void){
 int c;uint32_t ts;
 while((c=UART7_PopTimed(&ts))>=0){
  if(!fw_feed(&parser,(uint8_t)c,ts))continue;
  const uint8_t *p=parser.data+7;
  if(parser.data[3]!=RX_TYPE || p[1]!=RH_MODE || HAL_GetTick()-ts>100u){
   ++ignored;continue;
  }
  rh_msg_t m={fw_get32(p+3),p[7],p[8],p[9],p[11]};
  if(rh_receive(&role,m,fw_get16(parser.data+5),ts)){++good;trace_receive(p,HAL_GetTick());real_receive(p,HAL_GetTick());}
  else ++ignored;
 }
}
/* PE9 -> anchor ST_NRST, open drain: 0=assert reset, 1=release (Hi-Z).
   Never drive high. Both devices must remain powered during this bench test.
   No hardware fail-safe when H7 power is removed/reset or during boot. */
static void anchor_pin_init(void){
 GPIO_InitTypeDef g={0};
 __HAL_RCC_GPIOE_CLK_ENABLE();
 HAL_GPIO_WritePin(GPIOE,GPIO_PIN_9,GPIO_PIN_RESET);
 g.Pin=GPIO_PIN_9;g.Mode=GPIO_MODE_OUTPUT_OD;g.Pull=GPIO_NOPULL;g.Speed=GPIO_SPEED_FREQ_LOW;
 HAL_GPIO_Init(GPIOE,&g);anchor_gpio_initialized=1;
}
static void physical_output(uint32_t now){
 HAL_GPIO_WritePin(GPIOE,GPIO_PIN_9,role.on?GPIO_PIN_SET:GPIO_PIN_RESET);
 uint8_t pin=(uint8_t)(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_9)==GPIO_PIN_SET);
 if(role.on && !anchor.on)anchor_last_fault=0;
 uint8_t fault=ag_update(&anchor,role.on,pin,now,g_pdoa.seq,PDOA_Bytes(),PDOA_Errors());
 role.quiet=anchor.quiet;
 if(role.on && fault){
  anchor_last_fault=fault;rh_off(&role,now);
  HAL_GPIO_WritePin(GPIOE,GPIO_PIN_9,GPIO_PIN_RESET);
  ag_update(&anchor,0,(uint8_t)(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_9)==GPIO_PIN_SET),now,g_pdoa.seq,PDOA_Bytes(),PDOA_Errors());
  role.quiet=0;
  printf("[ANCHOR_FAULT] node=%s code=%u gate=0\r\n",NODE_NAME,(unsigned)fault);
 }
}
static void logical_output(uint32_t now){
 HAL_GPIO_WritePin(GREEN_GPIO_Port,GREEN_Pin,role.on?GPIO_PIN_RESET:GPIO_PIN_SET);
 if(role.on!=previous_on){
  previous_on=role.on;valid_run=0;
  last_sensor_seq=g_pdoa.seq;last_sensor_time=now;
  printf("[GATE] node=%s logical=%u epoch=%lu actual=RESET_COMMAND_ONLY\r\n",
         NODE_NAME,(unsigned)role.on,(unsigned long)role.epoch);
 }
 if(g_pdoa.seq!=last_sensor_seq){
  last_sensor_seq=g_pdoa.seq;last_sensor_time=now;
  float d=g_pdoa.dist_cm,x=g_pdoa.x_cm,y=g_pdoa.y_cm;
  float rr=x*x+y*y,lo=d*0.7f-20.0f,hi=d*1.3f+20.0f;
  if(lo<0)lo=0;
  if(role.on && d>=20.0f && d<=600.0f && y>0 && rr>=lo*lo && rr<=hi*hi){
   if(valid_run<255u)++valid_run;
  }else valid_run=0;
 }
 if(!role.on || now-last_sensor_time>=150u)valid_run=0;
}
int main(void){
 uint32_t last_tx,last_report,report;
 SCB_EnableICache();SCB_EnableDCache();
 HAL_Init();SystemClock_Config();MX_GPIO_Init();
 anchor_pin_init();
 HAL_GPIO_WritePin(GREEN_GPIO_Port,GREEN_Pin,GPIO_PIN_SET);
 rh_init(&role,NODE_ID);
 MX_USART1_UART_Init();MX_USART2_UART_Init();MX_UART7_UART_Init();
 UART7_RxStart();debug_rx_start();PDOA_Init();
 ag_init(&anchor,HAL_GetTick(),g_pdoa.seq,PDOA_Bytes(),PDOA_Errors());
 Motor_Usart_init();power_init();odometry_reset(&odo);
 printf("\r\n[BOOT] POWERED ODOM BENCH node=%s motor=LOCAL_TEST_ONLY gate=PE9_OD mode=D4\r\n",NODE_NAME);
 printf("[CMD] A coordinator: LEADA# LEADB# OFF# TRACE# REAL# TRSTOP# ; B: ALIGN# ; either node: ODOZERO# or ! ; ARM# then FWD# (fixture only), STOP# or !\r\n");
 last_tx=last_report=HAL_GetTick();report=0;
 while(1){
  uint32_t now=HAL_GetTick();
  debug_poll(now);power_tick(HAL_GetTick());rh_tick(&role,now);physical_output(now);
  PDOA_Poll();now=HAL_GetTick();physical_output(now);UART7_Service();rh_tick(&role,now);
  link_poll();now=HAL_GetTick();rh_tick(&role,now);physical_output(now);logical_output(now);trace_tick(now);
  enc_poll(now,&odo,odo_mm_per_count,odo_mm_per_count,ODO_TRACK_MM);now=HAL_GetTick();real_tick(now);power_tick(HAL_GetTick());
  if(now-last_tx>=LINK_MS){
   uint8_t packet[FW_MAX_FRAME];
   last_tx+=((now-last_tx)/LINK_MS)*LINK_MS;
   size_t n=role_wire(packet);
   if(n&&HAL_UART_Transmit(&huart7,packet,(uint16_t)n,20u)==HAL_OK)++tx;
   else ++txfail;
  }
  if(now-last_report>=1000u){
   last_report=now;
   printf("[ROLE] node=%s epoch=%lu phase=%u wanted=%u gate=%u peerGate=%u peerEpoch=%lu peerPhase=%u ack=%u committed=%u link=%u fps=%lu txFail=%lu lost=%lu ignore=%lu inhibit=%u actual=RESET_COMMAND_ONLY\r\n",
    NODE_NAME,(unsigned long)role.epoch,(unsigned)role.phase,(unsigned)role.want,(unsigned)role.on,
    (unsigned)role.peer.on,(unsigned long)role.peer.epoch,(unsigned)role.peer.phase,(unsigned)role.peer.ack,
    (unsigned)role.committed,(unsigned)rh_live(&role,now),(unsigned long)(good-report),
    (unsigned long)txfail,(unsigned long)role.losses,(unsigned long)ignored,(unsigned)role.inhibit);
   report=good;
   printf("[ANCHOR] gate=%u pin=%u quiet=%u peerQuiet=%u ready=%u fresh=%u fault=%u since=%lu rf=UNVERIFIED\r\n",
    (unsigned)role.on,(unsigned)anchor.pin,(unsigned)anchor.quiet,(unsigned)role.peer.quiet,
    (unsigned)anchor.ready,(unsigned)anchor.fresh,(unsigned)anchor_last_fault,(unsigned long)(now-anchor.changed));
   printf("[SENSOR] node=%s validRun=%lu D=%d X=%d Y=%d motor=NO_AUTO_COMMANDS physical_gate=PE9_OD\r\n",NODE_NAME,
    (unsigned long)valid_run,(int)g_pdoa.dist_cm,(int)g_pdoa.x_cm,(int)g_pdoa.y_cm);
   if(NODE_ID==0){
    tf_point q=tf_leader(trace_s); 
    printf("[TRACE] SIM leader run=%u active=%u s=%u x=%d y=%d Bstate=%u Bs=%u Bx=%d By=%d Bv=%d Bw=%d Bage=%lu motor=NO_AUTO_COMMANDS\r\n",
     (unsigned)trace_run,(unsigned)trace_on,(unsigned)trace_s,(int)q.x,(int)q.y,
     (unsigned)(trace_on&&now-trace_peer_ms<TF_FRESH?trace_peer_state:0),(unsigned)trace_peer_s,
     (int)trace_peer_x,(int)trace_peer_y,(int)trace_peer_v,(int)trace_peer_w,(unsigned long)(now-trace_peer_ms));
   }else printf("[TRACE] SIM follower run=%u active=%u bad=%u settled=%u pts=%u s=%u x=%d y=%d targetX=%d targetY=%d err=%d v=%d w=%d age=%lu motor=NO_AUTO_COMMANDS\r\n",
    (unsigned)tf.run,(unsigned)tf.active,(unsigned)tf.bad,(unsigned)tf.settled,(unsigned)tf.count,
    (unsigned)tf.leader_s,(int)tf.x,(int)tf.y,(int)tf.refx,(int)tf.refy,(int)tf.err,
    (int)tf.v,(int)(tf.w*1000.0f),(unsigned long)(now-tf.last_rx));
   const unsigned odo_valid = odo.started && !odo.fault && now-odo.last_ms<=300u;
   printf("[ODO] valid=%u fault=%u Lmm=%ld Rmm=%ld Smm=%ld Xmm=%ld Ymm=%ld yaw_mdeg=%ld track_mm=130 local=1 motor=NO_AUTO_COMMANDS\r\n",
    odo_valid,(unsigned)odo.fault,(long)odo.left_mm,(long)odo.right_mm,
    (long)odo.distance_mm,(long)odo.x_mm,(long)odo.y_mm,(long)(odo.yaw_rad*57295.7795f));
   real_pose_t q=NODE_ID==0?(real_valid(now)?real_local():(real_pose_t){0}):real_last;
   printf("[REAL] node=%s run=%u active=%u frames=%lu pts=%lu s=%d x=%d y=%d yaw_cdeg=%d echo=%u echo_s=%d echo_x=%d echo_y=%d echo_yaw=%d motor=NO_AUTO_COMMANDS\r\n",
      NODE_NAME,(unsigned)real_run,(unsigned)real_on,(unsigned long)real_frames,(unsigned long)real_points,
      (int)q.s,(int)q.x,(int)q.y,(int)q.yaw,(unsigned)real_peer,
      (int)real_echo.s,(int)real_echo.x,(int)real_echo.y,(int)real_echo.yaw);
   if(NODE_ID==1)printf("[SHADOW] aligned=%u active=%u fault=%u reason=%u stored=%u gap=%u bx=%ld by=%ld bs=%ld errS=%ld aimX=%ld aimY=%ld v=%ld w_mrad=%ld left=%ld right=%ld motor=NO_AUTO_COMMANDS\r\n",
      (unsigned)shadow_armed,(unsigned)(shadow.started&&shadow_armed&&!shadow.fault),(unsigned)shadow.fault,
      (unsigned)shadow.reason,shadow.count,(unsigned)PS_GAP,(long)shadow.x,(long)shadow.y,(long)shadow.progress,
      (long)shadow.remaining,(long)shadow.target_x,(long)shadow.target_y,(long)shadow.v,(long)(1000.0f*shadow.w),
      (long)shadow.left,(long)shadow.right);
   printf("[POWER] armed=%u running=%u fault=%u target=%d\r\n",(unsigned)power_armed,(unsigned)power_run,(unsigned)power_fault,power_run?-PG_SPEED:0);
   PDOA_Report();UART7_Report();
  }
 }
}
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
    while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 5;
    RCC_OscInitStruct.PLL.PLLN = 192;
    RCC_OscInitStruct.PLL.PLLP = 2;
    RCC_OscInitStruct.PLL.PLLQ = 2;
    RCC_OscInitStruct.PLL.PLLR = 2;
    RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
    RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
    RCC_OscInitStruct.PLL.PLLFRACN = 0;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

void Error_Handler(void)
{
    if(anchor_gpio_initialized)HAL_GPIO_WritePin(GPIOE,GPIO_PIN_9,GPIO_PIN_RESET);
    __disable_irq();
    while (1)
    {
    }
}






