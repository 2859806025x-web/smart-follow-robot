# 011 PowerShell 改中文文件导致编码损坏 / Three.js 拆解页发白

| 字段 | 内容 |
|---|---|
| 日期 | 2026-11-21 |
| 阶段 | 三维拆解页/可视化文档（历史交付经验） |
| 状态 | 已解决 |
| 涉及文件/硬件 | Three.js 拆解页 `app.js`、HTML/JS 资源；本仓库只保留经验记录 |

## 现象

1. 用 PowerShell `Get-Content -Raw` + `Set-Content` 修改含中文的 `app.js` 后，文件中 200 多个汉字变成乱码 `?`，不再合法 UTF-8；`read` 工具报 invalid UTF-8。
2. Three.js 页面整机材质发白，颜色失真；headless 浏览器截图抓不到或一直不结束。

## 环境与版本

- Windows PowerShell / Python / Three.js r128
- 三维拆解页交付物在之前的资料总汇/拆解包，不在本仓库

## 排查过程

1. 先怀疑灯光过亮、环境贴图、配色——都排除后，发现材质 `metalness` 过高（sheet 0.62、alu 0.92），水平面大面积镜面反射导致整机发白；把 sheet 降到 0.10~0.18、roughness 0.58，alu 0.38~0.55 后正常。
2. Three.js r128 颜色空间：`new THREE.Color(c)` 需 `convertSRGBToLinear()`，否则颜色偏亮。
3. 截图：Chrome headless 参数不要加 `--virtual-time-budget`（页面 rAF 永不结束），用 `--screenshot` + `--timeout`；加 `?noboot` 关闭启动遮罩。
4. 编码：PowerShell 5 写回默认编码/中文转换会破坏 UTF-8；改用 edit/write 工具或 Python 显式 `encoding="utf-8"`。

## 根因

- 未指定 UTF-8 的脚本写回导致多字节字符损坏。
- 材质金属度过高 + 强方向光产生整面镜面反射；r128 颜色未转换线性空间。

## 解决

- 中文源码统一 UTF-8；修改前先确认工具编码，改后用 `node --check`/读取工具校验。
- 材质按上述金属度/粗糙度调整，颜色 `convertSRGBToLinear()`。
- headless 截图去掉 `--virtual-time-budget`，加超时。

## 预防 / 检查清单

- [ ] 不用 PowerShell 的默认文本重定向编辑中文/源码文件。
- [ ] 可视化改动后至少看深色/浅色、整机/拆解/选中几个状态截图。
- [ ] 中文文件进入 Git 前确认 `git diff` 显示正常中文。

## 关联

- 本仓库文档生成工具：`tools/docs-build/`
- 相关记录：[010 Word 文档损坏与分页排版](010-Word文档损坏与分页排版.md)
