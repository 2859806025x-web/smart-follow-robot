#include "AllHeader.h"
#include "bsp_pdoa.h"
#include "follow.h"

#define UPLOAD_DATA 0  /* 0:不接受数据 1:总编码器 2:10ms编码器 3:速度mm/s */
#define MOTOR_TYPE  2  /* 1:520  2:310  3:TT编码器  4:TT 5:L型520 */

#define CONTROL_PERIOD_MS 20

/* 0: 被动监听；1: 启动时发 AT 初始化（一般保持 0） */
#define PDOA_AT_INIT 0

/* 1: 台架验证，只解析 JSON 并打印，不下发速度；0: 正常 */
#define FOLLOW_DRY_RUN 0
#define MOTOR_TEST 0
#define MOTOR_PWM_TEST 0

/* 0: 上电进入待机（推荐，发 F 才开始跟随）；1: 上电自动跟随 */
#define AUTO_FOLLOW_ON_BOOT 0

/* 串口遥控参数：每次按键后 500ms 内没有新按键就停车 */
#define MANUAL_SPEED_MM_S 100
#define MANUAL_TURN_MM_S   70
#define MANUAL_TIMEOUT_MS 500

typedef enum {
    MODE_IDLE = 0,     /* 待机：车轮停止，只解析 PDoA */
    MODE_FOLLOW = 1,   /* PDoA 自动跟随 */
    MODE_MANUAL = 2,   /* 串口遥控（W/X/A/D，松键超时停车） */
    MODE_ESTOP = 3     /* 软急停：停止并锁定，发送 C 解除 */
} drive_mode_t;

static drive_mode_t s_mode = MODE_IDLE;
static uint32_t s_ms = 0;
static uint32_t s_manual_at = 0;
static int16_t s_manual_l = 0;
static int16_t s_manual_r = 0;

volatile uint8_t times = 0;

/* USART1（PA9/PA10）调试串口：读一个字节，没有数据返回 -1 */
static int uart1_getc(void)
{
    if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET) {
        return (int)(USART_ReceiveData(USART1) & 0xFF);
    }
    return -1;
}

static void stop_now(void)
{
    Contrl_Pwm(0, 0, 0, 0);
}

/* 把 mm/s 命令转成驱动板 PWM（当前标定：*5，且实测取反） */
static void apply_pwm(follow_cmd_t cmd)
{
    int16_t pwm_l = (int16_t)(-cmd.left * 5);
    int16_t pwm_r = (int16_t)(-cmd.right * 5);

    if (pwm_l > 1500) pwm_l = 1500;
    if (pwm_l < -1500) pwm_l = -1500;
    if (pwm_r > 1500) pwm_r = 1500;
    if (pwm_r < -1500) pwm_r = -1500;

    Contrl_Pwm(pwm_l, pwm_l, pwm_r, pwm_r);
}

/* 串口单字符命令：
 * F=跟随  S=待机  E=软急停  C=解除急停
 * W=前  X=后  A=左转  D=右转（每 500ms 需重复发一次，防止失控）
 * P=查询状态
 */
static void handle_command(char ch)
{
    switch (ch) {
        case 'F': case 'f':
            if (s_mode != MODE_ESTOP) {
                s_mode = MODE_FOLLOW;
                Follow_Reset();
                printf("cmd F: FOLLOW\r\n");
            }
            break;

        case 'S': case 's':
            s_mode = MODE_IDLE;
            stop_now();
            printf("cmd S: IDLE\r\n");
            break;

        case 'E': case 'e':
            s_mode = MODE_ESTOP;
            stop_now();
            printf("cmd E: ESTOP\r\n");
            break;

        case 'C': case 'c':
            if (s_mode == MODE_ESTOP) {
                s_mode = MODE_IDLE;
                stop_now();
                printf("cmd C: ESTOP cleared\r\n");
            }
            break;

        case 'W': case 'w':
            if (s_mode != MODE_ESTOP) {
                s_manual_l = MANUAL_SPEED_MM_S;
                s_manual_r = MANUAL_SPEED_MM_S;
                s_mode = MODE_MANUAL;
                s_manual_at = s_ms;
                printf("cmd W: FORWARD\r\n");
            }
            break;

        case 'X': case 'x':
            if (s_mode != MODE_ESTOP) {
                s_manual_l = -MANUAL_SPEED_MM_S;
                s_manual_r = -MANUAL_SPEED_MM_S;
                s_mode = MODE_MANUAL;
                s_manual_at = s_ms;
                printf("cmd X: BACK\r\n");
            }
            break;

        case 'A': case 'a':
            if (s_mode != MODE_ESTOP) {
                s_manual_l = -MANUAL_TURN_MM_S;
                s_manual_r = MANUAL_TURN_MM_S;
                s_mode = MODE_MANUAL;
                s_manual_at = s_ms;
                printf("cmd A: LEFT\r\n");
            }
            break;

        case 'D': case 'd':
            if (s_mode != MODE_ESTOP) {
                s_manual_l = MANUAL_TURN_MM_S;
                s_manual_r = -MANUAL_TURN_MM_S;
                s_mode = MODE_MANUAL;
                s_manual_at = s_ms;
                printf("cmd D: RIGHT\r\n");
            }
            break;

        case 'P': case 'p':
            printf("P mode=%u i2c=%u\r\n",
                   (unsigned)s_mode, (unsigned)g_i2c_ok);
            break;

        default:
            break;
    }
}

