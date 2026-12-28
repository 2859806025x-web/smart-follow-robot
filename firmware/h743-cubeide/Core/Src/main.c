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
#define ESP_LINK_TEST     1      /* 1: UART7 1s ping + echo test with ESP32-S3 */

void SystemClock_Config(void);

static void motor_cfg(void)
{
#if MOTOR_TYPE == 2
    send_motor_type(MOTOR_310);
    HAL_Delay(100);
    send_pulse_phase(20);
    HAL_Delay(100);
    send_pulse_line(13);
    HAL_Delay(100);
    send_wheel_diameter(48.00f);
    HAL_Delay(100);
    send_motor_deadzone(1600);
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
    uint8_t esp_rx;
    uint32_t esp_rx_count = 0;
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

    last_ctrl = HAL_GetTick();
#if ESP_LINK_TEST
    last_esp_ping = last_ctrl;
#endif

    while (1)
    {
        PDOA_Poll();

#if ESP_LINK_TEST
        /* Drain every received byte before doing any blocking TX/printf.
           Do not echo here: the previous echo + blocking printf caused UART7
           RX overrun and garbled partial frames. */
        while (HAL_UART_Receive(&huart7, &esp_rx, 1, 0) == HAL_OK)
        {
            esp_rx_count++;
        }
        now = HAL_GetTick();
        if ((uint32_t)(now - last_esp_ping) >= 1000U)
        {
            last_esp_ping = now;
            HAL_UART_Transmit(&huart7, (uint8_t *)"H743_PING\r\n",
                              (uint16_t)(sizeof("H743_PING\r\n") - 1U), 20);
            printf("ESP_TX PING rx=%lu\r\n", (unsigned long)esp_rx_count);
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
            Contrl_Pwm(0, 0, 0, 0);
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
