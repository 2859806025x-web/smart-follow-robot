# 团队协作与提交规范

## 1. 分支模型

| 分支 | 用途 | 谁能直接提交 |
|---|---|---|
| `main` | 稳定基线，演示/答辩版本；每次发布打 tag | 仅负责人通过 PR 合并 |
| `develop` | 日常集成分支，所有功能先合到这里 | 成员通过 PR 合并 |
| `feat/xxx` | 新功能（如 `feat/esp-now-link`） | 分支作者 |
| `fix/xxx` | 缺陷修复（如 `fix/i2c-recover`） | 分支作者 |
| `docs/xxx` | 文档/方案修改 | 分支作者 |
| `test/xxx` | 测试、标定、数据采集 | 分支作者 |

流程：

1. 从 `develop` 切分支：`git checkout develop && git pull && git checkout -b feat/xxx`。
2. 小步提交，每次提交只做一件事；提交信息用 `feat:` / `fix:` / `docs:` / `test:` / `chore:` 前缀。
3. 本地至少完成：Keil 编译 0 Error、台架（轮子架空）验证、必要时更新文档。
4. 推送分支，开 PR 到 `develop`，写清**改动内容、测试方式、影响范围、截图/串口日志**。
5. 至少 1 名其他成员 Review；涉及电机/安全/引脚改动的 PR 需负责人确认后再合并。
6. 阶段节点（如周会、答辩前）由负责人把 `develop` 合入 `main` 并打 tag，如 `v0.1.0`。

## 2. 提交信息建议

- `feat: 增加跟随目标距离配置`
- `fix: 修复 I2C 失败后总线卡死`
- `docs: 补充 PDoA 绑定保存说明`
- `test: 记录三车纵队 1.5/3.0/4.5m 数据`

不要把编译产物、串口日志大文件、个人路径、密码/密钥提交进仓库。

## 3. 代码修改注意事项

- **引脚和通信口是团队共享约定**：改动 `USER/main.c` 中引脚/宏、`BSP/Usart1/usart.c` 调试口、`BSP/motor_model/*`（I2C 引脚/地址）必须同步更新 `docs/05-软件与联调/硬件架构与接线.md`，并在 PR 中说明。
- **PDoA 基站配置**：主控固件默认 `PDOA_AT_INIT=0`，不要在代码里随意加 `AT+USER_CMD` 等命令；基站配置变更请在文档记录。
- **方向与安全**：改 `FOLLOW_X_SIGN`、PWM 符号、速度/加速度限幅后，必须架空轮子复测，再低速落地。
- **驱动板固件**：`firmware/driver-board/FourWay_Motor_STM32.hex` 和 `firmware/pdoa/*.hex` 是参考/恢复文件，刷写前确认型号和版本，不要覆盖正在使用的配置。
- **文档**：方案类文档改动后请同步导出 PDF 放入同目录；生成脚本在 `tools/docs-build/`。

## 4. 任务与 Issue

- 新需求/bug 先开 Issue（模板见 `.github/ISSUE_TEMPLATE/`），PR 描述里关联 `Closes #编号`。
- 遇到并解决的踩坑问题，在 `docs/06-问题日志/` 新建记录（用 `模板.md`）并更新该目录 `README.md` 索引，便于全组复用。
- 组会前在 `docs/05-软件与联调/项目路线与分工.md` 更新进度和阻塞项。
- 每次合并前确认没有把 `OBJ/`、`Listings/`、`*.uvguix.*`、`*.uvoptx` 加入暂存区。

## 5. 远端仓库初始化（管理员一次性操作）

在 GitHub 或 Gitee 创建**空仓库**（不要初始化 README），然后在本仓库执行：

```powershell
git remote add origin <仓库地址>
git push -u origin main
git push -u origin develop
```

把 5 位成员添加为 Collaborator；如平台支持分支保护，保护 `main`：禁止直接 push，要求 PR + 1 个 approval。

## 6. 建议分工

| 方向 | 主要职责 | 建议人员 |
|---|---|---|
| 项目负责人/总体 | 进度、评审、合入 `main`、对外汇报 | 吴志雄 |
| 结构与人机 | 车架、载货平台、围栏、面板、锁扣、减震 | 待组内确认 |
| 电气与能源 | 电池/BMS、电源分配、线束、急停、驱动板接线 | 待组内确认 |
| 感知与算法 | PDoA、编队/路径、ESP-NOW、后续视觉 | 待组内确认 |
| 软件与云端 | 主控状态机、调试工具、APP/上位机/云端 | 待组内确认 |
| 测试与文档 | 台架/地面测试、数据记录、方案书与验收材料 | 待组内确认 |

> 人员分工以申报书和最近一次组会记录为准，确定后请更新本表。
