# 006 Keil AC6 编译兼容与 times 未定义

| 字段 | 内容 |
|---|---|
| 日期 | 2026-12-21 |
| 阶段 | Keil 工程编译 |
| 状态 | 已解决 |
| 涉及文件/硬件 | `firmware/c8t6-main/BSP/Usart1/usart.c`、`USER/main.c`、`CMSIS/core_cm3.c` |

## 现象

用户切换/更新 Keil 到 **ARMCLANG V6.19（AC6）** 后编译报错：
- `usart.c`: `#pragma import(__use_no_semihosting)` 不被支持；`struct __FILE` 重定义；
- `core_cm3.c`：`naked function` 相关报错；
另有新建测试工程时链接报 `Undefined symbol times`。

## 环境与版本

- Keil MDK 5，ARMCC5 / ARMCLANG6 两种编译器都遇到过
- 工程：``USER/USART.uvprojx``，需勾选 **Use MicroLIB**

## 排查过程

1. 对比原始 `CarMove_USART` 工程和当前工程的 uvprojx，发现两边编译器设置不同（一边 AC5、一边 AC6）。
2. 查到 `usart.c` 使用 AC5 的 `#pragma import` 和 `struct __FILE` 定义，在 AC6 不兼容；将其按编译器宏做条件编译/改用 MicroLIB 兼容写法。
3. `core_cm3.c` 使用旧 GCC 分支的 naked 函数实现，AC6 也会报错；统一确认工程使用兼容版本或切换到 AC5。
4. `times` 用于 TIM3 10 ms 计数；`bsp_timer.c` 里声明了 `extern volatile uint8_t times`，但新建的测试工程 main.c 没定义；补上 `volatile uint8_t times = 0;` 解决。

## 根因

- AC5 与 AC6 的内建语法/库不同；旧 CMSIS 内核文件未针对 AC6 适配。
- 节拍变量 `times` 的定义放在 main.c，复制工程时漏带。

## 解决

- 当前仓库 `firmware/c8t6-main` 已包含兼容处理，并确认 AC5/AC6 均能编译；如仍报旧错，检查是否打开了旧副本。
- 确认 Keil 选项：Target → Code Generation 勾选 Use MicroLIB；编译器与工程配置一致。
- `main.c` 保留 `volatile uint8_t times = 0;`。

## 预防 / 检查清单

- [ ] 拉取仓库后先编译一次基线；不要直接复制旧工程覆盖。
- [ ] 提交代码时记录 Keil/编译器版本；AC6 专属问题在 PR 说明。
- [ ] 不要提交 `OBJ/`、`Listings/`、`*.uvoptx`、`*.uvguix.*` 等本地产物。

## 关联

- 文档：[固件说明](../05-软件与联调/固件说明.md)、[README](../../README.md)
