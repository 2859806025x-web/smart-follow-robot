#include <stdio.h>
#include "main.h"
#include "usart.h"
#include "gpio.h"

#include "BSP_USART.h"
#include "bsp_pdoa.h"
#include "follow.h"
#include "bsp_motor_usart.h"
#include "app_motor_usart.h"

#define MOTOR_TYPE        2      /* 310 motor, same as the working C8T6 firmware */
#define CONTROL_PERIOD_MS 20
#define PDOA_AT_INIT      0      /* 0: passive JSON listener; 1: send AT+USER_CMD=0 / AT+DECA$ */
#define FOLLOW_DRY_RUN    1      /* 1: compute and print only; do not drive motors (UART test) */
#define ESP_LINK_TEST     1
#if !FOLLOW_DRY_RUN
#error Protocol test requires dry run
#endif
/* Bench-only role-specific FORM/STATUS test. Keep both motor outputs zero. */
#include "formation_wire.h"
#include "encoder_probe.h"
#include "motor_speed_bench.h"
#ifndef FORM_ROLE
#define FORM_ROLE 0
#endif
#if FORM_ROLE != 0 && FORM_ROLE != 1
#error FORM_ROLE must be 0 (leader) or 1 (follower)
#endif
#if FORM_ROLE == 0
#define LINK_MS 50U
#define RX_TYPE FW_STATUS
#define RX_LIMIT FW_STATUS_TIMEOUT
#define ROLE_NAME "A-LEADER"
#define RX_NAME "STATUS"
#define TX_NAME "FORM"
#else
#define LINK_MS 100U
#define RX_TYPE FW_FORM
#define RX_LIMIT FW_FORM_TIMEOUT
#define ROLE_NAME "B-FOLLOWER"
#define RX_NAME "FORM"
#define TX_NAME "STATUS"
#endif
static fw_parser_t parser;
static uint32_t good,gap,back,wrong,rebase,last_valid,max_interval;
static uint32_t parse_lag_max,wire_idle_cut;
static uint16_t previous,remote_ack;
static uint8_t have,remote_mode,remote_flags,remote_ack_valid;
static uint32_t remote_tick;
static int32_t remote_x,remote_y;
static int16_t remote_yaw;
static uint32_t remote_slot,remote_fault;
static uint8_t link_live(uint32_t now) {
    return have && (uint32_t)(now-last_valid)<RX_LIMIT;
}
static void link_poll(void) {
    int c;
    uint32_t now;
    while ((c=UART7_PopTimed(&now))>=0) {
        uint32_t lag=HAL_GetTick()-now;
        if(lag>parse_lag_max) parse_lag_max=lag;
        if(parser.used && (uint32_t)(now-parser.last_ms)>30u) ++wire_idle_cut;
        size_t n=fw_feed(&parser,(uint8_t)c,now);
        if(!n) continue;
        const uint8_t *p=parser.data;
        if(p[3]!=RX_TYPE) {++wrong;continue;}
        uint16_t seq=fw_get16(p+5);
        if(have) {
            uint32_t elapsed=now-last_valid;
            if(elapsed>=RX_LIMIT) ++rebase;
            else {
                uint16_t d=(uint16_t)(seq-previous);
                if(!d || d>=0x8000u) {++back;continue;}
                gap+=(uint32_t)(d-1u);
            }
            if(elapsed>max_interval) max_interval=elapsed;
        }
        have=1;previous=seq;last_valid=now;++good;
        const uint8_t *q=p+7;
        remote_mode=q[1];remote_flags=q[2];remote_tick=fw_get32(q+3);
        remote_x=(int32_t)fw_get32(q+7);remote_y=(int32_t)fw_get32(q+11);
        remote_yaw=(int16_t)fw_get16(q+15);
#if FORM_ROLE == 0
        remote_fault=fw_get16(q+23);remote_ack=fw_get16(q+25);
        remote_ack_valid=(q[2]&FW_ACK_VALID)!=0;
#else
        remote_slot=fw_get16(q+25);
#endif
    }
}
static size_t link_make(uint8_t *packet,uint16_t seq,uint32_t now) {
    uint8_t p[FW_FORM_PAYLOAD]={0};
    uint8_t live=link_live(now);
    p[0]=FORM_ROLE;p[1]=live?0u:3u;p[2]=FW_SIM;
    fw_put32(p+3,now);
#if FORM_ROLE == 0
    if(!live) p[2]|=FW_WAIT;
    fw_put32(p+7,1000u+(uint32_t)(seq%1000u));
    fw_put32(p+11,200u);
    fw_put16(p+15,900u);
    fw_put16(p+17,0u);fw_put16(p+19,0u);
    fw_put16(p+21,1u);fw_put16(p+23,seq);
    fw_put16(p+25,1500u);fw_put16(p+27,3000u);
    return fw_encode(packet,FW_FORM,seq,p,FW_FORM_PAYLOAD);
#else
    if(live) p[2]|=FW_ACK_VALID;
    fw_put32(p+7,(uint32_t)(-500+(int32_t)(seq%1000u)));
    fw_put32(p+11,200u);fw_put16(p+15,900u);
    fw_put16(p+17,0xffffu);fw_put16(p+19,0xffffu);
    fw_put16(p+21,0xffffu);fw_put16(p+23,live?0u:1u);
    fw_put16(p+25,live?previous:0u);
    return fw_encode(packet,FW_STATUS,seq,p,FW_STATUS_PAYLOAD);
#endif
}
static void link_report(uint32_t now,uint32_t received,uint32_t tx,uint32_t fail,uint32_t skip) {
    uint32_t age=have?now-last_valid:0xffffffffu;
    printf("[LINK] %s rx=%s tx=%lu ok=%lu fps=%lu gap=%lu bad=%lu noise=%lu back=%lu wrong=%lu rebase=%lu age=%lu maxdt=%lu state=%s err=%lu ovf=%lu fail=%lu skip=%lu lagMax=%lu idleCut=%lu\r\n",
        ROLE_NAME,RX_NAME,(unsigned long)tx,(unsigned long)good,(unsigned long)received,
        (unsigned long)gap,(unsigned long)parser.bad,(unsigned long)parser.noise,
        (unsigned long)back,(unsigned long)wrong,(unsigned long)rebase,
        (unsigned long)age,(unsigned long)max_interval,link_live(now)?"OK":"WAIT",
        (unsigned long)link_errors,(unsigned long)link_overflow,(unsigned long)fail,(unsigned long)skip,
        (unsigned long)parse_lag_max,(unsigned long)wire_idle_cut);
#if FORM_ROLE == 0
    printf("[STATUS] sim=%u seq=%u x=%ld y=%ld yaw=%d mode=%u fault=%lu ack=%u ackValid=%u tick=%lu\r\n",
        !!(remote_flags&FW_SIM),(unsigned)previous,(long)remote_x,(long)remote_y,(int)remote_yaw,
        (unsigned)remote_mode,(unsigned long)remote_fault,(unsigned)remote_ack,(unsigned)remote_ack_valid,
        (unsigned long)remote_tick);
#else
    printf("[FORM] sim=%u seq=%u x=%ld y=%ld yaw=%d mode=%u flags=%u slot=%lu tick=%lu\r\n",
        !!(remote_flags&FW_SIM),(unsigned)previous,(long)remote_x,(long)remote_y,(int)remote_yaw,
        (unsigned)remote_mode,(unsigned)remote_flags,(unsigned long)remote_slot,(unsigned long)remote_tick);
#endif
}

