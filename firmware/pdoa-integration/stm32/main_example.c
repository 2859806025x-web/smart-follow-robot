/* main_example.c — 在 F103 教学平台上的最小可用集成示例（HAL 库）
 *
 * 接线（按你买的套件说明书核对，下面是常见接法）：
 *   套件 TX  -> PA3  (USART2_RX)
 *   套件 RX  -> PA2  (USART2_TX，只需发配置时才接)
 *   GND      -> GND（必须共地）
 *   套件 VCC  -> 5V（多数模块 5V 供电，3.3V 逻辑）
 *
 * 电机驱动板：沿用教学平台现成的 PWM/DIR 接口，这里只给左右轮目标速度。
 * 控制环：TIM3 50 Hz（20 ms），H743 阶段可提到 200–1000 Hz。
 */
#include "stm32f1xx_hal.h"
#include "pdoa.h"
#include "follow.h"
#include <math.h>

extern UART_HandleTypeDef huart2;
extern TIM_HandleTypeDef htim3;

static pdoa_t      g_pdoa;
static follow_cfg_t g_cfg;
static follow_out_t g_out;
static uint8_t      g_rx;

/* 车体参数（教学平台） */
#define WHEEL_BASE_M   0.44f    /* 左右轮中心距，按实测改 */
#define WHEEL_DIA_M    0.125f   /* 轮径 φ125 */

static volatile float g_vL_cmd, g_vR_cmd;   /* m/s，供 PWM 输出使用 */

void app_pdoa_init(void)
{
    pdoa_init(&g_pdoa);
    follow_default(&g_cfg);
    follow_reset(&g_out);
    /* 台架阶段先限速 */
    g_cfg.v_max = 0.25f;
    g_cfg.w_max = 0.9f;

    HAL_UART_Receive_IT(&huart2, &g_rx, 1);
    HAL_TIM_Base_Start_IT(&htim3);
}

/* 每收到 1 字节进一次中断 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        pdoa_feed_byte(&g_pdoa, g_rx, HAL_GetTick());   /* 二进制协议 */
        /* 若是 ASCII 协议，改用一个行缓冲，收满 '\n' 后：
           pdoa_feed_line(&g_pdoa, line, HAL_GetTick()); */
        HAL_UART_Receive_IT(&huart2, &g_rx, 1);
    }
}

/* 50 Hz 控制环 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM3) return;

    static uint32_t last = 0;
    uint32_t now = HAL_GetTick();
    float dt = (now - last) / 1000.0f;
    if (last == 0) dt = 0.02f;
    last = now;

    int valid = pdoa_valid(&g_pdoa, now, 200);   /* 200 ms 没帧 = 跟丢 */
    float d = 0.0f, a = 0.0f;
    pdoa_read(&g_pdoa, &d, &a);

    follow_step(&g_cfg, valid, d, a, dt, &g_out);

    /* 差速运动学：v,ω -> 左右轮线速度 */
    float vL = g_out.v - g_out.w * WHEEL_BASE_M * 0.5f;
    float vR = g_out.v + g_out.w * WHEEL_BASE_M * 0.5f;
    g_vL_cmd = vL;
    g_vR_cmd = vR;

    /* 转成轮速 rpm 后写 PWM（教学平台的驱动板接口） */
    float rpmL = vL / (3.14159265f * WHEEL_DIA_M) * 60.0f;
    float rpmR = vR / (3.14159265f * WHEEL_DIA_M) * 60.0f;
    motor_set_rpm(rpmL, rpmR);   /* 平台已有函数，直接替换 */
}

/* 安全：跟丢、过近、急停 三件事必须各自独立成立 */
void app_safety_check(void)
{
    if (g_out.lost)            motor_stop_ramp();      /* 平滑停车 */
    if (g_pdoa.dist_m < 0.8f)  motor_stop_ramp();      /* 安全距离 */
    if (estop_pressed())       motor_cut_power();      /* 硬件断电 */
}