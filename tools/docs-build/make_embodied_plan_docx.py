# -*- coding: utf-8 -*-
"""Generate the embodied-AI learning & implementation plan DOCX from Markdown."""
import io
import re
from pathlib import Path

from docx import Document

from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

BASE = Path(r"C:\Users\wzx\Documents\deepseek\output\pdoa_car")
SRC = BASE / "具身智能视觉搬运车队-学习与实施计划书-V1.0.md"
OUT = BASE / "具身智能视觉搬运车队-学习与实施计划书-V1.0.docx"

NAVY = RGBColor(0x1B, 0x3A, 0x5F)
INK = RGBColor(0x22, 0x2B, 0x36)
MUT = RGBColor(0x5A, 0x67, 0x78)
ACC = RGBColor(0x2F, 0x6F, 0xB2)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)


def east(run, font="微软雅黑"):
    run.font.name = font
    rpr = run._element.get_or_add_rPr()
    rf = rpr.find(qn("w:rFonts"))
    if rf is None:
        rf = OxmlElement("w:rFonts")
        rpr.append(rf)
    rf.set(qn("w:ascii"), font)
    rf.set(qn("w:hAnsi"), font)
    rf.set(qn("w:eastAsia"), font)
    rf.set(qn("w:cs"), font)


def shade_par(p, fill):
    ppr = p._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    ppr.append(shd)


def border_par(p, color="2F6FB2", sz="18"):
    ppr = p._p.get_or_add_pPr()
    pbdr = OxmlElement("w:pBdr")
    left = OxmlElement("w:left")
    left.set(qn("w:val"), "single")
    left.set(qn("w:sz"), sz)
    left.set(qn("w:space"), "8")
    left.set(qn("w:color"), color)
    pbdr.append(left)
    ppr.append(pbdr)


def add_rich(p, text, size=9.5, color=INK, bold=False, italic=False):
    """Add text with **bold** segments."""
    parts = re.split(r"(\*\*.*?\*\*)", text)
    for part in parts:
        if not part:
            continue
        b = bold
        t = part
        if part.startswith("**") and part.endswith("**") and len(part) > 4:
            t = part[2:-2]
            b = True
        r = p.add_run(t)
        r.font.size = Pt(size)
        r.font.color.rgb = color
        r.font.bold = b
        r.font.italic = italic
        east(r)
    return p


def para(doc, text="", size=9.5, color=INK, bold=False, before=0, after=3,
         line=1.32, align=None, keep=False, indent=None):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    pf.line_spacing = line
    pf.keep_with_next = keep
    if align is not None:
        p.alignment = align
    if indent is not None:
        pf.left_indent = Cm(indent)
    if text:
        add_rich(p, text, size=size, color=color, bold=bold)
    return p


def set_cell_shading(cell, fill):
    tcpr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    tcpr.append(shd)


def set_cell_margins(table, top=45, bottom=45, left=80, right=80):
    tblpr = table._tbl.tblPr
    mar = OxmlElement("w:tblCellMar")
    for name, val in (("top", top), ("left", left), ("bottom", bottom), ("right", right)):
        e = OxmlElement(f"w:{name}")
        e.set(qn("w:w"), str(val))
        e.set(qn("w:type"), "dxa")
        mar.append(e)
    tblpr.append(mar)


def set_repeat_header(row):
    trpr = row._tr.get_or_add_trPr()
    h = OxmlElement("w:tblHeader")
    h.set(qn("w:val"), "true")
    trpr.append(h)


def set_cant_split(row):
    trpr = row._tr.get_or_add_trPr()
    c = OxmlElement("w:cantSplit")
    c.set(qn("w:val"), "true")
    trpr.append(c)


def add_cell_text(cell, text, size=8.0, color=INK, bold=False):
    cell.text = ""
    p = cell.paragraphs[0]
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.12
    add_rich(p, text, size=size, color=color, bold=bold)


def col_widths(ncols):
    total = 17.2
    presets = {
        2: [4.4, 12.8],
        3: [3.4, 6.9, 6.9],
        4: [2.1, 5.6, 5.1, 4.4],
        5: [1.7, 5.0, 4.2, 3.4, 2.9],
        6: [1.5, 2.9, 2.9, 2.9, 3.3, 3.7],
    }
    if ncols in presets:
        return presets[ncols]
    return [total / ncols] * ncols


