# -*- coding: utf-8 -*-
"""一页版：方案 A（伪编队）与方案 B（真实编队）组会对比。"""
import os
from docx import Document
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

import make_formation_proposals as b

OUT = r"C:\Users\wzx\Documents\deepseek\output\pdoa_car\三车编队方案对比-伪编队vs真实编队.docx"
AMBER = "B45309"
NAVY = "1B3A5F"
GREEN = "1B6E4A"
LIGHT_AMBER = "FFF6E5"
LIGHT_BLUE = "EAF2FB"
LIGHT_GREEN = "EAF5EF"


def custom_box_panel(doc):
    t = doc.add_table(rows=2, cols=2)
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    b.set_table_borders(t, color="D8DEE8", sz=4)
    widths = [8.5, 8.5]
    for i, w in enumerate(widths):
        t.columns[i].width = Cm(w)
    headers = [
        ("方案 A：伪编队（保底）", AMBER),
        ("方案 B：真实编队（最终方向）", NAVY),
    ]
    for i, (text, fill) in enumerate(headers):
        c = t.rows[0].cells[i]
        c.width = Cm(widths[i])
        b.set_cell_margins(c, top=90, bottom=90, left=120, right=120)
        c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        b.shade_cell(c, fill)
        p = c.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_after = Pt(0)
        b.set_run_font(p.add_run(text), size=10, bold=True, color=RGBColor(0xFF, 0xFF, 0xFF))
    b.set_row_no_split(t.rows[0])
    contents = [
        ("三车各自用 PDoA 跟同一个标签，设 1.5 / 3.0 / 4.5 m 目标距离；车与车不通信。", LIGHT_AMBER),
        ("1 台领航 + 2 台从车；三车 H743VIT6，领航加 RK3562+ESP32-C3，从车 ESP32-C3；领航跟人+探路，ESP-NOW 广播路径/状态；从车按槽位跟路径、本地避障、状态回报。", LIGHT_BLUE),
    ]
    for i, (text, fill) in enumerate(contents):
        c = t.rows[1].cells[i]
        c.width = Cm(widths[i])
        b.set_cell_margins(c, top=90, bottom=90, left=120, right=120)
        c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        b.shade_cell(c, fill)
        p = c.paragraphs[0]
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.line_spacing = 1.18
        b.set_run_font(p.add_run(text), size=8.8, color=RGBColor(0x1F, 0x29, 0x37))
    b.set_row_no_split(t.rows[1])
    return t


def dataflow_table(doc):
    t = doc.add_table(rows=2, cols=2)
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    b.set_table_borders(t, color="D8DEE8", sz=4)
    widths = [8.5, 8.5]
    for i, w in enumerate(widths):
        t.columns[i].width = Cm(w)
    vals = [
        ("A：人/标签 → 车1、车2、车3\n（各自追，互不通话）", "B：人/标签 → 领航车（H743+RK3562+ESP32-C3）→ ESP-NOW\n（路径/状态）→ 从车1、从车2（H743+ESP32-C3）", LIGHT_AMBER, LIGHT_BLUE),
    ]
    # single row: use row 0 and remove extra? keep 1 row by deleting second
    t._tbl.remove(t.rows[1]._tr)
    row = t.rows[0]
    for i in range(2):
        c = row.cells[i]
        c.width = Cm(widths[i])
        b.set_cell_margins(c, top=70, bottom=70, left=120, right=120)
        b.shade_cell(c, vals[0][2 + i])
        p = c.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.line_spacing = 1.1
        b.set_run_font(p.add_run(vals[0][i]), size=8.3, color=RGBColor(0x1F, 0x29, 0x37))
    b.set_row_no_split(row)
    return t


