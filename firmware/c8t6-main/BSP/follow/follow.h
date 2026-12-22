#ifndef __FOLLOW_H
#define __FOLLOW_H

#include <stdint.h>
#include "bsp_pdoa.h"

/* ---------------- 可调参数（先小后大，台架确认后再放开） ---------------- */
#define FOLLOW_TARGET_CM        150.0f  /* 期望跟随距离，1.5 m */
#define FOLLOW_DEAD_CM            5.0f  /* 距离死区 ±5 cm */
#define FOLLOW_MIN_DIST_CM       60.0f  /* 小于此距离直接停车 */
#define FOLLOW_KP_DIST            8.0f  /* 距离误差 -> 线速度 mm/s 每 cm */
#define FOLLOW_KP_ANGLE           4.5f  /* 方位角误差 -> 差速 mm/s 每度（提高转向灵敏度） */
#define FOLLOW_MAX_SPEED        165     /* 单轮最大线速度 mm/s（运行速度再加一半） */
#define FOLLOW_MAX_TURN          82     /* 最大差速 mm/s（同步提高） */
#define FOLLOW_ACCEL_MM_S2      150.0f  /* 线速度加速度限幅 mm/s^2 */
#define FOLLOW_ACCEL_TURN_MM_S2 340.0f  /* 差速加速度限幅 mm/s^2（同步提高） */
#define FOLLOW_LOST_MS          500     /* 丢帧超时：超过就停车 */
#define FOLLOW_ANGLE_LIMIT       60.0f  /* PDoA 测角范围 ±60° */
#define FOLLOW_X_SIGN            -1.0f  /* 实测左右转向相反：取反 X 符号 */

typedef struct {
    int16_t left;   /* M1/M2 期望速度 mm/s */
    int16_t right;  /* M3/M4 期望速度 mm/s */
} follow_cmd_t;

void Follow_Reset(void);
follow_cmd_t Follow_Update(const pdoa_report_t *r, uint16_t lost_ms, uint16_t dt_ms);

#endif
