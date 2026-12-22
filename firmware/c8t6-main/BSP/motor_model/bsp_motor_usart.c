#include "bsp_motor_usart.h"

/*
 * 电机驱动板在本项目里走软件 I2C（与商家 PS2 手柄参考程序一致）：
 *   PB10 = SCL，PB11 = SDA，7 位地址 0x26。
 * 原来的 USART3 版本已废弃，这里保留文件名和函数名，避免改工程文件列表。
 */

volatile uint8_t g_i2c_ok = 0;

static void i2c_delay(void)
{
    delay_us(2);
}

static void scl_high(void) { GPIOB->BSRR = GPIO_Pin_10; }
static void scl_low(void)  { GPIOB->BRR  = GPIO_Pin_10; }
static void sda_high(void) { GPIOB->BSRR = GPIO_Pin_11; }
static void sda_low(void)  { GPIOB->BRR  = GPIO_Pin_11; }
static uint8_t sda_read(void) { return (GPIOB->IDR & GPIO_Pin_11) ? 1u : 0u; }

static void sda_out(void)
{
    /* PB11：推挽输出 50MHz */
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 12)) | (0x3u << 12);
}

static void sda_in(void)
{
    /* PB11：上拉输入 */
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 12)) | (0x8u << 12);
    GPIOB->BSRR = GPIO_Pin_11;
}

static uint8_t i2c_start(void)
{
    sda_out();
    sda_high();
    scl_high();
    i2c_delay();
    if (!sda_read()) return 0; /* 总线忙 */
    sda_low();
    i2c_delay();
    scl_low();
    i2c_delay();
    return 1;
}

static void i2c_stop(void)
{
    scl_low();
    sda_out();
    sda_low();
    i2c_delay();
    scl_high();
    i2c_delay();
    sda_high();
    i2c_delay();
}

static void i2c_send_byte(uint8_t b)
{
    uint8_t i;
    sda_out();
    scl_low();
    for (i = 0; i < 8; i++) {
        if (b & 0x80u) sda_high(); else sda_low();
        b <<= 1;
        i2c_delay();
        scl_high();
        i2c_delay();
        scl_low();
        i2c_delay();
    }
}

static uint8_t i2c_wait_ack(void)
{
    uint8_t t = 0;
    sda_in();
    i2c_delay();
    scl_high();
    i2c_delay();
    while (sda_read() && t < 100u) {
        t++;
        i2c_delay();
    }
    scl_low();
    i2c_delay();
    return (t < 100u) ? 1u : 0u;
}

static uint8_t i2c_read_byte(uint8_t ack)
{
    uint8_t i, v = 0;
    sda_in();
    for (i = 0; i < 8; i++) {
        scl_low();
        i2c_delay();
        scl_high();
        i2c_delay();
        v <<= 1;
        if (sda_read()) v |= 1u;
        scl_low();
        i2c_delay();
    }
    sda_out();
    if (ack) sda_low(); else sda_high();
    i2c_delay();
    scl_high();
    i2c_delay();
    scl_low();
    i2c_delay();
    return v;
}

/* 总线恢复：MCU 在传输中途被复位时，从机可能把 SDA 拉住；
 * 释放 SDA，发 9 个 SCL 脉冲让它走完当前字节，再补一个 STOP。 */
static void i2c_bus_recover(void)
{
    uint8_t i;
    sda_in();
    scl_high();
    delay_us(5);
    for (i = 0; i < 9; i++) {
        scl_low();
        delay_us(5);
        scl_high();
        delay_us(5);
    }
    scl_low();
    delay_us(5);
    sda_out();
    sda_low();
    delay_us(5);
    scl_high();
    delay_us(5);
    sda_high();
    delay_us(5);
}

static int i2c_write_body(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data)
{
    uint8_t i;
    if (!i2c_start()) return 1;
    i2c_send_byte((uint8_t)(addr << 1));
    if (!i2c_wait_ack()) { i2c_stop(); return 1; }
    i2c_send_byte(reg);
    if (!i2c_wait_ack()) { i2c_stop(); return 1; }
    for (i = 0; i < len; i++) {
        i2c_send_byte(data[i]);
        if (!i2c_wait_ack()) { i2c_stop(); return 1; }
    }
    i2c_stop();
    return 0;
}

int i2cWrite(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data)
{
    if (i2c_write_body(addr, reg, len, data) == 0) {
        g_i2c_ok = 1;
        return 0;
    }
    /* 失败后先恢复总线，再重试一次 */
    i2c_bus_recover();
    if (i2c_write_body(addr, reg, len, data) == 0) {
        g_i2c_ok = 1;
        return 0;
    }
    i2c_bus_recover();
    g_i2c_ok = 0;
    return 1;
}

int i2cRead(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
    if (!i2c_start()) return 1;
    i2c_send_byte((uint8_t)(addr << 1));
    if (!i2c_wait_ack()) { i2c_stop(); return 1; }
    i2c_send_byte(reg);
    if (!i2c_wait_ack()) { i2c_stop(); return 1; }
    if (!i2c_start()) return 1;
    i2c_send_byte((uint8_t)((addr << 1) | 1u));
    if (!i2c_wait_ack()) { i2c_stop(); return 1; }
    while (len > 0) {
        *buf++ = i2c_read_byte((len > 1) ? 1u : 0u);
        len--;
    }
    i2c_stop();
    return 0;
}

void Motor_Usart_init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    g.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
    g.GPIO_Mode = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &g);
    scl_high();
    sda_high();
    delay_us(10);
    i2c_bus_recover();
}

void Send_Motor_U8(uint8_t Data)
{
    (void)Data; /* I2C 版本不使用 */
}

void Send_Motor_ArrayU8(uint8_t *pData, uint16_t Length)
{
    (void)pData;
    (void)Length;
}