def compact_table(doc, headers, rows, widths, font_size=7.3):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    b.set_table_borders(t, color="D8DEE8", sz=4)
    for i, w in enumerate(widths):
        t.columns[i].width = Cm(w)
    for i, h in enumerate(headers):
        c = t.rows[0].cells[i]
        c.width = Cm(widths[i])
        b.set_cell_margins(c, top=40, bottom=40, left=70, right=70)
        c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        b.shade_cell(c, "1B3A5F")
        p = c.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.line_spacing = 1.0
        b.set_run_font(p.add_run(h), size=7.8, bold=True, color=RGBColor(0xFF, 0xFF, 0xFF))
    b.set_row_no_split(t.rows[0])
    for ri, row in enumerate(rows):
        r = t.add_row()
        b.set_row_no_split(r)
        for ci, val in enumerate(row):
            c = r.cells[ci]
            c.width = Cm(widths[ci])
            b.set_cell_margins(c, top=40, bottom=40, left=70, right=70)
            c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
            if ri % 2 == 1:
                b.shade_cell(c, "F4F7FB")
            p = c.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            p.paragraph_format.line_spacing = 1.12
            b.set_run_font(p.add_run(val), size=font_size, bold=(ci == 0), color=RGBColor(0x1F, 0x29, 0x37))
    return t


def decision_box(doc):
    t = doc.add_table(rows=1, cols=1)
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    b.set_table_borders(t, color="9FBFAD", sz=6)
    c = t.rows[0].cells[0]
    c.width = Cm(17.0)
    b.set_cell_margins(c, top=70, bottom=70, left=130, right=130)
    b.shade_cell(c, LIGHT_GREEN)
    c.paragraphs[0].text = ""
    p0 = c.paragraphs[0]
    p0.paragraph_format.space_after = Pt(2)
    p0.paragraph_format.line_spacing = 1.0
    b.set_run_font(p0.add_run("组会怎么选"), size=9.5, bold=True, color=RGBColor(0x1B, 0x5E, 0x43))
    lines = [
        ("节点 ≤ 2 周 / 先出三车队形：", "选 A 保底；同步准备 H743/RK3562/ESP32-C3，预留 B 的安装位与 UART 规划。"),
        ("节点 ≥ 3–5 周 / 要真正编队：", "选 B；按 P0→P5 阶段门推进，第 2 周 ESP-NOW 不通过就回退 A。"),
        ("推荐与拍板：", "B 为最终方向、A 为保底；拍板 4 件事：周期、3 块 H743VIT6 + 1 块 RK3562 + 3 块 ESP32-C3 渠道、领航 2D 雷达借用、三车 H743 平台迁移负责人。"),
    ]
    for lead, text in lines:
        pp = c.add_paragraph()
        pp.paragraph_format.space_after = Pt(1)
        pp.paragraph_format.line_spacing = 1.08
        b.set_run_font(pp.add_run("• " + lead), size=8.1, bold=True, color=RGBColor(0x1F, 0x29, 0x37))
        b.set_run_font(pp.add_run(text), size=8.1, color=RGBColor(0x1F, 0x29, 0x37))
    pp = c.add_paragraph()
    pp.paragraph_format.space_after = Pt(0)
    pp.paragraph_format.space_before = Pt(1)
    pp.paragraph_format.line_spacing = 1.08
    pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    b.set_run_font(pp.add_run("一句话结论：要“三车队形”选 A；要“编队协同”选 B。推荐 B 为最终方向，A 作保底。"), size=8.5, bold=True, color=RGBColor(0x1B, 0x3A, 0x5F))
    b.set_row_no_split(t.rows[0])
    return t