def add_table(doc, rows):
    ncols = len(rows[0])
    table = doc.add_table(rows=len(rows), cols=ncols)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False
    table.style = "Table Grid"
    set_cell_margins(table)
    widths = col_widths(ncols)
    for ri, row in enumerate(rows):
        tr = table.rows[ri]
        set_cant_split(tr)
        if ri == 0:
            set_repeat_header(tr)
        for ci in range(ncols):
            cell = tr.cells[ci]
            cell.width = Cm(widths[ci])
            text = row[ci] if ci < len(row) else ""
            if ri == 0:
                set_cell_shading(cell, "1B3A5F")
                add_cell_text(cell, text, size=8.1, color=WHITE, bold=True)
            else:
                if ri % 2 == 0:
                    set_cell_shading(cell, "F3F7FB")
                else:
                    set_cell_shading(cell, "FFFFFF")
                add_cell_text(cell, text, size=8.0, color=INK, bold=(ci == 0))
    # spacing after table
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.line_spacing = 1.0
    return table


def table_row(line):
    s = line.strip()
    if s.startswith("|"):
        s = s[1:]
    if s.endswith("|"):
        s = s[:-1]
    return [c.strip() for c in s.split("|")]


def is_table_sep(line):
    return bool(re.match(r"^\|?\s*[-: ]+\|", line.strip()))


def add_page_number_footer(section):
    footer = section.footer
    p = footer.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run("智能跟随搬运机器人 · 端侧具身智能学习与实施计划书 V1.0　|　第 ")
    r.font.size = Pt(7.5)
    r.font.color.rgb = MUT
    east(r)
    fld = OxmlElement("w:fldSimple")
    fld.set(qn("w:instr"), "PAGE")
    rr = OxmlElement("w:r")
    rpr = OxmlElement("w:rPr")
    sz = OxmlElement("w:sz"); sz.set(qn("w:val"), "15"); rpr.append(sz)
    col = OxmlElement("w:color"); col.set(qn("w:val"), "5A6778"); rpr.append(col)
    rr.append(rpr)
    t = OxmlElement("w:t"); t.text = "1"; rr.append(t)
    fld.append(rr)
    p._p.append(fld)
    r2 = p.add_run(" 页")
    r2.font.size = Pt(7.5)
    r2.font.color.rgb = MUT
    east(r2)


