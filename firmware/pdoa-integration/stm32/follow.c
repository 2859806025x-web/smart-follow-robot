/* follow.c — 见 follow.h */
#include "follow.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979f
#endif

static float clampf(float x, float lo, float hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

void follow_default(follow_cfg_t *c)
{
    c->D0      = 2.0f;
    c->db_m    = 0.15f;
    c->db_deg  = 6.0f;
    c->v_max   = 0.30f;   /* 台架先限 0.3，整机再放到 0.8 */
    c->w_max   = 1.2f;
    c->acc_max = 0.6f;
    c->k_v     = 0.8f;
    c->k_w     = 1.6f;
    c->d_stop  = 0.8f;
}

void follow_reset(follow_out_t *o)
{
    o->v = 0.0f;
    o->w = 0.0f;
    o->lost = 0;
}

void follow_step(const follow_cfg_t *c, int valid, float d, float a_deg,
                 float dt, follow_out_t *o)
{
    if (dt <= 0.0f) dt = 0.02f;
    if (dt > 0.2f)  dt = 0.2f;

    /* ---- 跟丢：按最大减速度停车，方向回正 ---- */
    if (!valid) {
        float dv = c->acc_max * dt;
        o->v = (o->v > 0.0f) ? fmaxf(o->v - dv, 0.0f) : fminf(o->v + dv, 0.0f);
        o->w = 0.0f;
        o->lost = 1;
        return;
    }
    o->lost = 0;

    float err_d = d - c->D0;
    float err_a = a_deg;
    float v_des, w_des;

    /* ---- 距离环：死区 + 增益 + 限幅 ---- */
    if (fabsf(err_d) <= c->db_m) {
        v_des = 0.0f;                 /* 死区内不追，避免“走走停停” */
    } else {
        v_des = c->k_v * (err_d - (err_d > 0 ? c->db_m : -c->db_m));
        v_des = clampf(v_des, -c->v_max * 0.5f, c->v_max);   /* 后退慢一点 */
    }
    if (d < c->d_stop) v_des = 0.0f;  /* 太近只准停，不准继续前进 */

    /* ---- 角度环：死区 + 增益，速度越高转角越小（防甩尾） ---- */
    if (fabsf(err_a) <= c->db_deg) {
        w_des = 0.0f;
    } else {
        float a_rad = (err_a - (err_a > 0 ? c->db_deg : -c->db_deg)) * (float)M_PI / 180.0f;
        w_des = c->k_w * a_rad;
        float limit = c->w_max * (1.0f - 0.5f * fabsf(o->v) / (c->v_max + 1e-3f));
        w_des = clampf(w_des, -limit, limit);
    }

    /* ---- 加速度限制：只作用在 v 上 ---- */
    float dv = c->acc_max * dt;
    if (v_des > o->v) o->v = fminf(o->v + dv, v_des);
    else              o->v = fmaxf(o->v - dv, v_des);

    /* ---- 边转边走会放大误差，低速时给一点转向增益补偿 ---- */
    if (fabsf(o->v) < 0.05f) o->w = w_des;
    else                     o->w = 0.85f * w_des + 0.15f * o->w;
}