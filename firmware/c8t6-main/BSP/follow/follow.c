#include "follow.h"
#include <math.h>

static float   s_v = 0.0f;
static float   s_turn = 0.0f;
static float   s_dist_f = 0.0f;
static float   s_ang_f = 0.0f;
static uint8_t s_have = 0;

void Follow_Reset(void)
{
    s_v = 0.0f;
    s_turn = 0.0f;
    s_dist_f = 0.0f;
    s_ang_f = 0.0f;
    s_have = 0;
}

static float clampf(float v, float lo, float hi)
{
    if (v > hi) return hi;
    if (v < lo) return lo;
    return v;
}

follow_cmd_t Follow_Update(const pdoa_report_t *r, uint16_t lost_ms, uint16_t dt_ms)
{
    float tv = 0.0f;
    float tt = 0.0f;
    float max_step;
    float max_ts;
    follow_cmd_t out;
    float left, right;

    if (dt_ms == 0) dt_ms = 20;
    max_step = FOLLOW_ACCEL_MM_S2 * (float)dt_ms * 0.001f;
    max_ts   = FOLLOW_ACCEL_TURN_MM_S2 * (float)dt_ms * 0.001f;

    if (r->seq != 0 && lost_ms <= FOLLOW_LOST_MS) {
        float d = r->dist_cm;
        float x = FOLLOW_X_SIGN * r->x_cm;
        float y = r->y_cm;
        float ang;

        if (d <= 0.0f) d = (float)sqrt((double)(x * x + y * y));

        if (d > FOLLOW_MIN_DIST_CM) {
            if (y <= 0.0f) {
                /* 标签在基站平面后方：原地向该侧慢转找回 */
                tv = 0.0f;
                tt = (x >= 0.0f ? 1.0f : -1.0f) * 100.0f;
            } else {
                ang = (float)atan2((double)x, (double)y) * 57.29578f;
                if (!s_have) {
                    s_dist_f = d;
                    s_ang_f  = ang;
                    s_have = 1;
                } else {
                    s_dist_f += 0.35f * (d - s_dist_f);
                    s_ang_f  += 0.35f * (ang - s_ang_f);
                }

                if (s_ang_f > FOLLOW_ANGLE_LIMIT || s_ang_f < -FOLLOW_ANGLE_LIMIT) {
                    tv = 0.0f;
                    tt = (s_ang_f >= 0.0f ? 1.0f : -1.0f) * 100.0f;
                } else {
                    float err = s_dist_f - FOLLOW_TARGET_CM;
                    if (fabs(err) > FOLLOW_DEAD_CM) {
                        tv = FOLLOW_KP_DIST * err;
                    }
                    tt = FOLLOW_KP_ANGLE * s_ang_f;
                }
            }
        } else {
            /* 距离太近：停车，并让平滑器重新起步 */
            tv = 0.0f;
            tt = 0.0f;
            s_have = 0;
        }
    } else {
        /* 丢帧超时/尚未收到有效帧 */
        s_have = 0;
    }

    tv = clampf(tv, -(float)FOLLOW_MAX_SPEED, (float)FOLLOW_MAX_SPEED);
    tt = clampf(tt, -(float)FOLLOW_MAX_TURN, (float)FOLLOW_MAX_TURN);

    /* 加速度限幅：避免猛冲 */
    if (tv > s_v + max_step) s_v += max_step;
    else if (tv < s_v - max_step) s_v -= max_step;
    else s_v = tv;

    if (tt > s_turn + max_ts) s_turn += max_ts;
    else if (tt < s_turn - max_ts) s_turn -= max_ts;
    else s_turn = tt;

    /* 差速混合：左 = v + turn，右 = v - turn（turn>0 向右转） */
    left  = s_v + s_turn;
    right = s_v - s_turn;

    left  = clampf(left,  -(float)FOLLOW_MAX_SPEED, (float)FOLLOW_MAX_SPEED);
    right = clampf(right, -(float)FOLLOW_MAX_SPEED, (float)FOLLOW_MAX_SPEED);

    out.left  = (int16_t)left;
    out.right = (int16_t)right;
    return out;
}