int main(void)
{
    uint32_t last_seq = 0;
    uint16_t lost_ms = 0;
    uint16_t dbg_ms = 0;
    uint8_t  elapsed;
    uint16_t dt_ms;
    follow_cmd_t cmd;
    int ch;

    cmd.left = 0;
    cmd.right = 0;

    bsp_init();
    TIM3_Init();

    /* 驱动板走软件 I2C：PB10=SCL、PB11=SDA */
    Motor_Usart_init();
    Contrl_Pwm(0, 0, 0, 0);
    delay_ms(100);

    printf("pdoa follow v2 start\r\n");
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

    /* PDoA 基站接 USART2（PA2/PA3），115200 */
    PDOA_Init();
    delay_ms(50);

#if PDOA_AT_INIT
    PDOA_SendString("AT+USER_CMD=0\r\n");
    delay_ms(200);
    PDOA_SendString("AT+DECA$\r\n");
    delay_ms(200);
#endif

    printf("S3 pdoa init ok\r\n");
    Follow_Reset();
    Contrl_Pwm(0, 0, 0, 0);
    s_mode = AUTO_FOLLOW_ON_BOOT ? MODE_FOLLOW : MODE_IDLE;
    printf("S4 loop mode=%u\r\n", (unsigned)s_mode);
    printf("cmd: F=FOLLOW S=IDLE E=ESTOP C=clear W/X/A/D=manual\r\n");

    while (1) {
        PDOA_Poll();
        while ((ch = uart1_getc()) >= 0) {
            handle_command((char)ch);
        }

        /* TIM3 每 10ms 给 times 加 1；累计到 20ms 做一次控制 */
        if (times >= (CONTROL_PERIOD_MS / 10)) {
            elapsed = times;
            times = 0;
            dt_ms = (uint16_t)elapsed * 10u;
            s_ms += dt_ms;

            if (g_pdoa.seq != last_seq) {
                last_seq = g_pdoa.seq;
                lost_ms = 0;
            } else {
                if ((uint32_t)lost_ms + dt_ms > 60000u) lost_ms = 60000u;
                else lost_ms = (uint16_t)(lost_ms + dt_ms);
            }

            if (s_mode == MODE_FOLLOW) {
                cmd = Follow_Update(&g_pdoa, lost_ms, dt_ms);
            } else if (s_mode == MODE_MANUAL) {
                if ((uint32_t)(s_ms - s_manual_at) > MANUAL_TIMEOUT_MS) {
                    s_mode = MODE_IDLE;
                    Follow_Reset();
                    stop_now();
                    cmd.left = 0;
                    cmd.right = 0;
                    printf("manual timeout -> IDLE\r\n");
                } else {
                    cmd.left = s_manual_l;
                    cmd.right = s_manual_r;
                }
            } else {
                cmd.left = 0;
                cmd.right = 0;
            }

            /* 四路驱动板：M1/M2 左，M3/M4 右 */
            #if FOLLOW_DRY_RUN
            Contrl_Pwm(0, 0, 0, 0);
            #else
#if MOTOR_TEST
            cmd.left = 300; cmd.right = 300;
#endif
#if MOTOR_PWM_TEST
            Contrl_Pwm(1200, 1200, 1200, 1200);
#else
            apply_pwm(cmd);
#endif
            #endif

            #if UPLOAD_DATA == 2
            if (g_recv_flag == 1) {
                g_recv_flag = 0;
                Deal_data_real();
            }
            #endif

            /* 每 500ms 打印一次 */
            dbg_ms = (uint16_t)(dbg_ms + dt_ms);
            if (dbg_ms >= 500) {
                dbg_ms = 0;
                printf("D=%d X=%d Y=%d L=%d R=%d lost=%u seq=%lu i2c=%u m=%u\r\n",
                       (int)g_pdoa.dist_cm,
                       (int)g_pdoa.x_cm,
                       (int)g_pdoa.y_cm,
                       (int)cmd.left,
                       (int)cmd.right,
                       (unsigned int)lost_ms,
                       (unsigned long)g_pdoa.seq,
                       (unsigned int)g_i2c_ok,
                       (unsigned)s_mode);
            }
        }
    }
}
