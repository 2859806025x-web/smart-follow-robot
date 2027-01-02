/**
  ******************************************************************************
  * @file    BSP_USART.c
  * @brief   USART1 board support: printf retarget + 1-byte echo reception.
  ******************************************************************************
  * USART1: PA9 AI7? (AF7 TX), PA10 (AF7 RX), 115200 8N1.
  * printf retarget:
  *   - ARMCC (Keil): fputc() hook (MicroLIB or standard library)
  *   - GCC (STM32CubeIDE): newlib _write() hook
  */

#include "BSP_USART.h"
#include "bsp_pdoa.h"
#include "usart.h"

/* Echo timeout: long enough for the slowest configured baud rate */
#define BSP_USART_TX_TIMEOUT_MS   1000U

#if 0 /* newlib requires _write */
/* Standard C library needs a FILE object for the stdout stream */
struct __FILE
{
  int handle;
};
FILE __stdout;

int fputc(int ch, FILE *f)
{
  (void)f;

  while ((USART1->ISR & USART_ISR_TXE_TXFNF) == 0U)
  {
    /* wait until the transmit register is empty */
  }
  USART1->TDR = (uint32_t)((uint8_t)ch);

  return ch;
}
#elif defined(__GNUC__)
/* Newlib retarget for printf() to USART1 */
int _write(int file, char *ptr, int len)
{
  int i;
  (void)file;

  for (i = 0; i < len; i++)
  {
    while ((USART1->ISR & USART_ISR_TXE_TXFNF) == 0U)
    {
      /* wait until the transmit register is empty */
    }
    USART1->TDR = (uint32_t)((uint8_t)ptr[i]);
  }
  return len;
}
#endif

/* Last byte received through the interrupt driven reception */
uint8_t rx1_buf;

/**
  * @brief  Reception complete callback: echo the byte and re-arm the IT.
  * @param  huart UART handle that raised the interrupt
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    (void)HAL_UART_Transmit(&huart1, &rx1_buf, 1U, BSP_USART_TX_TIMEOUT_MS);
    (void)HAL_UART_Receive_IT(&huart1, &rx1_buf, 1U);
  }
  else if (huart->Instance == USART2)
  {
    PDOA_RxCpltCallback(huart);
  }
  else if (huart->Instance == UART7)
  {
    UART7_RxCpltHandler();
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == UART7)
  {
    UART7_ErrorHandler();
  }
  else if (huart->Instance == USART2) {
    PDOA_Error(huart->ErrorCode);
  }
}
