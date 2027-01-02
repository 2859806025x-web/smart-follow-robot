#include "bsp_pdoa.h"
#include "usart.h"
#include <string.h>

/* PDoA base station is connected to USART2 (PA2/PA3), 115200 8N1.
 * Diagnostic accepts plain JSON or JS-prefixed JSON, e.g. JS006D{"TWR":{...}}.
 */
#define PDOA_RB_SIZE     2048
#define PDOA_JSON_MAX    768

static volatile uint8_t  s_rb[PDOA_RB_SIZE];
static volatile uint16_t s_head = 0;
static volatile uint16_t s_tail = 0;
static uint8_t s_rx_byte = 0;

#include <stdio.h>
pdoa_report_t g_pdoa;
static volatile uint32_t bytes, drops, errors, ore, fe, ne, armFail, pending;
static uint32_t restarts, frames, reject, broken, lastAttempt;
uint32_t PDOA_Bytes(void){return bytes;}
uint32_t PDOA_Errors(void){return errors;}
static char raw[121],json[PDOA_JSON_MAX];
static unsigned pos,depth,quoted,escaped;
static void reset_frame(void){ pos=depth=quoted=escaped=0; }
void PDOA_Error(uint32_t code){
    errors++;
    if(code & HAL_UART_ERROR_ORE) ore++;
    if(code & HAL_UART_ERROR_FE) fe++;
    if(code & HAL_UART_ERROR_NE) ne++;
    pending=1;
}
static void arm(void){
    if(HAL_UART_Receive_IT(&huart2,&s_rx_byte,1)!=HAL_OK){armFail++;pending=1;}
}
static void restart(void){
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    HAL_UART_AbortReceive(&huart2);
    __HAL_UART_CLEAR_FLAG(&huart2, UART_CLEAR_OREF|UART_CLEAR_FEF|UART_CLEAR_NEF|UART_CLEAR_PEF);
    __HAL_UART_SEND_REQ(&huart2,UART_RXDATA_FLUSH_REQUEST);
    s_tail=s_head;
    reset_frame();
    pending=0;
    arm();
    lastAttempt=HAL_GetTick();
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

static void rb_push(uint8_t c)
{
    uint16_t nh = (uint16_t)((s_head + 1u) % PDOA_RB_SIZE);
    if (nh != s_tail) {
        s_rb[s_head] = c;
        s_head = nh;
    } else {drops++;pending=1;}
}

void PDOA_Init(void)
{
    s_head = 0;
    s_tail = 0;
    restart();
}

void PDOA_SendString(const char *s)
{
    (void)HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 200);
}

void PDOA_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        rb_push(s_rx_byte);
        bytes++; arm();
    }
}

/* ---------------- JSON parsing ---------------- */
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
            e = e * 10 + (*p - '0'); if(e>12) return 0;
            p++;
        }
        while (e > 0) {
            if (eneg) v /= 10.0f;
            else v *= 10.0f;
            e--;
        }
    }
    if (!(v<=1000000.0f)) return 0;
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
    if(!depth && c!='{') return;
    if(pos>=sizeof(json)-1 || !c){broken++;reset_frame();return;}
    json[pos++]=(char)c;
    if(quoted){
        if(escaped) escaped=0;
        else if(c=='\\') escaped=1;
        else if(c=='"') quoted=0;
        return;
    }
    if(c=='"') quoted=1;
    else if(c=='{') depth++;
    else if(c=='}' && --depth==0){
        json[pos]=0;
        frames++;
        uint32_t before=g_pdoa.seq;
        pdoa_parse_json(json);
        if(g_pdoa.seq==before) reject++;
        for(unsigned i=0;i<sizeof(raw);i++){
            raw[i]=(json[i] && (json[i]<32 || json[i]>126))?' ':json[i];
            if(!json[i])break;
        }
        raw[sizeof(raw)-1]=0;
        reset_frame();
    }
}
void PDOA_Poll(void)
{
    static uint32_t recent;
    uint32_t now=HAL_GetTick();
    if((pending || huart2.RxState==HAL_UART_STATE_READY) && now-lastAttempt>=20u){
        restarts++; restart();
    }
    if(depth && now-recent>300u){broken++;reset_frame();}
    while(s_tail!=s_head){
        uint8_t c=s_rb[s_tail];
        s_tail=(s_tail+1u)%PDOA_RB_SIZE;
        recent=now;
        pdoa_feed(c);
    }
}
#define U(x) ((unsigned long)(x))
void PDOA_Report(void){
    static uint32_t prev,prevSeq;
    uint32_t n=bytes;
    printf("[P2] rx=%lu delta=%lu json=%lu ok=%lu new=%lu reject=%lu broken=%lu drop=%lu err=%lu ore=%lu fe=%lu ne=%lu restart=%lu armFail=%lu\r\n",
       U(n),U(n-prev),U(frames),U(g_pdoa.seq),U(g_pdoa.seq-prevSeq),U(reject),U(broken),U(drops),U(errors),U(ore),U(fe),U(ne),U(restarts),U(armFail));
    if(n!=prev && raw[0])printf("[P2LAST] %s\r\n",raw);
    prev=n;prevSeq=g_pdoa.seq;
}
