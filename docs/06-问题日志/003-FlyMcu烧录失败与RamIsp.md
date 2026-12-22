# 003 FlyMcu 烧录失败：开始连接…118 / 写入出错在初始化:random

| 字段 | 内容 |
|---|---|
| 日期 | 2026-12-21~22 |
| 阶段 | 主控烧录 |
| 状态 | 已解决 |
| 涉及文件/硬件 | STM32F103C8T6 最小系统板、USB-TTL、FlyMcu |

## 现象

FlyMcu 点开始编程后停在 `开始连接...118`，或能识别 BootLoader 后提示 `写入出错在初始化:random`；有时直接连不上，用户反馈“突然就烧不进去了”。

## 环境与版本

- 板子按键：**NRST** 和 **BOOT** 两个按钮（没有独立 BOOT0/BOOT1 排针）
- 工具：FlyMcu V0.188，COM 口 115200
- 串口助手 UartAssist 可能同时打开同一个 COM

## 排查过程

1. 关闭串口助手，确认没有程序占用 COM。
2. 检查 FlyMcu 选项：勾选了“使用 RamIsp”，在 C8T6 上 RAM ISP 初始化报错（random 读取失败）。
3. 用板上的 BOOT + NRST 手动进 BootLoader：按住 BOOT → 按一下 NRST → 松开 BOOT。
4. 取消“使用 RamIsp”，保留校验和编程后执行，重新开始编程成功写入 10KB 并运行。

## 根因

- 没有进入正确的系统 BootLoader（未按 BOOT/NRST 时序）。
- “使用 RamIsp”在 C8T6 上不稳定/不支持。
- COM 被串口助手占用或选到了错误端口。

## 解决

- 手动进入 BootLoader：按住 **BOOT**，点按 **NRST**，松开 BOOT，再点开始编程。
- 取消勾选 **使用 RamIsp**；勾选校验、编程后执行。
- 确认 FlyMcu 选的是 USB-TTL 的 COM，且没有其他软件占用。
- 仍失败时可改用 ST-Link（SWD：3.3V/GND/SWDIO/SWCLK）烧录。

## 预防 / 检查清单

- [ ] 没有自动下载电路的小板，不依赖 FlyMcu 的 DTR/RTS 自动复位选项。
- [ ] 烧录前关闭串口助手；先看设备管理器确认 COM。
- [ ] 记住“BOOT+NRST”按键顺序，并把步骤写在 README 中。

## 关联

- 文档：[README](../../README.md) “烧录主控”
- 相关记录：[002 主控调试串口选口与接线](002-主控调试串口选口与接线.md)
