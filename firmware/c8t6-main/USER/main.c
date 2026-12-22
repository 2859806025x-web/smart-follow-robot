#include "AllHeader.h"
#include "bsp_pdoa.h"
#include "follow.h"

#define UPLOAD_DATA 0  /* 0:不接受数据 1:总编码器 2:10ms编码器 3:速度mm/s */
#define MOTOR_TYPE  2  /* 1:520  2:310  3:TT编码器  4:TT 5:L型520 */

#define CONTROL_PERIOD_MS 20

/*
 * 0: 被动监听（推荐）—— 基站先用 PC 串口助手配好 PDOA + JSON（AT+USER_CMD=0），并 AT+SAVE；
 *    主控启动时不向基站发任何 AT 指令，避免干扰基站屏幕/状态。
 * 1: 启动时发 AT 初始化（AT+USER_CMD=0 / AT+DECA$）。
 *    注意：0=JSON(上位机)，1=HEX(小车编队)，2=HEX(小车定位)，见 GUI 串口页。
 */
#define PDOA_AT_INIT 0

/*
 * 1: 台架验证——只收 PDoA JSON 并把算出的 L/R 打印到 USART1（PA9/PA10，115200），不下发速度，轮子不动；
 * 0: 正常跟随，下发速度给驱动板。
 */
#define FOLLOW_DRY_RUN 0
#define MOTOR_TEST 0  /* 电机台架测试：固定前进 300 mm/s，先架空轮子 */
#define MOTOR_PWM_TEST 0 /* PWM 台架测试：固定 1200 PWM 四轮前进，绕过速度环 */

volatile uint8_t times = 0;

int main(void)
{
    uint32_t last_seq = 0;
    uint16_t lost_ms = 0;
    uint16_t dbg_ms = 0;
    uint8_t  elapsed;
    uint16_t dt_ms;
    follow_cmd_t cmd;
    int16_t pwm_l, pwm_r;

    bsp_init();
    TIM3_Init();

    /* 驱动板走软件 I2C：PB10=SCL、PB11=SDA；函数名沿用旧接口 */
    Motor_Usart_init();
    Contrl_Pwm(0, 0, 0, 0);
    delay_ms(100);

    printf("pdoa follow start\r\n");
    printf("S1 motor init ok\r\n");
    send_upload_data(false, false, false);
    delay_ms(10);

    #if MOTOR_TYPE == 1
    send_motor_type(1);
    delay_ms(100);
    send_pulse_phase(30);
    delay_ms(100);
    send_pulse_line(11);
    delay_ms(100);
    send_wheel_diameter(67.00f);
    delay_ms(100);
    send_motor_deadzone(1900);
    delay_ms(100);

    #elif MOTOR_TYPE == 2
    send_motor_type(2);
    delay_ms(100);
    send_pulse_phase(20);
    delay_ms(100);
    send_pulse_line(13);
    delay_ms(100);
    send_wheel_diameter(48.00f);
    delay_ms(100);
    send_motor_deadzone(1600);
    delay_ms(100);

    #elif MOTOR_TYPE == 3
    send_motor_type(3);
    delay_ms(100);
    send_pulse_phase(45);
    delay_ms(100);
    send_pulse_line(13);
    delay_ms(100);
    send_wheel_diameter(68.00f);
    delay_ms(100);
    send_motor_deadzone(1250);
    delay_ms(100);

    #elif MOTOR_TYPE == 4
    send_motor_type(4);
    delay_ms(100);
    send_pulse_phase(48);
    delay_ms(100);
    send_motor_deadzone(1000);
    delay_ms(100);

    #elif MOTOR_TYPE == 5
    send_motor_type(1);
    delay_ms(100);
    send_pulse_phase(40);
    delay_ms(100);
    send_pulse_line(11);
    delay_ms(100);
    send_wheel_diameter(67.00f);
    delay_ms(100);
    send_motor_deadzone(1900);
    delay_ms(100);
    #endif

    #if UPLOAD_DATA == 1
    send_upload_data(true, false, false);
    delay_ms(10);
    #elif UPLOAD_DATA == 2
    send_upload_data(false, true, false);
    delay_ms(10);
    #elif UPLOAD_DATA == 3
    send_upload_data(false, false, true);
    delay_ms(10);
    #endif

    printf("S2 motor cfg ok\r\n");

    /* PDoA 基站接 USART2（PA2/PA3），115200；驱动板接 I2C（PB10=SCL/PB11=SDA） */
    PDOA_Init();
    delay_ms(50);

#if PDOA_AT_INIT
    PDOA_SendString("AT+USER_CMD=0\r\n");   /* 切到 JSON 输出（0=JSON，1=HEX 编队） */
    delay_ms(200);
    PDOA_SendString("AT+DECA$\r\n");        /* 查询 PDOA 节点信息 */
    delay_ms(200);
#endif

    printf("S3 pdoa init ok\r\n");
    Follow_Reset();
    Contrl_Pwm(0, 0, 0, 0);
    printf("S4 loop\r\n");

    while (1) {
        PDOA_Poll();

        /* TIM3 每 10ms 给 times 加 1；累计到 20ms 做一次控制 */
        if (times >= (CONTROL_PERIOD_MS / 10)) {
            elapsed = times;
            times = 0;
            dt_ms = (uint16_t)elapsed * 10u;

            if (g_pdoa.seq != last_seq) {
                last_seq = g_pdoa.seq;
                lost_ms = 0;
            } else {
                if ((uint32_t)lost_ms + dt_ms > 60000u) lost_ms = 60000u;
                else lost_ms = (uint16_t)(lost_ms + dt_ms);
            }

            cmd = Follow_Update(&g_pdoa, lost_ms, dt_ms);

            /* 四路驱动板：M1/M2 左，M3/M4 右 */
            #if FOLLOW_DRY_RUN
            Contrl_Speed(0, 0, 0, 0);
            #else
#if MOTOR_TEST
            cmd.left = 300; cmd.right = 300;
#endif
#if MOTOR_PWM_TEST
            Contrl_Pwm(1200, 1200, 1200, 1200);
#else
            /* 驱动板参考程序用 PWM 控制；把 mm/s 线性映射到 PWM：300 mm/s → 1500 */
            /* 用户实测轮子方向与跟随输出相反，取反后再下发 */
            pwm_l = (int16_t)(-cmd.left * 5);
            pwm_r = (int16_t)(-cmd.right * 5);
            if (pwm_l > 1500) pwm_l = 1500;
            if (pwm_l < -1500) pwm_l = -1500;
            if (pwm_r > 1500) pwm_r = 1500;
            if (pwm_r < -1500) pwm_r = -1500;
            Contrl_Pwm(pwm_l, pwm_l, pwm_r, pwm_r);
#endif
            #endif

            #if UPLOAD_DATA == 2
            if (g_recv_flag == 1) {
                g_recv_flag = 0;
                Deal_data_real();
            }
            #endif

            /* 每 500ms 打印一次，调试串口 USART1（PA9/PA10）115200 */
            dbg_ms = (uint16_t)(dbg_ms + dt_ms);
            if (dbg_ms >= 500) {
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
            }
        }
    }
}
