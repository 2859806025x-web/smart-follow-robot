#ifndef __BSP_PDOA_H
#define __BSP_PDOA_H

#include <stdint.h>
#include "main.h"

typedef struct {
    uint16_t tag_id;
    float    dist_cm;
    float    pdoa_deg;
    float    x_cm;
    float    y_cm;
    uint32_t seq;
} pdoa_report_t;

extern pdoa_report_t g_pdoa;

void PDOA_Error(uint32_t code);
void PDOA_Report(void);
uint32_t PDOA_Bytes(void);
uint32_t PDOA_Errors(void);
void PDOA_Init(void);
void PDOA_SendString(const char *s);
void PDOA_Poll(void);
void PDOA_RxCpltCallback(UART_HandleTypeDef *huart);

#endif
