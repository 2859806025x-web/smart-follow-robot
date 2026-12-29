# -*- coding: utf-8 -*-
"""Convert the next-stage plan Markdown to a polished A4 Word document."""
import sys, re
from docx import Document
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

FONT = "Microsoft YaHei"
NAVY = RGBColor(0x1B, 0x3A, 0x5F)
INK = RGBColor(0x22, 0x2A, 0x35)
MUT = RGBColor(0x5B, 0x6B, 0x7C)
ACC = RGBColor(0x2F, 0x6F, 0xB2)
LINE = "C9D4E2"
HEAD_FILL = "1B3A5F"
ALT_FILL = "F4F7FB"
CALLOUT_FILL = "EAF2FB"


def set_font(run, size=10, bold=False, color=INK, name=FONT):
    run.font.name = name
    run.font.size = Pt(size)
    run.bold = bold
    run.font.color.rgb = color
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn('w:rFonts'))
    if rfonts is None:
        rfonts = OxmlElement('w:rFonts')
        rpr.append(rfonts)
    for attr in ('w:ascii', 'w:hAnsi', 'w:eastAsia', 'w:cs'):
        rfonts.set(qn(attr), name)


def rich(par, text, size=10, color=INK, bold_all=False):
    parts = text.split("**")
    for i, part in enumerate(parts):
        if not part:
            continue
        r = par.add_run(part)
        set_font(r, size=size, bold=(bold_all or i % 2 == 1), color=color)


def shade(cell_or_par, fill):
    el = cell_or_par._tc if hasattr(cell_or_par, '_tc') else cell_or_par._p
    pr = el.get_or_add_tcPr() if hasattr(cell_or_par, '_tc') else el.get_or_add_pPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:fill'), fill)
    shd.set(qn('w:val'), 'clear')
    pr.append(shd)


def set_cell_margins(cell, top=40, bottom=40, left=70, right=70):
    tcPr = cell._tc.get_or_add_tcPr()
    mar = tcPr.first_child_found_in("w:tcMar")
    if mar is None:
        mar = OxmlElement('w:tcMar')
        tcPr.append(mar)
    for tag, val in (('w:top', top), ('w:left', left), ('w:bottom', bottom), ('w:right', right)):
        node = mar.find(qn(tag))
        if node is None:
            node = OxmlElement(tag)
            mar.append(node)
        node.set(qn('w:w'), str(val))
        node.set(qn('w:type'), 'dxa')


def cell_borders(cell, color=LINE, sz=4):
    tcPr = cell._tc.get_or_add_tcPr()
    borders = OxmlElement('w:tcBorders')
    for edge in ('top', 'left', 'bottom', 'right'):
        el = OxmlElement(f'w:{edge}')
        el.set(qn('w:val'), 'single')
        el.set(qn('w:sz'), str(sz))
        el.set(qn('w:space'), '0')
        el.set(qn('w:color'), color)
        borders.append(el)
    tcPr.append(borders)


def keep_with_next(par):
    pPr = par._p.get_or_add_pPr()
    el = OxmlElement('w:keepNext')
    pPr.append(el)


def repeat_header(row):
    trPr = row._tr.get_or_add_trPr()
    el = OxmlElement('w:tblHeader')
    el.set(qn('w:val'), 'true')
    trPr.append(el)


def cant_split(row):
    trPr = row._tr.get_or_add_trPr()
    el = OxmlElement('w:cantSplit')
    el.set(qn('w:val'), 'true')
    trPr.append(el)


def add_bottom_border(par, color="2F6FB2", sz=8):
    pPr = par._p.get_or_add_pPr()
    pBdr = OxmlElement('w:pBdr')
    bottom = OxmlElement('w:bottom')
    bottom.set(qn('w:val'), 'single')
    bottom.set(qn('w:sz'), str(sz))
    bottom.set(qn('w:space'), '2')
    bottom.set(qn('w:color'), color)
    pBdr.append(bottom)
    pPr.append(pBdr)


