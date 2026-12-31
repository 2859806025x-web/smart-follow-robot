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

void UART7_Service(void);
void UART7_Report(void);
void UART7_RxStart(void);
void UART7_RxCpltHandler(void);
void UART7_ErrorHandler(void);
uint32_t UART7_GetRxCount(void);
int UART7_Pop(void);
int UART7_PopTimed(uint32_t *received_ms);
extern volatile uint32_t link_overflow, link_errors;

#ifdef __cplusplus
}
#endif

#endif