def main():
    doc = Document()
    b.setup_document(doc, "三车编队方案对比")
    sec = doc.sections[0]
    sec.top_margin = Cm(1.4)
    sec.bottom_margin = Cm(1.2)
    sec.header_distance = Cm(0.7)
    sec.footer_distance = Cm(0.6)
    hp = sec.header.paragraphs[0]
    hp.text = ""
    hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    b.set_run_font(hp.add_run("三车编队方案对比 · 组会讨论稿"), size=7.5, color=RGBColor(0x5B, 0x6B, 0x7C))

    # 标题区
    b.p(doc, "三车单纵队编队 · 方案对比", size=8.8, bold=True, color=RGBColor(0x2F, 0x6F, 0xB2), space_after=1, line=1.0)
    title = b.p(doc, "", space_after=1, line=1.0)
    b.set_run_font(title.add_run("伪编队 A  vs  真实编队 B"), size=18, bold=True, color=RGBColor(0x1B, 0x3A, 0x5F))
    b.p(doc, "一页看懂：三车怎么组成纵队、要不要车与车通信、分别要花多少时间和钱", size=8.5, color=RGBColor(0x5B, 0x6B, 0x7C), space_after=5, line=1.0)

    custom_box_panel(doc)
    b.p(doc, "", space_after=2, line=1.0)

    rows = [
        ("车间通信", "无。", "ESP32-C3 + ESP-NOW：领航 20 Hz FORM，从车 10 Hz STATUS，领航按需 CMD；CRC/seq/超时。"),
        ("协同能力", "只有视觉上的纵队；无共享状态、无等待、无掉队回收。", "路径协同、状态互报、避障等待、掉队 REJOIN、急停/超时停车、多车扩展基础。"),
        ("各车配置", "三台同构：C8T6 + F103RCT6 驱动 + 轮毂电机 + 1 套 PDoA + 安全测距/碰撞条/急停；无 ESP32。", "领航：H743VIT6 + RK3562 + F103RCT6 驱动 + PDoA + 2D 雷达（实验室借用）+ ESP32-C3 + 安全件；从车：H743VIT6 + 驱动 + PDoA + 前后测距/碰撞条 + ESP32-C3；从车不配 RK3562/Astra/2D 雷达/4G。"),
        ("引脚/改动", "不需要动引脚：USART2=PDoA、USART1=调试、PB10/PB11=软件 I2C 保持。", "H743：USART2(PA2/PA3)=PDoA；USART1(PA9/PA10)=调试；PB12/PB13=软件 I2C；USART3(PB10/PB11)=领航 2D 雷达；UART4(PA0/PA1)=ESP32-C3；USART6(PC6/PC7)=领航 RK3562。"),
        ("增量成本", "约 0.09–0.11 万元：补 2 套 PDoA（542 元）+ 3 台安全小件/线材（约 350–550 元）；已有件可冲减。", "基础约 0.15–0.17 万元：3 块 H743VIT6 + 领航 RK3562 + 3 块 ESP32-C3 + 补 2 套 PDoA + 安全件 + 电源/线束；采购领航雷达另 +0.04 万元；Astra Pro/4G 可选。"),
        ("开发周期与难度", "约 1–2 周 / 5–9 人日；1–2 人主导 + 测试；难度低（★★☆☆☆）。", "约 3–5 周 / 20–35 人日；需 2–3 人并行（无线、控制、测试）；难度中高（★★★★☆）。"),
        ("优点", "最快出演示、改动最小、风险最低、成本低；可作为阶段数据采集和保底。", "真正编队协同；避障等待/掉队回收；安全边界清晰；三车统一 H743、领航 RK3562、每车 ESP32-C3，从车不复制 RK3562/Astra/雷达/4G，后续易扩展。"),
        ("局限", "不是真编队；无车间通信、等待、掉队回收；评审/结题有风险；多基站同标签需先验证。", "开发量大、周期长；需完成 H743 平台迁移与回归；ESP-NOW 丢包/路径跟踪/多车联调有风险；成本比 A 多约 500–650 元（不含可选雷达/Astra/4G）。"),
        ("适用", "节点 ≤ 2 周、先出三车队形、作为保底/阶段演示。", "节点 ≥ 3–5 周、要真正编队/避障协同/掉队回收/结题评审；推荐作为最终方向。"),
    ]
    compact_table(doc, ["对比维度", "方案 A：伪编队", "方案 B：真实编队"], rows, [2.4, 7.3, 7.3], font_size=7.2)
    b.note(doc, "成本口径：均不含已有 3 台教学底盘、F103RCT6 驱动板、电机/电池及已有 1 套 PDoA；B 基础含 3 块 H743VIT6 + 领航 RK3562 + 3 块 ESP32-C3 + 补 2 套 PDoA + 安全/电源线束，领航 2D 雷达借用；最终以询价为准。详细拆分见长版方案书。", size=7.8)
    decision_box(doc)

    doc.save(OUT)
    print(OUT)


if __name__ == "__main__":
    main()
