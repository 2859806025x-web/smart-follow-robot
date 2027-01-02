#ifndef MOTOR_SPEED_BENCH_H
#define MOTOR_SPEED_BENCH_H

/* Only explicit local USART1 commands can request a one-shot movement.
 * FOLLOW_DRY_RUN remains 1: PDoA and ESP-NOW cannot actuate.
 * With motors energized use a secure elevated test fixture and physical
 * power cut. A failed I2C stop, driver failure or MCU hang can leave
 * motor driver applying the last command. Never run on the floor.
 */
#define MB_DURATION_MS 600u
#define MB_SETPOINT 40
#define MB_ARM_MS 10000u
#define MB_RX_CAP 128u
#define MB_SAMPLE_MAX_MS 120u

static volatile uint8_t mb_rx[MB_RX_CAP];
static volatile uint16_t mb_head,mb_tail;
static volatile uint8_t mb_rx_error,mb_kill;
static uint8_t mb_armed,mb_running,mb_fault,mb_wheel;
static int16_t mb_target;
static uint32_t mb_arm_ms,mb_start,mb_stop_ms,mb_start_raw;
static char mb_cmd[16];
static unsigned mb_len;
static uint8_t mb_discard;

void motor_bench_rx_irq(void)
{
    uint32_t isr=USART1->ISR;
    if(isr&(USART_ISR_ORE|USART_ISR_FE|USART_ISR_NE|USART_ISR_PE)) {
        USART1->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF|USART_ICR_PECF;
        USART1->RQR=USART_RQR_RXFRQ;
        mb_rx_error=1u;
        return;
    }
    if(isr&USART_ISR_RXNE_RXFNE) {
        uint8_t c=(uint8_t)USART1->RDR;
        if(c=='!') {
            mb_kill=1u;
            return;
        }
        uint16_t next=(uint16_t)((mb_head+1u)&(MB_RX_CAP-1u));
        if(next==mb_tail) mb_rx_error=1u;
        else {mb_rx[mb_head]=c;mb_head=next;}
    }
}

static void mb_rx_init(void)
{
    HAL_NVIC_DisableIRQ(USART1_IRQn);
    USART1->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF|USART_ICR_PECF;
    USART1->RQR=USART_RQR_RXFRQ;
    USART1->CR3|=USART_CR3_EIE;
    USART1->CR1|=USART_CR1_RXNEIE_RXFNEIE;
    HAL_NVIC_ClearPendingIRQ(USART1_IRQn);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
}

static int mb_write(uint8_t reg,unsigned channel,int16_t target)
{
    uint8_t data[8]={0};
    if(reg==0x06u && channel<4u && (target==MB_SETPOINT || target==-MB_SETPOINT)) {
        uint16_t bits=(uint16_t)target;
        data[2u*channel]=(uint8_t)(bits>>8);
        data[2u*channel+1u]=(uint8_t)bits;
    } else if(reg!=0x07u || target!=0) {
        return 0;
    }
    return i2cWrite(0x26u,reg,8u,data)==0;
}

static int mb_samples_ok(uint32_t now)
{
    for(unsigned i=0;i<4u;i++) {
        if(!enc_state[i].latest_valid ||
           (uint32_t)(now-enc_state[i].latest_ms)>MB_SAMPLE_MAX_MS) return 0;
    }
    return 1;
}

static void mb_stop(const char *reason,uint8_t fault)
{
    uint8_t was_running=mb_running;
    mb_armed=0u;
    mb_running=0u;
    if(fault) mb_fault=1u;
    int ack=mb_write(0x07u,0u,0);
    mb_stop_ms=HAL_GetTick();
    if(!ack) mb_fault=1u;
    if(was_running)
        printf("[MOTOR] END M%u target=%d d=%ld elapsed=%lu latest=%u reason=%s pwmAck=%u\r\n",
            (unsigned)mb_wheel+1u,(int)mb_target,
            enc_as_signed(enc_state[mb_wheel].latest-mb_start_raw),
            (unsigned long)(mb_stop_ms-mb_start),(unsigned)enc_state[mb_wheel].latest_valid,reason,(unsigned)ack);
    else printf("[MOTOR] STOP reason=%s pwmAck=%u\r\n",reason,(unsigned)ack);
    if(mb_fault) printf("[MOTOR] FAULT LOCKED; cut motor power, investigate, reset\r\n");
}

