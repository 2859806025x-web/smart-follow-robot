#ifndef __BSP_PDOA_H
#define __BSP_PDOA_H

#include <stdint.h>

/* 一帧有效 TWR 数据（来自 PDOA 基站输出的 JSON） */
typedef struct {
    uint16_t tag_id;   /* "a16" 十六进制标签号 */
    float    dist_cm;  /* "D"   基站到标签距离，cm */
    float    pdoa_deg; /* "P"   原始 PDOA 相位值（度），暂未用于控制 */
    float    x_cm;     /* "Xcm" 横向坐标，cm（负=左，正=右，具体符号以实测为准） */
    float    y_cm;     /* "Ycm" 纵向坐标，cm（正=前） */
    uint32_t seq;      /* 每解析到一帧有效 TWR 递增，用于丢帧检测 */
} pdoa_report_t;

extern pdoa_report_t g_pdoa;

void PDOA_Init(void);
void PDOA_SendString(const char *s);
void PDOA_Poll(void);

#endif
