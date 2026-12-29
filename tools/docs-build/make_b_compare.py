# -*- coding: utf-8 -*-
import os
from docx import Document
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

OUT = r"C:\Users\wzx\Documents\deepseek\output\pdoa_car\方案B-vs-B2.0-对比.docx"

NAVY = RGBColor(0x1B, 0x3A, 0x5F)
INK = RGBColor(0x1B, 0x2A, 0x41)
MUT = RGBColor(0x55, 0x65, 0x76)
ACC = RGBColor(0x2F, 0x6F, 0xB2)
GREEN = RGBColor(0x1E, 0x7A, 0x4C)
AMBER = RGBColor(0x9A, 0x5B, 0x00)


def set_run_font(run, size=10.5, bold=False, color=INK, name="微软雅黑"):
    run.font.name = name
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), name)
    run.font.size = Pt(size)
    run.bold = bold
    run.font.color.rgb = color


def para(doc, text="", size=10.5, bold=False, color=INK, align=None, before=0, after=4, line=1.25):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(before)
    p.paragraph_format.space_after = Pt(after)
    p.paragraph_format.line_spacing = line
    if align is not None:
        p.alignment = align
    if text:
        r = p.add_run(text)
        set_run_font(r, size, bold, color)
    return p


def rich(doc, parts, size=10, before=0, after=3, line=1.25):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(before)
    p.paragraph_format.space_after = Pt(after)
    p.paragraph_format.line_spacing = line
    for text, bold, color in parts:
        r = p.add_run(text)
        set_run_font(r, size, bold, color)
    return p


def shade(cell, hex_color):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:fill"), hex_color)
    tcPr.append(shd)


def cell_margins(table, top=70, bottom=70, left=100, right=100):
    tblPr = table._tbl.tblPr
    mar = OxmlElement("w:tblCellMar")
    for k, v in (("top", top), ("left", left), ("bottom", bottom), ("right", right)):
        el = OxmlElement("w:" + k)
        el.set(qn("w:w"), str(v))
        el.set(qn("w:type"), "dxa")
        mar.append(el)
    tblPr.append(mar)


def set_col_width(cell, width_cm):
    cell.width = Cm(width_cm)
    tcPr = cell._tc.get_or_add_tcPr()
    tcW = tcPr.find(qn("w:tcW"))
    if tcW is None:
        tcW = OxmlElement("w:tcW")
        tcPr.append(tcW)
    tcW.set(qn("w:w"), str(int(width_cm * 567)))
    tcW.set(qn("w:type"), "dxa")


def borders(table, color="C9D4E2", size="4"):
    tblPr = table._tbl.tblPr
    tblBorders = OxmlElement("w:tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        el = OxmlElement("w:" + edge)
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), size)
        el.set(qn("w:space"), "0")
        el.set(qn("w:color"), color)
        tblBorders.append(el)
    tblPr.append(tblBorders)


def table(doc, headers, rows, widths, size=9, hsize=9):
    t = doc.add_table(rows=1, cols=len(headers))
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    borders(t)
    cell_margins(t)
    hdr = t.rows[0].cells
    for i, h in enumerate(headers):
        set_col_width(hdr[i], widths[i])
        shade(hdr[i], "1B3A5F")
        p = hdr[i].paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_after = Pt(0)
        r = p.add_run(h)
        set_run_font(r, hsize, True, RGBColor(0xFF, 0xFF, 0xFF))
    # header row repeats on page break; rows do not split
    trPr = t.rows[0]._tr.get_or_add_trPr()
    th = OxmlElement("w:tblHeader")
    th.set(qn("w:val"), "true")
    trPr.append(th)
    trPr = t.rows[0]._tr.get_or_add_trPr()
    cs = OxmlElement("w:cantSplit")
    trPr.append(cs)
    for ridx, row in enumerate(rows):
        cells = t.add_row().cells
        for i, val in enumerate(row):
            set_col_width(cells[i], widths[i])
            shade(cells[i], "F7F9FC" if ridx % 2 == 0 else "FFFFFF")
            p = cells[i].paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            p.paragraph_format.line_spacing = 1.1
            if i == 0:
                r = p.add_run(val)
                set_run_font(r, size, True, NAVY)
            else:
                r = p.add_run(val)
                set_run_font(r, size, False, INK)
        trPr = t.rows[-1]._tr.get_or_add_trPr()
        cs = OxmlElement("w:cantSplit")
        trPr.append(cs)
    return t


