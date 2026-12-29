#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart7;

void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_UART7_UART_Init(void);

void UART7_RxStart(void);
void UART7_RxCpltHandler(void);
void UART7_ErrorHandler(void);
uint32_t UART7_GetRxCount(void);

#ifdef __cplusplus
}
#endif

#endif