static void mb_guard(uint32_t now)
{
    if(mb_kill || mb_rx_error) {
        uint8_t fault=mb_rx_error;
        HAL_NVIC_DisableIRQ(USART1_IRQn);
        mb_kill=0u;mb_rx_error=0u;mb_tail=mb_head;mb_len=0u;mb_discard=0u;
        HAL_NVIC_EnableIRQ(USART1_IRQn);
        mb_stop(fault?"RX_ERROR":"ESTOP",fault);
        return;
    }
    if(mb_running) {
        uint32_t elapsed=now-mb_start;
        if(!mb_samples_ok(now)) mb_stop("ENC_LOST",1u);
        else if(elapsed>=MB_DURATION_MS) mb_stop("TIMEOUT",0u);
        else if(elapsed>=300u && enc_state[mb_wheel].latest==mb_start_raw)
            mb_stop("NO_MOVEMENT",1u);
    }
    if(mb_armed && (uint32_t)(now-mb_arm_ms)>=MB_ARM_MS) {
        mb_armed=0u;
        printf("[MOTOR] ARM EXPIRED\r\n");
    }
}

static void mb_command(uint32_t now)
{
    if(mb_len==4u && mb_cmd[0]=='S' && mb_cmd[1]=='T' && mb_cmd[2]=='O' && mb_cmd[3]=='P') {
        mb_stop("CMD",0u);
        return;
    }
    if(mb_running) {mb_stop("UNEXPECTED_CMD",0u);return;}
    if(mb_fault) {printf("[MOTOR] LOCKED; cut power and reset\r\n");return;}
    if(mb_len==3u && mb_cmd[0]=='A' && mb_cmd[1]=='R' && mb_cmd[2]=='M') {
        mb_armed=0u;
        if((uint32_t)(now-mb_stop_ms)<1000u || !mb_samples_ok(now) || !g_i2c_ok) {
            printf("[MOTOR] ARM DENIED; check I2C and encoders\r\n");
            return;
        }
        if(!mb_write(0x07u,0u,0)) {mb_stop("ARM_I2C",1u);return;}
        mb_arm_ms=HAL_GetTick();mb_armed=1u;
        printf("[MOTOR] ARMED 10s; send M1+#..M4-# one shot\r\n");
        return;
    }
    if(mb_len==3u && mb_cmd[0]=='M' && mb_cmd[1]>='1' && mb_cmd[1]<='4' &&
       (mb_cmd[2]=='+' || mb_cmd[2]=='-')) {
        uint32_t age=now-mb_arm_ms;
        if(!mb_armed || age<100u || age>=MB_ARM_MS || !mb_samples_ok(now) || !g_i2c_ok) {
            mb_armed=0u;printf("[MOTOR] RUN DENIED; re-arm\r\n");return;
        }
        mb_armed=0u;mb_wheel=(uint8_t)(mb_cmd[1]-'1');
        mb_target=(mb_cmd[2]=='+')?MB_SETPOINT:-MB_SETPOINT;
        mb_start_raw=enc_state[mb_wheel].latest;
        mb_start=HAL_GetTick();mb_running=1u;
        if(!mb_write(0x06u,mb_wheel,mb_target)) {mb_stop("SPEED_I2C",1u);return;}
        printf("[MOTOR] START M%u target=%d ms=%u\r\n",
              (unsigned)mb_wheel+1u,(int)mb_target,(unsigned)MB_DURATION_MS);
        return;
    }
    mb_armed=0u;
    printf("[MOTOR] BAD CMD; use ARM# then M1+# etc; STOP# or !\r\n");
}

static void mb_poll(void)
{
    mb_guard(HAL_GetTick());
    for(unsigned n=0;n<32u && mb_tail!=mb_head;n++) {
        if(mb_rx_error || mb_kill) {mb_guard(HAL_GetTick());break;}
        uint8_t c=mb_rx[mb_tail];
        mb_tail=(uint16_t)((mb_tail+1u)&(MB_RX_CAP-1u));
        if(c=='#') {
            if(!mb_discard && mb_len) mb_command(HAL_GetTick());
            else if(mb_discard) {mb_armed=0u;if(mb_running)mb_stop("LONG_CMD",0u);}
            mb_len=0u;mb_discard=0u;
        } else if(c=='\r'||c=='\n') {
            if(mb_len) {mb_armed=0u;mb_len=0u;mb_discard=0u;if(mb_running)mb_stop("PARTIAL_CMD",0u);}
        } else if(mb_len<sizeof(mb_cmd)) mb_cmd[mb_len++]=(char)c;
        else {mb_discard=1u;mb_armed=0u;if(mb_running)mb_stop("LONG_CMD",0u);}
        mb_guard(HAL_GetTick());
    }
}

/* Existing 20-ms control slot; never reissue a nonzero target. */
static void mb_idle_zero(void)
{
    if(!mb_running && !mb_write(0x07u,0u,0)) {
        if(!mb_fault) printf("[MOTOR] STOP I2C FAILED; CUT POWER\r\n");
        mb_fault=1u;mb_armed=0u;
    }
}
#endif