void SystemClock_Config(void);

static void motor_cfg(void)
{
#if MOTOR_TYPE == 2
    send_motor_type(MOTOR_310);
    if(!g_i2c_ok) mb_fault=1u;
    HAL_Delay(100);
    send_pulse_phase(20);
    if(!g_i2c_ok) mb_fault=1u;
    HAL_Delay(100);
    send_pulse_line(13);
    if(!g_i2c_ok) mb_fault=1u;
    HAL_Delay(100);
    send_wheel_diameter(48.00f);
    if(!g_i2c_ok) mb_fault=1u;
    HAL_Delay(100);
    send_motor_deadzone(1600);
    if(!g_i2c_ok) mb_fault=1u;
    HAL_Delay(100);
#endif
}

int main(void)
{
    uint32_t last_seq = 0;
    uint16_t lost_ms = 0;
    uint16_t dbg_ms = 0;
    uint32_t last_ctrl;
    uint32_t now;
    uint32_t elapsed;
    uint16_t dt_ms;
    follow_cmd_t cmd;
#if ESP_LINK_TEST
    uint32_t last_esp_ping = 0;
    uint32_t report, tx = 0, failures = 0, skipped = 0, baseline = 0;
#endif
#if !FOLLOW_DRY_RUN
    int16_t pwm_l, pwm_r;
#endif

    SCB_EnableICache();
    SCB_EnableDCache();

    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART1_UART_Init();
    MX_USART2_UART_Init();
    MX_UART7_UART_Init();
#if ESP_LINK_TEST
    UART7_RxStart();
#endif

    printf("\r\nBORING H743VIT6 follow port\r\n");
    printf("USART1 PA9/PA10 debug 115200\r\n");
    printf("USART2 PA2/PA3 PDOA 115200\r\n");
    printf("UART7 PE7/PE8 ESP32 link 115200\r\n");
    printf("Motor I2C PA0=SCL PA1=SDA addr=0x26\r\n");

    /* Motor driver board on software I2C: PA0=SCL, PA1=SDA. */
    Motor_Usart_init();
    Contrl_Pwm(0, 0, 0, 0);
    HAL_Delay(100);
    send_upload_data(false, false, false);
    HAL_Delay(10);
    motor_cfg();
    if(!g_i2c_ok) mb_fault=1u;
    printf("S2 motor cfg ok i2c=%u\r\n", (unsigned int)g_i2c_ok);

    /* PDOA base station on USART2 (PA2/PA3), 115200 8N1. */
    PDOA_Init();
    HAL_Delay(50);
#if PDOA_AT_INIT
    PDOA_SendString("AT+USER_CMD=0\r\n");
    HAL_Delay(200);
    PDOA_SendString("AT+DECA$\r\n");
    HAL_Delay(200);
#endif
    printf("S3 pdoa init ok\r\n");
    Follow_Reset();
    Contrl_Pwm(0, 0, 0, 0);
    printf("S4 loop\r\n");
    printf("[BOOT] FORM/STATUS V1 BENCH TIMED V2 MOTOR SPEED BENCH role=%s tx=%s motor=ZERO_AT_BOOT\r\n",ROLE_NAME,TX_NAME);

    mb_stop("BOOT",mb_fault);
    mb_rx_init();
    printf("[MOTOR] IDLE; ARM# then M1+#..M4-#; ! stops; FOLLOW_DRY_RUN=1\r\n");
    last_ctrl = HAL_GetTick();
#if ESP_LINK_TEST

    last_esp_ping = last_ctrl;
    report = last_ctrl;
#endif

    while (1)
    {
        mb_poll();
        PDOA_Poll();

#if ESP_LINK_TEST
        UART7_Service();
        link_poll();
        enc_poll(HAL_GetTick());
        mb_poll();
        now = HAL_GetTick();
        uint32_t slots = (now - last_esp_ping) / LINK_MS;
        if (slots)
        {
            uint8_t packet[FW_MAX_FRAME];
            last_esp_ping += slots * LINK_MS;
            skipped += slots - 1U;
            size_t packet_len=link_make(packet,(uint16_t)tx,now);
            if (packet_len && HAL_UART_Transmit(&huart7,packet,(uint16_t)packet_len,20U)==HAL_OK) tx++;
            else failures++;
        }
        if (now - report >= 1000U) {
            report += ((now-report)/1000U)*1000U;
            link_report(now,good-baseline,tx,failures,skipped);
            baseline = good;
            UART7_Report();
        }
#endif

        now = HAL_GetTick();
        if ((uint32_t)(now - last_ctrl) >= (uint32_t)CONTROL_PERIOD_MS)
        {
            elapsed = (uint32_t)(now - last_ctrl);
            if (elapsed > 100U) elapsed = 100U;
            last_ctrl = now;
            dt_ms = (uint16_t)elapsed;

            if (g_pdoa.seq != last_seq) {
                last_seq = g_pdoa.seq;
                lost_ms = 0;
            } else {
                if ((uint32_t)lost_ms + dt_ms > 60000u) lost_ms = 60000u;
                else lost_ms = (uint16_t)(lost_ms + dt_ms);
            }

            cmd = Follow_Update(&g_pdoa, lost_ms, dt_ms);

#if FOLLOW_DRY_RUN
            mb_idle_zero();
#else
            pwm_l = (int16_t)(-cmd.left * 5);
            pwm_r = (int16_t)(-cmd.right * 5);
            if (pwm_l > 1500) pwm_l = 1500;
            if (pwm_l < -1500) pwm_l = -1500;
            if (pwm_r > 1500) pwm_r = 1500;
            if (pwm_r < -1500) pwm_r = -1500;
            Contrl_Pwm(pwm_l, pwm_l, pwm_r, pwm_r);
#endif

            dbg_ms = (uint16_t)(dbg_ms + dt_ms);
            if (dbg_ms >= 500U)
            {
                dbg_ms = 0;
                printf("D=%d X=%d Y=%d L=%d R=%d lost=%u seq=%lu i2c=%u\r\n",
                       (int)g_pdoa.dist_cm,
                       (int)g_pdoa.x_cm,
                       (int)g_pdoa.y_cm,
                       (int)cmd.left,
                       (int)cmd.right,
                       (unsigned int)lost_ms,
                       (unsigned long)g_pdoa.seq,
                       (unsigned int)g_i2c_ok);
                HAL_GPIO_TogglePin(RED_GPIO_Port, RED_Pin);
            }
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
    __disable_irq();
    while (1)
    {
    }
}