def heading(doc, num, text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(7)
    p.paragraph_format.space_after = Pt(3)
    r = p.add_run(f"{num}  {text}")
    set_run_font(r, 12, True, NAVY)
    # bottom border on paragraph
    pPr = p._p.get_or_add_pPr()
    pbdr = OxmlElement("w:pBdr")
    bottom = OxmlElement("w:bottom")
    bottom.set(qn("w:val"), "single")
    bottom.set(qn("w:sz"), "10")
    bottom.set(qn("w:space"), "3")
    bottom.set(qn("w:color"), "2F6FB2")
    pbdr.append(bottom)
    pPr.append(pbdr)
    return p


def bullet(doc, parts, size=9.0):
    p = doc.add_paragraph(style=None)
    p.paragraph_format.left_indent = Cm(0.55)
    p.paragraph_format.first_line_indent = Cm(-0.35)
    p.paragraph_format.space_before = Pt(1)
    p.paragraph_format.space_after = Pt(1)
    p.paragraph_format.line_spacing = 1.2
    r = p.add_run("• ")
    set_run_font(r, size, True, ACC)
    for text, bold, color in parts:
        r = p.add_run(text)
        set_run_font(r, size, bold, color)
    return p


doc = Document()
sec = doc.sections[0]
sec.page_width = Cm(21.0)
sec.page_height = Cm(29.7)
sec.top_margin = Cm(1.2)
sec.bottom_margin = Cm(1.0)
sec.left_margin = Cm(1.4)
sec.right_margin = Cm(1.4)

# footer
footer = sec.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = footer.add_run("智能跟随搬运机器人 · 方案 B / B 2.0 对比 · 2026-12-24")
set_run_font(r, 8, False, MUT)

# title
p = para(doc, "方案 B（V0.2）  vs  方案 B 2.0", 22, True, NAVY, after=2)
p = para(doc, "从“三车编队跟随”到“可拆分、可组队的跟随搬运机器人车队”", 10.5, False, MUT, after=8)

# summary banner table
bt = doc.add_table(rows=1, cols=2)
bt.alignment = WD_TABLE_ALIGNMENT.CENTER
bt.autofit = False
cell_margins(bt, 90, 90, 130, 130)
for i, (title, body, col) in enumerate([
    ("方案 B（V0.2，当前基线）", "专注领航—跟随编队：领航车 PDOA 跟人 + 2D 雷达探路，从车按 ESP-NOW 路径跟随；从车不配 RK3562/Astra/2D 雷达。", "F4F7FB"),
    ("方案 B 2.0（本次讨论目标）", "在 B 基础上增加单车独立、多车并行、动态组队/解队；从车配 H743+2D 雷达，领航车加 RK3562/Astra，并纳入 APP 三层架构。", "F1F8F4"),
]):
    set_col_width(bt.rows[0].cells[i], 8.7)
    shade(bt.rows[0].cells[i], col)
    p = bt.rows[0].cells[i].paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    r = p.add_run(title + "\n")
    set_run_font(r, 10, True, NAVY if i == 0 else GREEN)
    r2 = p.add_run(body)
    set_run_font(r2, 9, False, INK)

para(doc, "口径：增量成本不含已有 3 台教学底盘、电机、F103RCT6 驱动板、电池、已有 1 套 PDOA；领航 2D 雷达假设借用 1 台；B 2.0 的领航 Astra 若未购另计约 186 元。", 8.5, False, MUT, before=4, after=4)

heading(doc, "1", "一页对比")
rows = [
    ("产品定位", "领航—跟随编队方案；从车是“被拖带的跟随搬运车”，主要价值是多载重。", "可拆分、可组队的搬运车队；支持“跟随 + 编队 + 独立取货”，单车也能独立创造价值。"),
    ("运行模式", "领航车 PDOA 跟人 + 2D 雷达探路；从车按领航路径与槽位跟随；从车无独立任务。", "单车独立任务、多车独立并行、领航—跟随编队、动态组队/解队四种模式。"),
    ("领航车配置", "H743VIT6 + RK3562 + PDOA 基站 + 2D 雷达（借用）+ 安全件 + ESP32-C3；Astra/4G 未配置。", "H743VIT6 + RK3562 + PDOA 基站 + 2D 雷达 + Astra Pro（推荐）+ 安全件 + ESP32-C3；4G 可选。"),
    ("从车配置", "H743VIT6 + PDOA 基站（编队修正）+ 安全件 + ESP32-C3；不配 RK3562、Astra、2D 雷达、4G。", "H743VIT6 + PDOA 基站预留 + 2D 雷达 + 安全件 + ESP32-C3；暂不配 RK3562/Astra/4G。"),
    ("感知能力", "领航：PDOA + 2D 雷达 + 安全测距；从车：PDOA + 前/后 ToF/超声 + 碰撞条。", "领航增加 Astra Pro（0.3~3m 近场）；从车增加 2D 雷达独立导航；视觉只装领航车。"),
    ("软件与通信", "H743 实时控制、ESP-NOW 编队 FORM/STATUS/CMD、领航 RK3562 预留；无 APP 方案。", "沿用 ESP-NOW 编队通信；增加从车 2D 导航/固定站点取货、任务调度接口；纳入 PC/移动端/后端三层 APP 规划。"),
    ("APP / PC", "未纳入本轮方案；后续再补。", "第 1 周冻结协议与 MQTT topic，用模拟器启动；PC 是车队调度中心，移动端是现场操作终端；MVP 约 55~80 人日。"),
    ("增量成本", "约 1,244~1,494 元（3×H743 + 领航 RK3562 + 3×ESP32-C3 + 补 2 个 PDOA 基站 + 安全件/电源线束）。", "均衡版约 2,044~2,294 元（+ 2 台 2D 雷达约 800 元）；领航 Astra 未购另加约 186 元；含 Astra 约 2,230~2,480 元。"),
    ("开发周期 / 人力", "约 3~5 周 / 20~35 人日；聚焦编队通信、路径跟踪、多车联调。", "嵌入式/导航约 4~6 周 / 25~40 人日；APP MVP 约 55~80 人日，可与硬件并行，2 人约 4~6 周。"),
    ("主要风险", "从车价值偏弱；产品被做窄；没有 APP/调度层，演示说服力有限。", "工作量和复杂度明显增加；H743 平台迁移、从车 2D 导航、APP 范围控制是三大风险。"),
    ("适用场景", "时间紧、只需展示三车编队外观/编队跟随；作为保底方案。", "需要从车独立取货、多车并行、动态调度、现场 APP 操作的仓库/车间/后仓。"),
    ("建议", "保留为保底基线；不扩散范围，先把编队链路跑通。", "作为最终方向：先用 B 跑通编队，同时并行开发 B 2.0 的从车导航与 APP MVP；组会确认后正式升级文档。"),
]
table(doc, ["对比维度", "方案 B（V0.2）", "方案 B 2.0（讨论目标）"], rows, [2.4, 7.0, 8.0], size=7.9, hsize=8.1)

heading(doc, "2", "B 2.0 新增了什么")
bullet(doc, [("从车从“只会跟”变成“能独立干活”：", True, NAVY), ("增加 H743 + 2D 雷达，可建图/定位到固定站点/货位，参与独立任务或多车并行；2D 雷达预算约 +800 元（补 2 台，领航借 1 台）。", False, INK)])
bullet(doc, [("领航车增加近场视觉：", True, NAVY), ("Astra Pro 只装领航车，深度约 0.3~3m，用于站点二维码/AprilTag 精对接、低矮/悬出障碍、装货状态、人员辅助确认和远程画面；不承担 7m 深度或全场视觉 SLAM。", False, INK)])
bullet(doc, [("从“硬件方案”补成“产品方案”：", True, NAVY), ("加入单车独立、多车并行、动态组队/解队三种运行模式，并给出 PC/移动端/后端的 APP 三层架构与开发节点，避免从车成为编队附庸。", False, INK)])
bullet(doc, [("PDOA 仍是领航跟人：", True, NAVY), ("编队关键路径仍是领航单基站 PDOA 跟人 + ESP-NOW 路径跟随；“三基站一标签”只做 1~2 天可选试验，不进关键路径。", False, INK)])

heading(doc, "3", "成本口径与可选档位")
cost_rows = [
    ("B（V0.2）基础", "3×H743 + 领航 1×RK3562 + 3×ESP32-C3 + 补 2 个 PDOA 基站 + 安全件/电源线束", "1,244~1,494 元"),
    ("B 2.0 均衡版（推荐先做）", "B 基础 + 补 2 台 2D 雷达（领航借 1 台）", "2,044~2,294 元"),
    ("+ 领航 Astra Pro", "深度相机 1 台（若未购买/不可借用）", "约 +186 元 → 2,230~2,480 元"),
    ("+ 电源升级", "每车 48V→12V/5V DC-DC、保险、反接保护余量", "另留 60~150 元"),
    ("B 2.0 软件复用版", "从车改为 C8T6 + RK3562 + 2D 雷达（保留领航 H743+RK3562）", "约 2,275~2,525 元"),
    ("B 2.0 全高配", "3×RK3562 + 3×Astra + 3×雷达（领航 Astra 另计）", "约 2.8~3.1k 元"),
]
table(doc, ["配置档位", "内容", "估算增量成本"], cost_rows, [3.4, 9.2, 4.8], size=7.9, hsize=8.1)
para(doc, "说明：PDOA 只补 2 个双天线基站、复用现有标签（2×135.5≈271 元估算）；若商家只能整卖，需额外 +271 元。若领航雷达也要采购，再 +约 400 元。", 8.5, False, MUT, before=3, after=3)

heading(doc, "4", "建议决策与推进方式")
bullet(doc, [("若节点 ≤2 周、只需要“三车编队”演示：", True, NAVY), ("选 B V0.2 保底；同时同步采购/预算 H743、RK3562、ESP32-C3，预留从车雷达/电源安装位。", False, INK)])
bullet(doc, [("若目标包含“从车独立取货、多车并行、APP 调度”：", True, NAVY), ("选 B 2.0 方向；按“先编队基线、并行从车导航与 APP MVP、再动态组队”的阶段门推进。", False, INK)])
bullet(doc, [("推荐做法：", True, GREEN), ("B V0.2 作为工程保底不推翻；B 2.0 作为产品方向并行推进。先做 3 件事——确认从车方案（H743+2D 雷达 vs C8T6+RK3562）、确认 RK3562 2GB/16GB 还是 4GB/32GB、确认 PDOA 基站是否单卖；第 1 周冻结设备协议/MQTT topic，避免 APP 拖到硬件之后。", False, INK)])
bullet(doc, [("组会需要拍板：", True, AMBER), ("是否正式把方案 B 升级为 2.0；从车是否配 2D 雷达；领航 Astra 采购/借用；APP 是否立即启动及首选形态（Android APK/Flutter/小程序）。", False, INK)])



# footer page numbers of sorts not necessary
os.makedirs(os.path.dirname(OUT), exist_ok=True)
doc.save(OUT)
print("saved", OUT)
