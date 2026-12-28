#include "bsp_motor_usart.h"

/*
 * Software I2C for the F103RCT6 four-channel motor driver board.
 *
 * BORING TECH H743VIT6 PRO board notes:
 *   PB12/PB13/PB14/PB15 are connected to the onboard SPI W25Q64,
 *   PB10 is QSPI CS and PB11 is on the camera header.
 *   To avoid those onboard peripherals, this port uses:
 *       PA0 = SCL
 *       PA1 = SDA
 *   Driver board 7-bit address = 0x26.
 *   Do not install a TFT/camera FPC module while using PA0/PA1 as GPIO.
 */

#define I2C_SCL_PORT  GPIOA
#define I2C_SCL_PIN   GPIO_PIN_0
#define I2C_SDA_PORT  GPIOA
#define I2C_SDA_PIN   GPIO_PIN_1

volatile uint8_t g_i2c_ok = 0;

static void dwt_delay_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void i2c_delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = (SystemCoreClock / 1000000U) * us;
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) { }
}

static void i2c_delay(void)
{
    i2c_delay_us(2U);
}

static void scl_high(void) { HAL_GPIO_WritePin(I2C_SCL_PORT, I2C_SCL_PIN, GPIO_PIN_SET); }
static void scl_low(void)  { HAL_GPIO_WritePin(I2C_SCL_PORT, I2C_SCL_PIN, GPIO_PIN_RESET); }
static void sda_high(void) { HAL_GPIO_WritePin(I2C_SDA_PORT, I2C_SDA_PIN, GPIO_PIN_SET); }
static void sda_low(void)  { HAL_GPIO_WritePin(I2C_SDA_PORT, I2C_SDA_PIN, GPIO_PIN_RESET); }
static uint8_t sda_read(void)
{
    return (HAL_GPIO_ReadPin(I2C_SDA_PORT, I2C_SDA_PIN) == GPIO_PIN_SET) ? 1u : 0u;
}

static void sda_out(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = I2C_SDA_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(I2C_SDA_PORT, &g);
}

static void sda_in(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = I2C_SDA_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(I2C_SDA_PORT, &g);
}

static uint8_t i2c_start(void)
{
    sda_out();
    sda_high();
    scl_high();
    i2c_delay();
    if (!sda_read()) return 0; /* bus busy */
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

static void i2c_bus_recover(void)
{
    uint8_t i;
    sda_in();
    scl_high();
    i2c_delay_us(5U);
    for (i = 0; i < 9; i++) {
        scl_low();
        i2c_delay_us(5U);
        scl_high();
        i2c_delay_us(5U);
    }
    scl_low();
    i2c_delay_us(5U);
    sda_out();
    sda_low();
    i2c_delay_us(5U);
    scl_high();
    i2c_delay_us(5U);
    sda_high();
    i2c_delay_us(5U);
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
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    dwt_delay_init();

    g.Pin = I2C_SCL_PIN | I2C_SDA_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &g);

    scl_high();
    sda_high();
    i2c_delay_us(10U);
    i2c_bus_recover();
}

void Send_Motor_U8(uint8_t Data)
{
    (void)Data;
}

void Send_Motor_ArrayU8(uint8_t *pData, uint16_t Length)
{
    (void)pData;
    (void)Length;
}