def build():
    lines = SRC.read_text(encoding="utf-8").splitlines()
    doc = Document()
    sec = doc.sections[0]
    sec.page_width = Cm(21.0)
    sec.page_height = Cm(29.7)
    sec.top_margin = Cm(1.7)
    sec.bottom_margin = Cm(1.5)
    sec.left_margin = Cm(1.8)
    sec.right_margin = Cm(1.8)
    sec.header_distance = Cm(0.8)
    sec.footer_distance = Cm(0.8)
    add_page_number_footer(sec)

    # Normal style
    st = doc.styles["Normal"]
    st.font.name = "微软雅黑"
    st.font.size = Pt(9.5)
    st.element.rPr.rFonts.set(qn("w:eastAsia"), "微软雅黑")

    # Cover
    para(doc, "智能跟随搬运机器人 · 具身智能升级", size=10, color=ACC, bold=True, before=22, after=6)
    para(doc, "端侧具身智能视觉系统", size=26, color=NAVY, bold=True, before=10, after=2, line=1.1)
    para(doc, "学习与实施计划书", size=24, color=NAVY, bold=True, before=0, after=10, line=1.1)
    para(doc, "从 PDOA/2D 雷达跟随车队，到“视觉感知—决策—行动”闭环", size=12, color=MUT, before=0, after=18)

    # meta table
    meta = [
        ("项目基线", "三车同构搬运机器人 V1.0（STM32H743VIT6 + F103RCT6 + 2D 雷达 + PDOA + ESP32-C3）"),
        ("目标路线", "相机 + NPU + 本地小模型；视觉为主、无激光雷达/SLAM 主线；H743 实时安全层；PDOA/安全传感器兜底"),
        ("计划周期", "8 周，4 个阶段门（G0–G3）；第 1–2 周只验证 1 套 NPU+相机"),
        ("版本 / 日期", "V1.0 · 2026-12-26 · 组内讨论稿"),
    ]
    t = doc.add_table(rows=len(meta), cols=2)
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    t.style = "Table Grid"
    set_cell_margins(t, 70, 70, 100, 100)
    for ri, (k, v) in enumerate(meta):
        t.rows[ri].cells[0].width = Cm(3.3)
        t.rows[ri].cells[1].width = Cm(13.9)
        set_cell_shading(t.rows[ri].cells[0], "EAF2FB")
        set_cell_shading(t.rows[ri].cells[1], "FFFFFF")
        add_cell_text(t.rows[ri].cells[0], k, size=8.8, color=NAVY, bold=True)
        add_cell_text(t.rows[ri].cells[1], v, size=8.8, color=INK)
    para(doc, "", before=0, after=6)
    p = para(doc, "说明：本计划书为 V2.0 具身智能升级方向的讨论稿；现有 V1.0 方案继续作为工程保底与验收基线。文中价格、延迟、指标为目标/估算值，需在 G0/G1 实测后固化。", size=8.5, color=MUT, before=4, after=0)
    shade_par(p, "F3F7FB")
    border_par(p)
    doc.add_page_break()

    # Body from markdown (skip H1)
    i = 0
    n = len(lines)
    while i < n:
        line = lines[i].rstrip()
        s = line.strip()
        if not s:
            i += 1
            continue
        if s.startswith("# "):
            i += 1
            continue
        if s.startswith("## "):
            p = para(doc, s[3:].strip(), size=14.5, color=NAVY, bold=True, before=11, after=4, keep=True, line=1.15)
            # bottom rule via border bottom
            ppr = p._p.get_or_add_pPr()
            pbdr = OxmlElement("w:pBdr")
            b = OxmlElement("w:bottom")
            b.set(qn("w:val"), "single"); b.set(qn("w:sz"), "8"); b.set(qn("w:space"), "3"); b.set(qn("w:color"), "1B3A5F")
            pbdr.append(b); ppr.append(pbdr)
            i += 1
            continue
        if s.startswith("### "):
            para(doc, s[4:].strip(), size=10.8, color=NAVY, bold=True, before=8, after=3, keep=True, line=1.2)
            i += 1
            continue
        if s.startswith(">"):
            parts = []
            while i < n and lines[i].strip().startswith(">"):
                parts.append(lines[i].strip()[1:].strip())
                i += 1
            p = doc.add_paragraph()
            pf = p.paragraph_format
            pf.left_indent = Cm(0.25); pf.right_indent = Cm(0.15)
            pf.space_before = Pt(4); pf.space_after = Pt(5)
            pf.line_spacing = 1.3
            add_rich(p, "  ".join([x for x in parts if x]), size=9.0, color=INK)
            shade_par(p, "EAF2FB")
            border_par(p)
            continue
        if s.startswith("|") and i + 1 < n and is_table_sep(lines[i + 1]):
            rows = [table_row(lines[i])]
            i += 2
            while i < n and lines[i].strip().startswith("|"):
                rows.append(table_row(lines[i]))
                i += 1
            # normalize width
            ncols = max(len(r) for r in rows)
            rows = [r + [""] * (ncols - len(r)) for r in rows]
            add_table(doc, rows)
            continue
        if s.startswith("- "):
            text = s[2:].strip()
            if text.startswith("[ ]"):
                text = "□ " + text[3:].strip()
            p = doc.add_paragraph()
            pf = p.paragraph_format
            pf.left_indent = Cm(0.58); pf.first_line_indent = Cm(-0.35)
            pf.space_before = Pt(0); pf.space_after = Pt(2.2); pf.line_spacing = 1.3
            add_rich(p, "•  " + text, size=9.3, color=INK)
            i += 1
            continue
        if re.match(r"^\d+\.\s", s):
            p = doc.add_paragraph()
            pf = p.paragraph_format
            pf.left_indent = Cm(0.6); pf.first_line_indent = Cm(-0.45)
            pf.space_before = Pt(0); pf.space_after = Pt(2.2); pf.line_spacing = 1.3
            add_rich(p, s, size=9.3, color=INK)
            i += 1
            continue
        if s.startswith("---"):
            i += 1
            continue
        # normal paragraph
        para(doc, s, size=9.3, color=INK, before=1, after=3.5, line=1.32)
        i += 1

    doc.save(OUT)
    # reopen validation
    d = Document(OUT)
    print("saved", OUT)
    print("paragraphs", len(d.paragraphs), "tables", len(d.tables), "bytes", OUT.stat().st_size)
    for ti, t in enumerate(d.tables):
        print("table", ti, "rows", len(t.rows), "cols", len(t.columns), "header", [c.text[:10] for c in t.rows[0].cells])


if __name__ == "__main__":
    build()