def add_page_field(par):
    run = par.add_run()
    set_font(run, 8.5, False, MUT)
    fld_begin = OxmlElement('w:fldChar'); fld_begin.set(qn('w:fldCharType'), 'begin')
    instr = OxmlElement('w:instrText'); instr.set(qn('xml:space'), 'preserve'); instr.text = ' PAGE '
    fld_end = OxmlElement('w:fldChar'); fld_end.set(qn('w:fldCharType'), 'end')
    run._r.append(fld_begin); run._r.append(instr); run._r.append(fld_end)


def make_doc(md_path, out_path):
    with open(md_path, encoding="utf-8") as f:
        lines = f.read().splitlines()
    doc = Document()
    sec = doc.sections[0]
    sec.page_width = Cm(21.0); sec.page_height = Cm(29.7)
    sec.top_margin = Cm(1.9); sec.bottom_margin = Cm(1.7)
    sec.left_margin = Cm(2.2); sec.right_margin = Cm(2.2)
    sec.header_distance = Cm(0.9); sec.footer_distance = Cm(0.85)

    normal = doc.styles['Normal']
    normal.font.name = FONT
    normal.font.size = Pt(10)
    normal.element.rPr.rFonts.set(qn('w:eastAsia'), FONT)
    normal.paragraph_format.line_spacing = 1.25
    normal.paragraph_format.space_after = Pt(3)

    # header/footer
    hp = sec.header.paragraphs[0]
    hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    hr = hp.add_run("智能跟随运输机器人 · 下一阶段实施方案 V1.0")
    set_font(hr, 8, False, MUT)
    fp = sec.footer.paragraphs[0]
    fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    fr = fp.add_run("智能跟随运输机器人 · 下一阶段实施方案 V1.0 · 2026-12-24　|　第 ")
    set_font(fr, 8.5, False, MUT)
    add_page_field(fp)
    fr2 = fp.add_run(" 页")
    set_font(fr2, 8.5, False, MUT)

    def add_par(text="", size=10, color=INK, bold=False, align=None, before=0, after=3, indent=None, line=1.25):
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.space_before = Pt(before); pf.space_after = Pt(after)
        pf.line_spacing = line
        if indent is not None:
            pf.left_indent = Cm(indent)
        if align:
            p.alignment = align
        if text:
            rich(p, text, size=size, color=color, bold_all=bold)
        return p

    i = 0
    n = len(lines)
    while i < n:
        line = lines[i].rstrip()
        if not line.strip():
            i += 1
            continue

        # Title
        if line.startswith("# "):
            p = add_par(line[2:].strip(), size=17.5, color=NAVY, bold=True, before=0, after=2, line=1.1)
            i += 1
            continue

        # callout block
        if line.startswith(">"):
            block = []
            while i < n and lines[i].lstrip().startswith(">"):
                t = lines[i].lstrip()[1:].strip()
                if t:
                    block.append(t)
                i += 1
            if block:
                tbl = doc.add_table(rows=1, cols=1)
                tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
                tbl.autofit = False
                cell = tbl.cell(0, 0)
                cell.width = Cm(16.6)
                shade(cell, CALLOUT_FILL)
                cell_borders(cell, "9DB9D9", 6)
                set_cell_margins(cell, 70, 70, 120, 120)
                cp = cell.paragraphs[0]
                cp.paragraph_format.line_spacing = 1.3
                cp.paragraph_format.space_after = Pt(0)
                rich(cp, " ".join(block), size=9.6, color=INK)
                add_par("", size=2, after=0)
            continue

        # section heading
        if line.startswith("## "):
            p = add_par(line[3:].strip(), size=13.5, color=NAVY, bold=True, before=10, after=4, line=1.15)
            add_bottom_border(p, "2F6FB2", 8)
            keep_with_next(p)
            i += 1
            continue

        # sub heading
        if line.startswith("### "):
            p = add_par(line[4:].strip(), size=11, color=ACC, bold=True, before=7, after=3, line=1.15)
            keep_with_next(p)
            i += 1
            continue

        # table
        if line.startswith("|") and i + 1 < n and re.match(r'^\|?\s*[-: ]+\|', lines[i + 1]):
            header_raw = line.strip().strip('|')
            rows = [[c.strip() for c in header_raw.split('|')]]
            i += 1
            # skip separator line(s)
            while i < n and lines[i].strip().startswith("|") and re.match(r'^\|?\s*[-: |]+\|?$', lines[i].strip()):
                i += 1
            while i < n and lines[i].strip().startswith("|"):
                raw = lines[i].strip()
                raw = raw.strip('|')
                cells = [c.strip() for c in raw.split('|')]
                rows.append(cells)
                i += 1
            if not rows:
                continue
            ncol = max(len(r) for r in rows)
            for r in rows:
                while len(r) < ncol:
                    r.append("")
            # widths
            maxlen = [max((len(r[c]) if c < len(r) else 0) for r in rows) for c in range(ncol)]
            weights = [max(4, min(40, maxlen[c])) for c in range(ncol)]
            totalw = sum(weights)
            usable = 16.6
            widths = [max(1.8, usable * w / totalw) for w in weights]
            # scale to usable exactly
            scale = usable / sum(widths)
            widths = [w * scale for w in widths]
            size = 8.0 if ncol >= 5 else (8.4 if ncol == 4 else (8.8 if ncol == 3 else 9.3))
            tbl = doc.add_table(rows=len(rows), cols=ncol)
            tbl.style = 'Table Grid'
            tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
            tbl.autofit = False
            tblPr = tbl._tbl.tblPr
            layout = OxmlElement('w:tblLayout'); layout.set(qn('w:type'), 'fixed'); tblPr.append(layout)
            # grid widths
            for ci, w in enumerate(widths):
                for row in tbl.rows:
                    row.cells[ci].width = Cm(w)
            for ri, r in enumerate(rows):
                row = tbl.rows[ri]
                cant_split(row)
                if ri == 0:
                    repeat_header(row)
                for ci in range(ncol):
                    cell = row.cells[ci]
                    cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
                    set_cell_margins(cell, 36, 36, 60, 60)
                    cell_borders(cell, LINE, 4)
                    if ri == 0:
                        shade(cell, HEAD_FILL)
                    elif ri % 2 == 0:
                        shade(cell, ALT_FILL)
                    p = cell.paragraphs[0]
                    p.paragraph_format.line_spacing = 1.12
                    p.paragraph_format.space_after = Pt(0)
                    p.paragraph_format.space_before = Pt(0)
                    if ri == 0:
                        rich(p, r[ci], size=size, color=RGBColor(0xFF, 0xFF, 0xFF), bold_all=True)
                    else:
                        rich(p, r[ci], size=size, color=INK)
            add_par("", size=2, before=0, after=1)
            continue

        # bullet
        if line.startswith("- "):
            p = add_par("", size=10, before=0, after=2, indent=0.35, line=1.22)
            p.paragraph_format.first_line_indent = Cm(-0.35)
            r = p.add_run("• "); set_font(r, 10, True, ACC)
            rich(p, line[2:].strip(), size=10, color=INK)
            i += 1
            continue

        # numbered line
        m = re.match(r'^(\d+)\.\s+(.*)$', line)
        if m:
            p = add_par("", size=10, before=0, after=2, indent=0.35, line=1.22)
            p.paragraph_format.first_line_indent = Cm(-0.35)
            r = p.add_run(f"{m.group(1)}. "); set_font(r, 10, True, ACC)
            rich(p, m.group(2), size=10, color=INK)
            i += 1
            continue

        # metadata subtitle line (bold markers around date line)
        if i < 4 and ("日期：" in line or "状态：" in line):
            p = add_par("", size=9.3, color=MUT, before=0, after=5)
            rich(p, line, size=9.3, color=MUT)
            i += 1
            continue

        # normal paragraph
        p = add_par("", size=10, before=0, after=3, line=1.28)
        rich(p, line, size=10, color=INK)
        i += 1

    doc.save(out_path)
    print("saved", out_path)


if __name__ == '__main__':
    md = sys.argv[1] if len(sys.argv) > 1 else r"C:\Users\wzx\Desktop\smart-follow-robot\docs\03-编队与协同\下一阶段实施方案-V1.0.md"
    out = sys.argv[2] if len(sys.argv) > 2 else r"C:\Users\wzx\Documents\deepseek\output\pdoa_car\下一阶段实施方案-V1.0.docx"
    make_doc(md, out)
