#include "bsp_pdoa.h"
#include "stm32f10x.h"
#include <string.h>

/*
 * 本版本串口分配（适配驱动板接 PB10/PB11 的小车）：
 *   USART1 PA9/PA10   -> 调试 printf（BSP/Usart1/usart.c）
 *   USART2 PA2/PA3    -> PDoA 基站 TX2/RX2（本文件）
 *   USART3 PB10/PB11  -> 四路电机驱动板（BSP/motor_model/bsp_motor_usart.c）
 *
 * PDoA 输出格式：JS + 4 位十六进制 JSON 长度 + JSON
 * 例：JS006D{"TWR": {"a16":"2E5C","R":3,"T":8605,"D":343,"P":1695,
 *               "Xcm":165,"Ycm":165,"O":14,"V":1,"X":53015,"Y":60972,"Z":10797}}
 */

#define PDOA_USART       USART2
#define PDOA_IRQn        USART2_IRQn
#define PDOA_IRQHandler  USART2_IRQHandler

#define PDOA_RB_SIZE     512
#define PDOA_JSON_MAX    256

static volatile uint8_t  s_rb[PDOA_RB_SIZE];
static volatile uint16_t s_head = 0;
static volatile uint16_t s_tail = 0;

pdoa_report_t g_pdoa;

/* ---------------- 环形缓冲（UART 中断写、主循环读） ---------------- */
static void rb_push(uint8_t c)
{
    uint16_t nh = (uint16_t)((s_head + 1u) % PDOA_RB_SIZE);
    if (nh != s_tail) {
        s_rb[s_head] = c;
        s_head = nh;
    }
}

/* ---------------- 初始化 ---------------- */
void PDOA_Init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef us;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    gpio.GPIO_Pin   = GPIO_Pin_2;       /* USART2_TX -> 基站 RX */
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin   = GPIO_Pin_3;       /* USART2_RX <- 基站 TX */
    gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    us.USART_BaudRate            = 115200;
    us.USART_WordLength          = USART_WordLength_8b;
    us.USART_StopBits            = USART_StopBits_1;
    us.USART_Parity              = USART_Parity_No;
    us.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    us.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(PDOA_USART, &us);

    USART_ITConfig(PDOA_USART, USART_IT_RXNE, ENABLE);

    nvic.NVIC_IRQChannel                   = PDOA_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2;
    nvic.NVIC_IRQChannelSubPriority        = 1;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(PDOA_USART, ENABLE);
}

void PDOA_SendString(const char *s)
{
    while (*s != '\0') {
        while (USART_GetFlagStatus(PDOA_USART, USART_FLAG_TXE) == RESET) { }
        USART_SendData(PDOA_USART, (uint16_t)(uint8_t)(*s));
        s++;
    }
}

/* USART2 接收中断：只往环形缓冲塞字节，解析在主循环做 */
void PDOA_IRQHandler(void)
{
    if (USART_GetITStatus(PDOA_USART, USART_IT_RXNE) != RESET) {
        uint8_t c = (uint8_t)USART_ReceiveData(PDOA_USART);
        rb_push(c);
    }
}

/* ---------------- JSON 解析 ---------------- */
static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static const char *json_find_key(const char *obj, const char *key)
{
    const char *p = obj;
    size_t n = strlen(key);
    while ((p = strstr(p, key)) != 0) {
        const char *q = p + n;
        while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n') q++;
        if (*q == ':') return q + 1;
        p += 1;
    }
    return 0;
}

