/* follow.h — 由 PDoA 的 (距离, 方位角) 生成差速车 v/ω 指令
 *
 * 控制目标：保持 D0 米跟随距离，同时把标签“对正”到车头正前。
 * 特点：死区（避免走走停停）+ 加速度限制（避免被跟随者急停时撞上去）+ 跟丢降速。
 */
#ifndef FOLLOW_H
#define FOLLOW_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float D0;       /* 目标跟随距离，m（建议 2.0，可 1.5–3.0） */
    float db_m;     /* 距离死区，m（±，建议 0.15） */
    float db_deg;   /* 角度死区，°（±，建议 6） */
    float v_max;    /* 最大线速度，m/s（台架 0.3，整机 0.8） */
    float w_max;    /* 最大角速度，rad/s（建议 1.2） */
    float acc_max;  /* 线加速度上限，m/s^2（建议 0.6） */
    float k_v;      /* 距离→速度 增益，1/s（建议 0.8） */
    float k_w;      /* 角度→角速度 增益，1/s（建议 1.6） */
    float d_stop;   /* 安全距离，m，小于此值只允许停车（建议 0.8） */
} follow_cfg_t;

typedef struct {
    float v;        /* 线速度指令，m/s */
    float w;        /* 角速度指令，rad/s，右转为正 */
    int   lost;     /* 1 = 目标丢失，正在减速 */
} follow_out_t;

void follow_default(follow_cfg_t *c);
void follow_reset(follow_out_t *o);

/* valid：pdoa_valid() 的结果；d/a_deg：pdoa_read() 的输出；dt：秒 */
void follow_step(const follow_cfg_t *c, int valid, float d, float a_deg,
                 float dt, follow_out_t *o);

#ifdef __cplusplus
}
#endif

#endif /* FOLLOW_H */