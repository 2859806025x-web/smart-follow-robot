#ifndef __FOLLOW_H
#define __FOLLOW_H

#include <stdint.h>
#include "bsp_pdoa.h"

/* Tunable parameters (same as the working C8T6 firmware). */
#define FOLLOW_TARGET_CM        150.0f
#define FOLLOW_DEAD_CM            5.0f
#define FOLLOW_MIN_DIST_CM       60.0f
#define FOLLOW_KP_DIST            8.0f
#define FOLLOW_KP_ANGLE           4.5f
#define FOLLOW_MAX_SPEED        165
#define FOLLOW_MAX_TURN          82
#define FOLLOW_ACCEL_MM_S2      150.0f
#define FOLLOW_ACCEL_TURN_MM_S2 340.0f
#define FOLLOW_LOST_MS          500
#define FOLLOW_ANGLE_LIMIT       60.0f
#define FOLLOW_X_SIGN            -1.0f

typedef struct {
    int16_t left;
    int16_t right;
} follow_cmd_t;

void Follow_Reset(void);
follow_cmd_t Follow_Update(const pdoa_report_t *r, uint16_t lost_ms, uint16_t dt_ms);

#endif
