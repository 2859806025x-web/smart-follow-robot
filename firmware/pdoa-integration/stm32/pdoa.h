/* pdoa.h — UWB PDoA 跟随套件：串口帧解析 + 滑动中值滤波
 *
 * 适用：基站×2（装车头横杆两端）+ 标签×1（人佩戴）
 * 输出：相对距离 dist_m、相对方位角 ang_deg（标签在车体坐标系的方位，右正左负）
 *
 * 两种常见协议都支持，二选一调用：
 *   1) 二进制帧：55 AA | LEN | int16 dist_mm | int16 ang_0.1deg | SUM
 *      —— 每个字节喂 pdoa_feed_byte()
 *   2) ASCII 行："1.234,-4.5\r\n" 或 "D:1.234 A:-4.5\r\n"
 *      —— 收到整行后喂 pdoa_feed_line()
 *
 * 坐标系约定（务必与实车一致，装反了就在初始化后加一句符号翻转）：
 *   x 轴 = 车头正前，z 轴 = 车体右侧，ang_deg = atan2(z, x)，右正左负。
 */
#ifndef PDOA_H
#define PDOA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PDOA_FILTER_N 5

typedef struct {
    /* 滤波后的输出 */
    float dist_m;
    float ang_deg;

    /* 状态 */
    uint32_t last_ms;      /* 最近一帧有效数据的时刻 */
    uint32_t ok_cnt;
    uint32_t err_cnt;

    /* 内部：环形缓存与解析状态 */
    float dbuf[PDOA_FILTER_N];
    float abuf[PDOA_FILTER_N];
    uint8_t idx;
    uint8_t filled;

    uint8_t  rx[32];
    uint8_t  rxlen;
    uint8_t  ascii[48];
    uint8_t  asciilen;
} pdoa_t;

void pdoa_init(pdoa_t *p);

/* 二进制协议：在 UART 接收中断/轮询里逐字节调用 */
void pdoa_feed_byte(pdoa_t *p, uint8_t b, uint32_t now_ms);

/* ASCII 协议：收到 '\n' 后把整行（不含换行）传进来 */
void pdoa_feed_line(pdoa_t *p, const char *line, uint32_t now_ms);

/* 数据是否新鲜：超时即视为跟丢 */
int  pdoa_valid(const pdoa_t *p, uint32_t now_ms, uint32_t timeout_ms);

/* 拿到“干净”的一帧：距离做中值、角度做中值，供控制环使用 */
int  pdoa_read(pdoa_t *p, float *dist_m, float *ang_deg);

#ifdef __cplusplus
}
#endif

#endif /* PDOA_H */