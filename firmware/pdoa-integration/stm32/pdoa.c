/* pdoa.c — 见 pdoa.h 的说明 */
#include "pdoa.h"
#include <string.h>
#include <stdlib.h>

static float median_n(const float *v, uint8_t n)
{
    float t[PDOA_FILTER_N];
    uint8_t i, j;
    memcpy(t, v, sizeof(float) * n);
    for (i = 1; i < n; i++) {
        float key = t[i];
        j = i;
        while (j > 0 && t[j - 1] > key) { t[j] = t[j - 1]; j--; }
        t[j] = key;
    }
    return t[n / 2];
}

void pdoa_init(pdoa_t *p)
{
    memset(p, 0, sizeof(*p));
    p->dist_m = 0.0f;
    p->ang_deg = 0.0f;
}

static void push_sample(pdoa_t *p, float d, float a, uint32_t now_ms)
{
    p->dbuf[p->idx] = d;
    p->abuf[p->idx] = a;
    p->idx = (uint8_t)((p->idx + 1) % PDOA_FILTER_N);
    if (p->filled < PDOA_FILTER_N) p->filled++;

    p->dist_m = median_n(p->dbuf, p->filled);
    p->ang_deg = median_n(p->abuf, p->filled);
    p->last_ms = now_ms;
    p->ok_cnt++;
}

void pdoa_feed_byte(pdoa_t *p, uint8_t b, uint32_t now_ms)
{
    /* 找帧头 */
    if (p->rxlen == 0 && b != 0x55) return;
    if (p->rxlen == 1 && b != 0xAA) { p->rxlen = (b == 0x55) ? 1 : 0; return; }

    if (p->rxlen < sizeof(p->rx)) p->rx[p->rxlen++] = b;
    else { p->rxlen = 0; p->err_cnt++; return; }

    if (p->rxlen < 3) return;

    uint8_t len = p->rx[2];
    if (len < 4 || len > (sizeof(p->rx) - 4)) { p->rxlen = 0; p->err_cnt++; return; }

    uint16_t total = (uint16_t)(3 + len + 1);
    if (p->rxlen < total) return;

    uint8_t sum = 0;
    for (uint16_t i = 0; i < (uint16_t)(3 + len); i++) sum = (uint8_t)(sum + p->rx[i]);
    if (sum != p->rx[3 + len]) { p->rxlen = 0; p->err_cnt++; return; }

    int16_t d_mm = (int16_t)((uint16_t)p->rx[3] | ((uint16_t)p->rx[4] << 8));
    int16_t a_dd = (int16_t)((uint16_t)p->rx[5] | ((uint16_t)p->rx[6] << 8));
    push_sample(p, d_mm / 1000.0f, a_dd / 10.0f, now_ms);
    p->rxlen = 0;
}

static const char *skip_to_number(const char *s)
{
    while (*s) {
        if ((*s >= '0' && *s <= '9') || *s == '-' || *s == '+' || *s == '.') return s;
        s++;
    }
    return s;
}

static int parse_two_floats(const char *s, float *x, float *y)
{
    char *end;
    s = skip_to_number(s);
    *x = strtof(s, &end);
    if (end == s) return 0;
    /* 跳过分隔符（空格、逗号、标签字母等），找第二个数 */
    s = skip_to_number(end);
    *y = strtof(s, &end);
    if (end == s) return 0;
    return 1;
}

void pdoa_feed_line(pdoa_t *p, const char *line, uint32_t now_ms)
{
    float x, y;
    if (!parse_two_floats(line, &x, &y)) { p->err_cnt++; return; }
    /* 约定：距离 < 50 视为米，否则视为毫米；角度绝对值 > 180 视为 0.1° */
    float d = (x < 50.0f) ? x : x / 1000.0f;
    float a = (y > 180.0f || y < -180.0f) ? y / 10.0f : y;
    push_sample(p, d, a, now_ms);
}

int pdoa_valid(const pdoa_t *p, uint32_t now_ms, uint32_t timeout_ms)
{
    return (p->ok_cnt > 0) && ((now_ms - p->last_ms) <= timeout_ms);
}

int pdoa_read(pdoa_t *p, float *dist_m, float *ang_deg)
{
    if (p->filled == 0) return 0;
    *dist_m = p->dist_m;
    *ang_deg = p->ang_deg;
    return 1;
}