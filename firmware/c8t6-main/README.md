# c8t6-main · 单车 PDoA 跟随基线（v0.1.0）

STM32F103C8T6 主控工程：USART2 收 PDoA 基站 JSON → 跟随控制 → 软件 I2C（PB10/PB11）驱动 F103RCT6 四路电机板。**这是当前演示基线。**

## 打开与编译

- 用 Keil MDK 5 打开 `USER/USART.uvprojx`。
- 器件 `STM32F103C8`；宏 `STM32F10X_MD,USE_STDPERIPH_DRIVER`；勾选 **Use MicroLIB**。
- 编译输出 `OBJ/USART.hex`（构建产物不提交）。
- 已验证编译器：AC5 与 AC6（`BSP/Usart1/usart.c` 已用条件编译兼容）。

## 接线（以代码为准）

| 功能 | 引脚 | 连接 | 说明 |
|---|---|---|---|
| 调试串口 USART1 | PA9 TX / PA10 RX | USB-TTL 的 RXD / TXD，GND 共地 | 115200 8N1，`printf` 输出 |
| PDoA 基站 USART2 | PA2 TX / PA3 RX | 基站 TX2→PA3，RX2→PA2 | 115200，JSON；不要接 TX1/RX1 |
| 驱动板 I2C | PB10 SCL / PB11 SDA | F103RCT6 驱动板 I2C | 软件 I2C，地址 `0x26`；**不是 USART3** |
| 供电 | 3.3V / GND | 底板与模块 | 共地；先轮子架空测试 |

> 目录名 `BSP/motor_model/bsp_motor_usart.c`、`BSP/Usart1/` 为历史命名；实际实现分别是软件 I2C 驱动与 USART1 调试口。

## 控制逻辑

- `USER/main.c`：初始化 → `Motor_Usart_init()` 后发驱动板配置（`MOTOR_TYPE=2`）→ `PDOA_Init()`（`PDOA_AT_INIT=0` 被动监听）→ 20 ms 周期。
- 每 20 ms：`Follow_Update(&g_pdoa, lost_ms, dt_ms)` 得到左右轮速 mm/s；`pwm_l = -cmd.left*5`、`pwm_r = -cmd.right*5`，限幅 ±1500，`Contrl_Pwm(pwm_l,pwm_l,pwm_r,pwm_r)`。
- 每 500 ms 调试打印：`D= X= Y= L= R= lost= seq= i2c=`。
- 参数见 `BSP/follow/follow.h`：`FOLLOW_TARGET_CM=150`、`FOLLOW_MAX_SPEED=165`、`FOLLOW_MAX_TURN=82`、`FOLLOW_LOST_MS=500`、`FOLLOW_X_SIGN=-1.0f`。
- 丢帧超过 500 ms 停车；驱动板 I2C 写收到 ACK 时 `i2c=1`。

## 台架验收

1. 先给基站/标签供电，确认基站 OLED 有 D/A；基站已用 PC 配好 JSON 并 `AT+SAVE`。
2. 轮子架空，串口助手选 USB-TTL 的 COM 口、115200、ASCII。
3. 观察 `seq` 递增、`i2c=1`、`lost` 周期性归 0；移动标签时 `D/X/Y` 与 `L/R` 变化正确。
4. 确认方向后再接电机动力电源、落地低速测试。
5. 若 `i2c=0`：检查 PB10/PB11 是否接反、共地、驱动板供电及厂家固件；若左右反向改 `FOLLOW_X_SIGN`，前进/后退反了改 PWM 符号负号。

## 相关文档

- [硬件架构与接线](../../docs/05-软件与联调/硬件架构与接线.md)
- [固件说明](../../docs/05-软件与联调/固件说明.md)
- [PDoA 配置与协议](../../docs/05-软件与联调/PDoA配置与协议.md)
- 发布 hex：`../releases/v0.1.0/USART_pdoa_pwm_faster.hex`