static int json_num(const char *obj, const char *key, float *out)
{
    const char *p = json_find_key(obj, key);
    int neg = 0;
    float v = 0.0f;
    float scale;

    if (p == 0) return 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '-') { neg = 1; p++; }
    else if (*p == '+') p++;
    if (!((*p >= '0' && *p <= '9') || *p == '.')) return 0;

    while (*p >= '0' && *p <= '9') {
        v = v * 10.0f + (float)(*p - '0');
        p++;
    }
    if (*p == '.') {
        p++;
        scale = 0.1f;
        while (*p >= '0' && *p <= '9') {
            v += (float)(*p - '0') * scale;
            scale *= 0.1f;
            p++;
        }
    }
    if (*p == 'e' || *p == 'E') {
        int eneg = 0;
        int e = 0;
        p++;
        if (*p == '-') { eneg = 1; p++; }
        else if (*p == '+') p++;
        while (*p >= '0' && *p <= '9') {
            e = e * 10 + (*p - '0');
            p++;
        }
        while (e > 0) {
            if (eneg) v /= 10.0f;
            else v *= 10.0f;
            e--;
        }
    }
    *out = neg ? -v : v;
    return 1;
}

static int json_hex_id(const char *obj, const char *key, uint16_t *out)
{
    const char *p = json_find_key(obj, key);
    int n = 0;
    uint32_t v = 0;

    if (p == 0) return 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"') return 0;
    p++;
    while (*p != '\0' && *p != '"' && n < 4) {
        int h = hex_val(*p);
        if (h < 0) break;
        v = (v << 4) | (uint32_t)h;
        p++;
        n++;
    }
    if (n == 0) return 0;
    *out = (uint16_t)v;
    return 1;
}

static void pdoa_parse_json(const char *json)
{
    const char *t = strstr(json, "\"TWR\"");
    float d, x, y, p;
    uint16_t id;

    if (t == 0) return;
    if (!json_num(t, "\"D\"", &d)) return;
    if (!json_num(t, "\"Xcm\"", &x)) x = 0.0f;
    if (!json_num(t, "\"Ycm\"", &y)) y = 0.0f;
    if (!json_num(t, "\"P\"", &p))   p = 0.0f;
    if (!json_hex_id(t, "\"a16\"", &id)) id = 0;

    g_pdoa.tag_id   = id;
    g_pdoa.dist_cm  = d;
    g_pdoa.pdoa_deg = p;
    g_pdoa.x_cm     = x;
    g_pdoa.y_cm     = y;
    g_pdoa.seq++;
}

static void pdoa_feed(uint8_t c)
{
    static uint8_t  state = 0;
    static char     lenbuf[4];
    static uint8_t  len_n = 0;
    static uint16_t jlen = 0;
    static char     json[PDOA_JSON_MAX];
    static uint16_t jn = 0;

    switch (state) {
    case 0:                                   /* 等 'J' */
        if (c == 'J') state = 1;
        break;
    case 1:                                   /* 等 'S' */
        if (c == 'S') { state = 2; len_n = 0; }
        else if (c != 'J') state = 0;
        break;
    case 2:                                   /* 4 位长度 */
        if (hex_val((char)c) >= 0) {
            lenbuf[len_n++] = (char)c;
            if (len_n == 4) {
                jlen = (uint16_t)((hex_val(lenbuf[0]) << 12) |
                                  (hex_val(lenbuf[1]) << 8)  |
                                  (hex_val(lenbuf[2]) << 4)  |
                                   hex_val(lenbuf[3]));
                if (jlen == 0 || jlen > (PDOA_JSON_MAX - 1)) {
                    state = 0;
                } else {
                    jn = 0;
                    state = 3;
                }
            }
        } else {
            if (c == 'J') state = 1;
            else if (c == 'S') { state = 2; len_n = 0; }
            else state = 0;
        }
        break;
    case 3:                                   /* JSON body */
        json[jn++] = (char)c;
        if (jn >= jlen) {
            json[jn] = '\0';
            pdoa_parse_json(json);
            state = 0;
        }
        break;
    default:
        state = 0;
        break;
    }
}

void PDOA_Poll(void)
{
    while (s_tail != s_head) {
        uint8_t c = s_rb[s_tail];
        s_tail = (uint16_t)((s_tail + 1u) % PDOA_RB_SIZE);
        pdoa_feed(c);
    }
}
