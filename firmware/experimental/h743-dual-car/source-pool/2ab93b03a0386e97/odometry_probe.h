#ifndef ODOMETRY_PROBE_H
#define ODOMETRY_PROBE_H

#include <stdint.h>

typedef struct {
    uint32_t last_left, last_right, last_left_front, last_right_front, last_ms;
    float left_mm, right_mm, distance_mm, x_mm, y_mm;
    float yaw_rad, heading_x, heading_y;
    uint8_t started, fault;
} odometry_t;

static inline void odometry_reset(odometry_t *odo)
{
    const odometry_t initial = {0};
    *odo = initial;
    odo->heading_x = 1.0f;
}

static inline float odometry_count_delta(uint32_t current, uint32_t previous)
{
    const uint32_t delta = current - previous;
    return delta <= UINT32_C(0x7fffffff)
        ? (float)delta
        : -(float)(~delta) - 1.0f;
}

/* Angles are bounded to +/-0.5 rad per sample before calling this helper. */
static inline void odometry_rotation(float angle, float *sine, float *cosine)
{
    const float squared = angle * angle;
    *sine = angle * (1.0f + squared * (-1.0f/6.0f + squared/120.0f));
    *cosine = 1.0f + squared * (-0.5f + squared * (1.0f/24.0f - squared/720.0f));
}

static inline void odometry_update(odometry_t *odo, uint32_t left, uint32_t right,
                                   uint32_t left_front, uint32_t right_front,
                                   uint32_t now, float left_mm_per_count,
                                   float right_mm_per_count, float track_mm)
{
    if (odo->fault) return;
    if (!odo->started) {
        odo->last_left = left;
        odo->last_right = right;
        odo->last_left_front = left_front;
        odo->last_right_front = right_front;
        odo->last_ms = now;
        odo->started = 1;
        return;
    }

    /* All four measurements count down when moving forwards. */
    const float dlr = -odometry_count_delta(left, odo->last_left) * left_mm_per_count;
    const float dlf = -odometry_count_delta(left_front, odo->last_left_front) * left_mm_per_count;
    const float dl = 0.5f*(dlr+dlf);
    const float drr = -odometry_count_delta(right, odo->last_right) * right_mm_per_count;
    const float drf = -odometry_count_delta(right_front, odo->last_right_front) * right_mm_per_count;
    const float dr = 0.5f*(drr+drf);
    const float ds = 0.5f * (dl + dr);
    const float dyaw = (dr - dl) / track_mm;
    if (now - odo->last_ms > 300u ||
        dlr < -120.0f || dlr > 120.0f || dlf < -120.0f || dlf > 120.0f ||
        drr < -120.0f || drr > 120.0f || drf < -120.0f || drf > 120.0f || dl < -120.0f || dl > 120.0f ||
        dr < -120.0f || dr > 120.0f || dyaw < -0.5f || dyaw > 0.5f) {
        odo->fault = 1;
        return;
    }

    float sn, cs;
    const float half_angle = 0.5f * dyaw;
    odometry_rotation(half_angle, &sn, &cs);
    const float hx = odo->heading_x;
    const float hy = odo->heading_y;
    const float travel = ds * (1.0f - half_angle*half_angle/6.0f);
    odo->x_mm += travel * (hx*cs - hy*sn);
    odo->y_mm += travel * (hx*sn + hy*cs);

    odometry_rotation(dyaw, &sn, &cs);
    const float next_x = hx*cs - hy*sn;
    const float next_y = hx*sn + hy*cs;
    const float correction = 1.5f - 0.5f*(next_x*next_x + next_y*next_y);
    odo->heading_x = next_x * correction;
    odo->heading_y = next_y * correction;
    odo->yaw_rad += dyaw;
    if (odo->yaw_rad > 3.14159265f) odo->yaw_rad -= 6.28318531f;
    if (odo->yaw_rad < -3.14159265f) odo->yaw_rad += 6.28318531f;

    odo->left_mm += dl;
    odo->right_mm += dr;
    odo->distance_mm += ds;
    odo->last_left = left;
    odo->last_right = right;
    odo->last_left_front = left_front;
    odo->last_right_front = right_front;
    odo->last_ms = now;
}

#endif
