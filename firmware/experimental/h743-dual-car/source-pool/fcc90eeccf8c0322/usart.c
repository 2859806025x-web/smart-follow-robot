#include "usart.h"

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart7;

#define UART7_RX_RING_SIZE 1024U
static uint8_t uart7_rx_byte;
static volatile uint8_t uart7_rx_ring[UART7_RX_RING_SIZE];
/* Timestamp each byte before publishing its ring index. */
static volatile uint32_t uart7_rx_tick[UART7_RX_RING_SIZE];
volatile uint32_t link_overflow, link_errors;
static volatile uint16_t uart7_rx_head;
static volatile uint16_t uart7_rx_tail;
static volatile uint32_t uart7_rx_total;

#include <stdio.h>
static volatile uint32_t last_byte, pending, armfail, ore, fe, ne, pe;
static volatile uint32_t rx_err_latched, rto, unknown;
static uint32_t attempts, silent, last_try, abortfail, resumed, waiting;
static void arm_rx(void)
{
  if (HAL_UART_Receive_IT(&huart7, &uart7_rx_byte, 1U) != HAL_OK) {
    armfail++;
    pending = 1;
  }
}

void UART7_RxStart(void)
{
  uart7_rx_head = 0U;
  uart7_rx_tail = 0U;
  uart7_rx_total = 0U;
  last_byte = HAL_GetTick();
  arm_rx();
}

void UART7_RxCpltHandler(void)
{
  uint32_t stamp = HAL_GetTick();
  rx_err_latched |= huart7.ErrorCode;
  uint16_t next = (uint16_t)((uart7_rx_head + 1U) % UART7_RX_RING_SIZE);
  if (next != uart7_rx_tail)
  {
    uart7_rx_ring[uart7_rx_head] = uart7_rx_byte;
    uart7_rx_tick[uart7_rx_head] = stamp;
    uart7_rx_head = next;
  }
  else { link_overflow++; }
  uart7_rx_total++;
  last_byte = stamp;
  arm_rx();
}

void UART7_ErrorHandler(void)
{
  uint32_t e = huart7.ErrorCode | rx_err_latched;
  rx_err_latched = 0;
  link_errors++;
  if (e & HAL_UART_ERROR_ORE) ore++;
  if (e & HAL_UART_ERROR_FE) fe++;
  if (e & HAL_UART_ERROR_NE) ne++;
  if (e & HAL_UART_ERROR_PE) pe++;
  if (e & HAL_UART_ERROR_RTO) rto++;
  if (!e || (e & ~(HAL_UART_ERROR_ORE|HAL_UART_ERROR_FE|HAL_UART_ERROR_NE|HAL_UART_ERROR_PE|HAL_UART_ERROR_RTO))) unknown++;
  pending = 1;
}

static int inactive(void)
{
  return pending || huart7.RxState != HAL_UART_STATE_BUSY_RX ||
         !huart7.RxISR || !(UART7->CR1 & USART_CR1_RXNEIE_RXFNEIE);
}

void UART7_Service(void)
{
  static uint32_t before;
  if (waiting && uart7_rx_total != before) { resumed++; waiting = 0; }
  uint32_t now = HAL_GetTick();
  if (now - last_try < 20U) return;
  if (!inactive() && (now - last_byte < 500U || now - last_try < 500U)) return;
  HAL_NVIC_DisableIRQ(UART7_IRQn);
  now = HAL_GetTick();
  int down = inactive();
  if (down || (now - last_byte >= 500U && now - last_try >= 500U)) {
    if (!down) silent++;
    attempts++;
    last_try = now;
    before = uart7_rx_total;
    waiting = 1;
    pending = 0;
    if (HAL_UART_AbortReceive(&huart7) != HAL_OK) {
      abortfail++;
      pending = 1;
    } else {
      UART7->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
      UART7->RQR = USART_RQR_RXFRQ;
      arm_rx();
    }
  }
  HAL_NVIC_EnableIRQ(UART7_IRQn);
}

void UART7_Report(void)
{
  uint32_t t = last_byte;
  printf("[V2] age=%lu try=%lu idle=%lu resumed=%lu armfail=%lu abortfail=%lu ore=%lu fe=%lu ne=%lu pe=%lu rto=%lu unknown=%lu\r\n",
    (unsigned long)(HAL_GetTick()-t), (unsigned long)attempts, (unsigned long)silent,
    (unsigned long)resumed, (unsigned long)armfail, (unsigned long)abortfail,
    (unsigned long)ore, (unsigned long)fe, (unsigned long)ne, (unsigned long)pe, (unsigned long)rto, (unsigned long)unknown);
}

uint32_t UART7_GetRxCount(void)
{
  return uart7_rx_total;
}

int UART7_PopTimed(uint32_t *received_ms)
{
  uint16_t tail = uart7_rx_tail;
  if (tail == uart7_rx_head) return -1;
  int c = uart7_rx_ring[tail];
  if (received_ms) *received_ms = uart7_rx_tick[tail];
  uart7_rx_tail = (tail + 1U) % UART7_RX_RING_SIZE;
  return c;
}

int UART7_Pop(void)
{
  return UART7_PopTimed((uint32_t*)0);
}

void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  (void)HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8);
  (void)HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8);
  (void)HAL_UARTEx_DisableFifoMode(&huart1);
}

void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_UART7_UART_Init(void)
{
  huart7.Instance = UART7;
  huart7.Init.BaudRate = 115200;
  huart7.Init.WordLength = UART_WORDLENGTH_8B;
  huart7.Init.StopBits = UART_STOPBITS_1;
  huart7.Init.Parity = UART_PARITY_NONE;
  huart7.Init.Mode = UART_MODE_TX_RX;
  huart7.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart7.Init.OverSampling = UART_OVERSAMPLING_16;
  huart7.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart7.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart7.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart7) != HAL_OK)
  {
    Error_Handler();
  }
}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  if (uartHandle->Instance == USART1)
  {
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_D2PCLK2;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  }
  else if (uartHandle->Instance == USART2)
  {
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART2;
    PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP; /* keep RX idle while a powered anchor is held in reset */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
  }
  else if (uartHandle->Instance == UART7)
  {
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_UART7;
    PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_RCC_UART7_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* ESP32-S3 link: PE7 = UART7_RX, PE8 = UART7_TX, AF7, 115200 8N1. */
    GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_UART7;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(UART7_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(UART7_IRQn);
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{
  if (uartHandle->Instance == USART1)
  {
    __HAL_RCC_USART1_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);
    HAL_NVIC_DisableIRQ(USART1_IRQn);
  }
  else if (uartHandle->Instance == USART2)
  {
    __HAL_RCC_USART2_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2|GPIO_PIN_3);
    HAL_NVIC_DisableIRQ(USART2_IRQn);
  }
}
