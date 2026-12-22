# 010 Word 文档损坏与分页/图片排版

| 字段 | 内容 |
|---|---|
| 日期 | 2026-11-20~24 |
| 阶段 | 申请书/方案册/汇报文档整理 |
| 状态 | 已解决 |
| 涉及文件/硬件 | `智能跟随机器人项目申报书.docx`、技术框图图册、方案书 |

## 现象

1. 修改后的申请书 Word/LibreOffice 提示“文件可能已经损坏”，无法正常打开。
2. 生成图册/方案书导出 PDF 时出现整页空白、表格行溢出下一页、图与图注被拆到两页。
3. python-docx 插入某张 JPEG 时报 `docx.image.exceptions.UnrecognizedImageError`。

## 环境与版本

- Windows + Word/LibreOffice/WPS；python-docx 1.2.0 + Pillow 12.3
- 文档多为 WPS 生成的 `.docx` 再被脚本修改

## 排查过程

1. 对 docx 的 `body` 分块测试，定位损坏不是正文大表，而是封面分节 `w:sectPr` 中 header/footer 的 `r:id` 引用。
2. 查看 `word/_rels/document.xml.rels`：`rId3/rId5` 不存在，`rId4` 指向 theme → Word 判定文件损坏；替换为真实 header/footer 的关系 ID 后恢复正常。
3. 分页空白：原先用“空段落 + `add_break(WD_BREAK.PAGE)`”，空段落自身放不下时会产生整页空白；改用首个段落 `paragraph_format.page_break_before = True`。
4. 图与说明被拆页：合并成一个段落并减小图片宽度；表格通过缩小字号/单元格边距控制在一页内。
5. JPEG 无法识别：用 Pillow 转成 PNG 再插入。

## 根因

- WPS/脚本编辑后关系 ID 与实际 rels 不一致。
- 分页方式不当 + 表格/图片尺寸超出页面高度。
- python-docx 对部分 JPEG 编码识别失败。

## 解决

- 修复 `sectPr` 里的 `r:id`（对应真实 rel）；
- 用 `page_break_before` 做分页；
- 控制表格字号/边距、图片宽度，合并图与说明段；
- 图片先转 PNG；
- 保存前备份原文件（`.bak.docx`），修改后实际用 Word/PDF 打开校验。

## 预防 / 检查清单

- [ ] 自动生成/修改 Office 文档后，必须用 Word 打开并导出 PDF 目检页数。
- [ ] 不要在 Word 里手动改完又用脚本覆盖，先备份。
- [ ] 文档关系 ID/分节符改动后检查 `[Content_Types].xml` 与 rels。
- [ ] 保留生成脚本（`tools/docs-build/`），可重现文档。

## 关联

- 工具：`tools/docs-build/`
- 文档：`docs/01-立项与汇报/`、`docs/03-编队与协同/`
