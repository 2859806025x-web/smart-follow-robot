# H743 双车实验源代码（2026-12-29～31）

这是台架实验历史，不是生产固件。基准为仓库提交 `f1e7250224a3e4ce038d15a9a5e04fbb0b739ca4` 下 `firmware/h743-cubeide`。保留16个阶段的 **Core/Components C、H、启动汇编差异**。相同文件只存一次：`variants.json` 将原始相对路径映射至 `source-pool/<内容哈希前16位>/<文件名>`。这使版本可单独浏览和恢复，不复制第三方 HAL 库、不覆盖正式主控。非源码配置及原本本机专用构建工具未同步，构建环境须依版本核对；没有提交 HEX、日志或私人路径。

## 版本导航

| 版本 | 用途与验证边界 |
|---|---|
| H743_UART7_20Hz / _V2 | 11B 20Hz 链路测试、重挂与空闲诊断 |
| H743_FORM_STATUS_DRYRUN / H743_FORM_STATUS_V2 | A FORM 20Hz / B STATUS 10Hz，CRC及序号联调，无电机动作 |
| H743_MOTOR_SPEED_BENCH | 单车/四轮速度闭环台架，用户确认八轮基础正反转通过 |
| H743_PDOA_DIAG | PDoA JSON、测距与角度诊断 |
| H743_ROLE_HANDOVER_BENCH | 动态角色申请、确认、提交、quiet 联锁，模拟 gate |
| H743_UWB_RESET_GATE_BENCH | PE9 开漏 ST_NRST，台架绿灯/断电切换行为通过 |
| H743_TRACE_FOLLOW_BENCH | 合成轨迹输入，前视算法台架 |
| H743_ENCODER_BENCH / H743_ENCODER_READONLY_BENCH | 累计编码器诊断及只读版本 |
| H743_ODOM_READONLY_BENCH / _V2 | 采样、回绕、符号、距离姿态初标 |
| H743_REAL_TRACE_BENCH | A 实轨迹与 B 回显一致性 |
| H743_TRACE_SHADOW_BENCH | 轨迹缓存和影子速度，不驱动电机 |
| H743_POWERED_ODOM_BENCH | 最新动力里程计台架：仅构建及主机保护测试通过，实物待测 |

## 主要模块
- `Core/Src/main.c`：初始化与循环、角色/链路/里程计状态、各阶段串口指令及诊断，按 NODE_ID=0(A)/1(B) 构建最后期版本。
- `usart.c/.h`、`stm32h7xx_it.c`、`BSP_USART.c`：UART1调试、USART2 PDoA、UART7 双车；中断环形缓冲、错误回调重挂、时序与错误分类统计。
- `formation_wire.h`：帧头、长度、类型、序号、CRC、FORM/STATUS 字段；桥只转发合法实验协议。
- `role_handover.h` 与 `anchor_gate.h`：角色切换状态机、切换授权和物理门控分离，掉线不自动恢复授权；PE9开漏只拉低/释放。
- `motor_speed_bench.h`、`encoder_probe.h`、`odometry_probe.h`：速度闭环台架，四轮累计值读取和回绕，轮径/编码器比例、差速积分。初始 mm/count A=0.122504、B=0.117371，轮距130mm为待标定假设。
- `trace_follow.h` / `path_shadow.h`：轨迹缓存、前视目标、距离误差、异常跳变/横向偏差检测与影子轮速。本阶段影子控制不写电机。
- `power_guard.h`：450ms检查四轮位移；反向<-2mm、低于3mm、过速>60mm或轮差>6mm+35%最大轮位移，归类异常；累计值回绕有主机测试。

## 恢复源码与构建
在仓库工作目录用 PowerShell 运行 `restore-variant.ps1 -Variant H743_POWERED_ODOM_BENCH -Destination <新目录>`（脚本所在路径见下）。脚本从指定历史提交取出基准工程文件及 HAL，再按清单覆盖，拒绝已有目的目录。查看 Core/Inc、Core/Src、Components 下普通文件即可。该脚本不烧录、不运行电机。CubeIDE 导入恢复的独立工程，核对 STM32H743VITx、Cortex-M7、硬浮点、链接脚本，以 `NODE_ID=0` / `NODE_ID=1` 分别构建最后期 A/B。历史版本角色宏以各自 main.c 为准。实际最近一次使用 ARMClang + 本地链接流程，向量/分支/HEX 检查通过；这里未声称用仓库脚本重新完整编译。

在恢复的动力台架 Core/Inc 目录可用 C++ 编译器编译 `tests/power_guard_test.cpp`（加 -I 指向恢复的 Core/Inc），验证纯逻辑。原主机测试通过，不代替实物验证。

## 最新台架安全说明
先电机断开烧录、固定车体，四轮悬空；保持两个基站关闭，ROLE link=1 gate=0 peerGate=0、ODO valid=1 fault=0、POWER running=0 fault=0，不发送 ALIGN/REAL/TRACE。只有本机串口 ARM# 后100ms–10s内 FWD# 才可请求四轮 -40mm/s、2s 测试；窗口故障/超时写零，STOP# 或 ! 请求停机。软件停机不保证 MCU/I2C/驱动故障下电机停止，须独立可立即切断电机电源。B后A逐车测试，不允许本版落地自动行驶。尚未实际动力台架验证。

关联：`docs/07-进度日志/2026-12-31-自动同步.md`、`docs/06-问题日志/021-手推里程计偏差与B车M4不计数.md`。