#include "app_motor_usart.h"

/* 四路电机驱动板：I2C 地址 0x26，寄存器见 boss 手柄参考工程 bsp_motor_iic.h */
#define MOTOR_ADDR       0x26u
#define REG_MOTOR_TYPE   0x01u
#define REG_DEADZONE     0x02u
#define REG_PULSE_LINE   0x03u
#define REG_PULSE_PHASE  0x04u
#define REG_WHEEL_DIA    0x05u
#define REG_SPEED        0x06u
#define REG_PWM          0x07u

int Encoder_Offset[4];
int Encoder_Now[4];
float g_Speed[4];
uint8_t g_recv_flag = 0;

extern int i2cWrite(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data);

static void put_u16(uint8_t *b, uint16_t v)
{
    b[0] = (uint8_t)(v >> 8);
    b[1] = (uint8_t)(v & 0xFFu);
}

static void put_i16(uint8_t *b, int16_t v)
{
    b[0] = (uint8_t)((uint16_t)v >> 8);
    b[1] = (uint8_t)((uint16_t)v & 0xFFu);
}

void send_motor_type(motor_type_t data)
{
    uint8_t b = (uint8_t)data;
    i2cWrite(MOTOR_ADDR, REG_MOTOR_TYPE, 1, &b);
}

void send_motor_deadzone(uint16_t data)
{
    uint8_t b[2];
    put_u16(b, data);
    i2cWrite(MOTOR_ADDR, REG_DEADZONE, 2, b);
}

void send_pulse_line(uint16_t data)
{
    uint8_t b[2];
    put_u16(b, data);
    i2cWrite(MOTOR_ADDR, REG_PULSE_LINE, 2, b);
}

void send_pulse_phase(uint16_t data)
{
    uint8_t b[2];
    put_u16(b, data);
    i2cWrite(MOTOR_ADDR, REG_PULSE_PHASE, 2, b);
}

void send_wheel_diameter(float data)
{
    uint8_t b[4];
    memcpy(b, &data, 4);
    i2cWrite(MOTOR_ADDR, REG_WHEEL_DIA, 4, b);
}

void send_motor_PID(float P, float I, float D)
{
    (void)P; (void)I; (void)D; /* 该驱动板没有 PID 寄存器 */
}

void send_upload_data(bool ALLEncoder_Switch, bool TenEncoder_Switch, bool Speed_Switch)
{
    (void)ALLEncoder_Switch;
    (void)TenEncoder_Switch;
    (void)Speed_Switch; /* I2C 版本不需要主动上传配置 */
}

void Contrl_Speed(int16_t M1_speed, int16_t M2_speed, int16_t M3_speed, int16_t M4_speed)
{
    uint8_t b[8];
    put_i16(&b[0], M1_speed);
    put_i16(&b[2], M2_speed);
    put_i16(&b[4], M3_speed);
    put_i16(&b[6], M4_speed);
    i2cWrite(MOTOR_ADDR, REG_SPEED, 8, b);
}

void Contrl_Pwm(int16_t M1_pwm, int16_t M2_pwm, int16_t M3_pwm, int16_t M4_pwm)
{
    uint8_t b[8];
    put_i16(&b[0], M1_pwm);
    put_i16(&b[2], M2_pwm);
    put_i16(&b[4], M3_pwm);
    put_i16(&b[6], M4_pwm);
    i2cWrite(MOTOR_ADDR, REG_PWM, 8, b);
}

void Deal_Control_Rxtemp(uint8_t rxtemp)
{
    (void)rxtemp;
}

void Deal_data_real(void)
{
    /* I2C 版本暂时不用编码器回传；后续需要时调用 i2cRead(0x26, 0x10..0x13, ...) */
}
