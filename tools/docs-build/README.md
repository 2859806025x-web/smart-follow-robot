# tools/docs-build · 文档生成脚本

用于生成编队方案书和单页对比文档，依赖 `python-docx`（以及生成 PDF 时使用 Office/Word 导出）。

## 脚本

| 脚本 | 输出 | 说明 |
|---|---|---|
| `make_formation_proposals.py` | `方案A-伪编队-阶段性选择方案书.docx`、`方案B-真实编队-阶段性选择方案书.docx` | 三车编队方案 A/B 长版方案书（生成后可用 Word 导出 PDF） |
| `make_comparison_sheet.py` | `三车编队方案对比-伪编队vs真实编队.docx` | 单页 A/B 对比（双色卡片 + 对比表 + 组会选择建议） |

> 请用 Python 3.9+ 与已安装 `python-docx` 的环境运行；生成文件后不要覆盖别人正在审阅的版本，按分支流程提交 PR。

## 使用

```powershell
# 在仓库根目录
python tools/docs-build/make_formation_proposals.py
python tools/docs-build/make_comparison_sheet.py
```

生成文档一般保存在脚本所在目录或当前输出目录（以脚本内 `OUT` 路径为准）；导出 PDF 后一并放到 `docs/03-编队与协同/` 并提交。

## 约定

- 只改样式/文案/模板时改脚本，不要手工改二进制 docx/pdf 后再覆盖脚本。
- 文档中的成本、周期、人员数据为阶段性估算，更新时同步修改脚本内的常量与表格文字。
