# firmware/releases · 发布记录

只存放在 Keil 中实际编译生成、经过台架/地面测试的 hex；构建目录不入库。

| 版本/目录 | 文件 | 适用 | 说明 |
|---|---|---|---|
| `v0.1.0/` | `USART_pdoa_pwm_faster.hex` | C8T6 主控 + PDoA 基线底盘 | 单车跟随演示基线；目标 150 cm、最大 165 mm/s、PWM 控制、丢帧 500 ms 停车 |
| `experimental/` | `USART_pdoa_v2_safe_remote.hex` | C8T6 主控（实验） | 默认待机、状态机、串口命令/软急停；非演示基线 |

## 哈希校验（sha256）

- `v0.1.0/USART_pdoa_pwm_faster.hex`：前缀 `8f18e880ec7a51ff`（与 `keil_follow_pwmctrl/OBJ/USART.hex` 一致）
- `experimental/USART_pdoa_v2_safe_remote.hex`：发布前请在提交 PR/Issue 时补全完整 sha256 与测试记录。

## 发布约定

1. 修改源码后在 Keil 重新编译 `OBJ/USART.hex`。
2. 按 `CONTRIBUTING.md` 流程评审通过。
3. 复制为 `releases/vX.Y.Z/` 下固定名称的 hex 并更新本表。
4. 在 `CHANGELOG.md` 记录版本与变更；在 `firmware/c8t6-main/` 中 tag 发布点。
