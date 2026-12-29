# -*- coding: utf-8 -*-
"""生成两份阶段性编队方案选择书（伪编队 A / 真实编队 B）。"""
import os
from docx import Document
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

OUT_DIR = r"C:\Users\wzx\Documents\deepseek\output\pdoa_car"
os.makedirs(OUT_DIR, exist_ok=True)

FONT = "微软雅黑"
NAVY = RGBColor(0x1B, 0x3A, 0x5F)
BLUE = RGBColor(0x2F, 0x6F, 0xB2)
GRAY = RGBColor(0x5B, 0x6B, 0x7C)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
DARK = RGBColor(0x1F, 0x29, 0x37)


def set_run_font(run, size=10.5, bold=False, color=None, italic=False):
    run.font.name = FONT
    run.font.size = Pt(size)
    run.bold = bold
    run.italic = italic
    if color is not None:
        run.font.color.rgb = color
    rPr = run._element.get_or_add_rPr()
    rFonts = rPr.find(qn("w:rFonts"))
    if rFonts is None:
        rFonts = OxmlElement("w:rFonts")
        rPr.append(rFonts)
    rFonts.set(qn("w:eastAsia"), FONT)
    rFonts.set(qn("w:ascii"), FONT)
    rFonts.set(qn("w:hAnsi"), FONT)


def shade_cell(cell, fill):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = tcPr.find(qn("w:shd"))
    if shd is None:
        shd = OxmlElement("w:shd")
        tcPr.append(shd)
    shd.set(qn("w:fill"), fill)


def set_cell_margins(cell, top=70, bottom=70, left=90, right=90):
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = tcPr.find(qn("w:tcMar"))
    if tcMar is None:
        tcMar = OxmlElement("w:tcMar")
        tcPr.append(tcMar)
    for tag, val in (("top", top), ("bottom", bottom), ("left", left), ("right", right)):
        node = tcMar.find(qn("w:" + tag))
        if node is None:
            node = OxmlElement("w:" + tag)
            tcMar.append(node)
        node.set(qn("w:w"), str(val))
        node.set(qn("w:type"), "dxa")


def set_table_borders(t, color="C9D4E2", sz=4):
    tblPr = t._tbl.tblPr
    old = tblPr.find(qn("w:tblBorders"))
    if old is not None:
        tblPr.remove(old)
    borders = OxmlElement("w:tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        el = OxmlElement("w:" + edge)
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), str(sz))
        el.set(qn("w:space"), "0")
        el.set(qn("w:color"), color)
        borders.append(el)
    tblPr.append(borders)


def set_row_no_split(row):
    trPr = row._tr.get_or_add_trPr()
    if trPr.find(qn("w:cantSplit")) is None:
        trPr.append(OxmlElement("w:cantSplit"))


def table(doc, headers, rows, widths, font_size=8.6, header_fill="1B3A5F", zebra=True, first_col_bold=False):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    set_table_borders(t)
    for i, w in enumerate(widths):
        t.columns[i].width = Cm(w)
    hdr = t.rows[0]
    set_row_no_split(hdr)
    trPr = hdr._tr.get_or_add_trPr()
    if trPr.find(qn("w:tblHeader")) is None:
        trPr.append(OxmlElement("w:tblHeader"))
    for i, h in enumerate(headers):
        c = hdr.cells[i]
        c.width = Cm(widths[i])
        set_cell_margins(c)
        c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        shade_cell(c, header_fill)
        p = c.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_after = Pt(0)
        set_run_font(p.add_run(h), size=font_size, bold=True, color=WHITE)
    for ri, row in enumerate(rows):
        r = t.add_row()
        set_row_no_split(r)
        for ci, val in enumerate(row):
            c = r.cells[ci]
            c.width = Cm(widths[ci])
            set_cell_margins(c)
            c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
            if zebra and ri % 2 == 1:
                shade_cell(c, "F4F7FB")
            p = c.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            p.paragraph_format.line_spacing = 1.05
            set_run_font(p.add_run(str(val)), size=font_size, bold=(first_col_bold and ci == 0), color=DARK)
    return t


def p(doc, text="", size=10.5, bold=False, color=DARK, align=None, space_after=4, line=1.35, indent=None):
    para = doc.add_paragraph()
    pf = para.paragraph_format
    pf.space_after = Pt(space_after)
    pf.line_spacing = line
    if indent is not None:
        pf.left_indent = Cm(indent)
    if align is not None:
        para.alignment = align
    if text:
        set_run_font(para.add_run(text), size=size, bold=bold, color=color)
    return para


def rich(doc, parts, size=10.5, space_after=3, indent=0.0, bullet=False, line=1.35):
    para = doc.add_paragraph()
    pf = para.paragraph_format
    pf.space_after = Pt(space_after)
    pf.line_spacing = line
    pf.left_indent = Cm(indent + (0.55 if bullet else 0))
    if bullet:
        pf.first_line_indent = Cm(-0.35)
    if bullet:
        set_run_font(para.add_run("• "), size=size, color=BLUE, bold=True)
    for item in parts:
        if isinstance(item, tuple):
            text, is_bold = item
        else:
            text, is_bold = item, False
        set_run_font(para.add_run(text), size=size, bold=is_bold, color=DARK)
    return para


def h1(doc, text):
    para = doc.add_heading(text, level=1)
    for r in para.runs:
        set_run_font(r, size=15, bold=True, color=NAVY)
    para.paragraph_format.space_before = Pt(14)
    para.paragraph_format.space_after = Pt(6)
    pPr = para._p.get_or_add_pPr()
    pBdr = OxmlElement("w:pBdr")
    bottom = OxmlElement("w:bottom")
    bottom.set(qn("w:val"), "single")
    bottom.set(qn("w:sz"), "6")
    bottom.set(qn("w:space"), "3")
    bottom.set(qn("w:color"), "2F6FB2")
    pBdr.append(bottom)
    pPr.append(pBdr)
    return para


def h2(doc, text):
    para = doc.add_heading(text, level=2)
    for r in para.runs:
        set_run_font(r, size=12, bold=True, color=BLUE)
    para.paragraph_format.space_before = Pt(10)
    para.paragraph_format.space_after = Pt(4)
    return para


def bullet(doc, lead, text="", size=10.2, space_after=2.5):
    parts = [(lead, True)]
    if text:
        parts.append((text, False))
    return rich(doc, parts, size=size, space_after=space_after, bullet=True)


def note(doc, text, size=8.8):
    return p(doc, text, size=size, color=GRAY, space_after=4, line=1.25)


def page_break(doc):
    doc.add_page_break()


def add_header_footer(doc, doc_title):
    sec = doc.sections[0]
    sec.different_first_page_header_footer = True
    # first page blank
    for para in sec.first_page_header.paragraphs:
        para.text = ""
    for para in sec.first_page_footer.paragraphs:
        para.text = ""
    header = sec.header
    header.is_linked_to_previous = False
    hp = header.paragraphs[0]
    hp.text = ""
    hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    set_run_font(hp.add_run("智能跟随运输机器人 · 阶段性方案选择书"), size=8, color=GRAY)
    footer = sec.footer
    footer.is_linked_to_previous = False
    fp = footer.paragraphs[0]
    fp.text = ""
    fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    footer_date = "2026-12-23" if "方案 B" in doc_title else "2026-12-22"
    set_run_font(fp.add_run("组会讨论稿 · " + footer_date + "　第 "), size=8, color=GRAY)
    fld = OxmlElement("w:fldSimple")
    fld.set(qn("w:instr"), "PAGE")
    r = OxmlElement("w:r")
    t = OxmlElement("w:t")
    t.text = "1"
    r.append(t)
    fld.append(r)
    fp._p.append(fld)
    set_run_font(fp.add_run(" 页"), size=8, color=GRAY)


def setup_document(doc, doc_title):
    sec = doc.sections[0]
    sec.page_width = Cm(21.0)
    sec.page_height = Cm(29.7)
    sec.left_margin = Cm(2.0)
    sec.right_margin = Cm(2.0)
    sec.top_margin = Cm(2.1)
    sec.bottom_margin = Cm(1.9)
    sec.header_distance = Cm(1.0)
    sec.footer_distance = Cm(0.9)
    # Normal style
    st = doc.styles["Normal"]
    st.font.name = FONT
    st.font.size = Pt(10.5)
    st.element.rPr.rFonts.set(qn("w:eastAsia"), FONT)
    for name, size, color in (("Heading 1", 15, NAVY), ("Heading 2", 12, BLUE), ("Heading 3", 11, NAVY)):
        if name in doc.styles:
            s = doc.styles[name]
            s.font.name = FONT
            s.font.size = Pt(size)
            s.font.bold = True
            s.font.color.rgb = color
            rPr = s.element.get_or_add_rPr()
            rFonts = rPr.find(qn("w:rFonts"))
            if rFonts is None:
                rFonts = OxmlElement("w:rFonts")
                rPr.append(rFonts)
            rFonts.set(qn("w:eastAsia"), FONT)
            rFonts.set(qn("w:ascii"), FONT)
            rFonts.set(qn("w:hAnsi"), FONT)
    add_header_footer(doc, doc_title)


def cover(doc, code, title, subtitle, summary_lines):
    p(doc, "阶段性方案选择书 · 组会讨论稿", size=9.5, color=BLUE, bold=True, space_after=10)
    p(doc, PROJECT_TITLE, size=12, color=GRAY, space_after=4)
    title_p = p(doc, "", space_after=2)
    title_size = 16.8 if len(title) >= 23 else (19.5 if len(title) >= 18 else 22)
    set_run_font(title_p.add_run("方案" + code + "：" + title), size=title_size, bold=True, color=NAVY)
    p(doc, subtitle, size=12, color=BLUE, bold=True, space_after=16)
    # meta table
    meta = [
        ("方案名称", title),
        ("方案编号 / 版本", code + (" / V0.2（讨论稿）" if code == "B" else " / V0.1（讨论稿）")),
        ("适用项目", "智能跟随运输机器人（三车单纵队）"),
        ("编制 / 日期", "项目组 / " + ("2026-12-23" if code == "B" else "2026-12-22")),
        ("用途", "组会方案选择、资源与工期讨论；不作为最终验收文件"),
    ]
    mt = table(doc, ["项目", "内容"], meta, [3.2, 13.1], font_size=9.2, zebra=False, first_col_bold=True)
    p(doc, "", space_after=4)
    # summary box
    box = doc.add_table(rows=1, cols=1)
    box.alignment = WD_TABLE_ALIGNMENT.CENTER
    box.autofit = False
    set_table_borders(box, color="9FC5E8", sz=6)
    c = box.rows[0].cells[0]
    c.width = Cm(16.3)
    set_cell_margins(c, top=120, bottom=120, left=160, right=160)
    shade_cell(c, "EAF2FB")
    c.paragraphs[0].text = ""
    pp = c.paragraphs[0]
    pp.paragraph_format.space_after = Pt(4)
    set_run_font(pp.add_run("一页结论"), size=11.5, bold=True, color=NAVY)
    for line in summary_lines:
        pp2 = c.add_paragraph()
        pp2.paragraph_format.space_after = Pt(2.5)
        pp2.paragraph_format.line_spacing = 1.25
        set_run_font(pp2.add_run("• " + line), size=9.6, color=DARK)
    p(doc, "", space_after=4)
    note(doc, "说明：本方案书中的成本为按当前市场/已有询价整理的阶段性估算，最终以组会确认的配置和实际采购询价为准；" + ("工期为按 3 台 H743VIT6 + 领航 RK3562 + 3 块 ESP32-C3、1 套已验证 PDoA 跟随原型测算。" if code == "B" else "工期为按现有 3 台 C8T6 教学底盘、1 套已验证 PDoA 跟随原型测算。"))
    page_break(doc)


def decision_record(doc):
    h1(doc, "组会决策记录（待填）")
    p(doc, "本页用于组会现场记录，不改变上述方案正文。建议先确认选择，再落到负责人和里程碑。", size=9.6, color=GRAY)
    rows = [
        ("组会选择", "□ 方案 A（伪编队）　□ 方案 B（真实编队）　□ A 保底 + B 并行"),
        ("决策理由", ""),
        ("负责人 / 时间", ""),
        ("阶段门与检查点", ""),
        ("后续资源需求", ""),
    ]
    table(doc, ["项目", "记录"], rows, [3.0, 13.3], font_size=9.2, zebra=False, first_col_bold=True)


PROJECT_TITLE = "智能跟随运输机器人 · 三车单纵队编队"


def common_baseline(doc):
    h1(doc, "1. 方案概述与项目基线")
    p(doc, "当前原型由 3 台教学四轮底盘组成：C8T6 主控 + F103RCT6 四路电机驱动板 + 轮毂电机，PDoA 跟随已在单台上跑通。C8T6 现有引脚分配为 USART2=PDoA、USART1=调试串口、PB10/PB11=驱动板软件 I2C；跟随控制当前目标距离 1.5 m、最大速度约 165 mm/s、跟随失联 500 ms 停车。")
    p(doc, "本文件只讨论三台车组成单纵队时的编队方案选择，不改变项目总体技术路线（电子/感知/控制/软件/云端）：阶段一是先把“三车纵队”跑通，后续再按 8 周计划逐步接入视觉、语音、APP、云端与新底盘。")
    note(doc, "基线文件：`C:\\Users\\wzx\\Documents\\deepseek\\output\\pdoa_car\\USART_pdoa_pwm_faster.hex`（当前 PDoA 跟随基线）；`keil_follow_pwmctrl\\USER\\USART.uvprojx`（工程）；后续编队通信方案详见 `编队通信方案.md`。")


def comparison_table(doc, current="A"):
    h1(doc, "附录：方案 A / B 速览对照")
    rows = [
        ("核心方法", "三车各自按 PDoA 跟同一个标签，设不同目标距离形成纵队", "1 领航 + 2 从车；三车 H743VIT6；领航加 RK3562+ESP32-C3，从车 ESP32-C3；ESP-NOW 广播路径，从车按槽位弧长跟随"),
        ("车间通信", "无（车与车不通信）", "ESP32-C3 + ESP-NOW：FORM 20 Hz、STATUS 10 Hz、CMD 按需"),
        ("协同能力", "视觉上像纵队；无共享状态、无等待、无掉队重捕", "路径协同、状态互报、超时停车、避障协同、掉队 REJOIN"),
        ("新增硬件", "补 PDoA 套件/安全感知小件（按现有 1 套计，补 2 套）", ("3 块 H743VIT6 + 领航 RK3562 + 3 块 ESP32-C3（UART4）+ 补 2 个 PDoA 基站（复用现有标签）+ 领航 2D 雷达（可借用）+ 安全件/电源线束" if current == "B" else "3 块 H743VIT6 + 领航 RK3562 + 3 块 ESP32-C3（UART4）+ 领航 2D 雷达（可借用）+ 安全件/电源线束")),
        ("增量成本", "约 0.09–0.11 万元（已有 PDoA/传感器可冲减）", ("基础约 0.12–0.15 万元（补 2 个 PDoA 基站，复用现有标签）；采购领航雷达 +0.04 万元；Astra Pro/4G 后续可选，不计入基础" if current == "B" else "基础约 0.15–0.17 万元；采购领航雷达 +0.04 万元；Astra Pro/4G 后续可选，不计入基础")),
        ("开发周期", "约 1–2 周", "约 3–5 周"),
        ("实施难度", "低（★★☆☆☆）", "中高（★★★★☆）"),
        ("适合场景", "保底演示、快速采集三车队形/间距数据、时间不足时", "最终方向、真编队/结题/评审、可接受 3–5 周并行开发"),
        ("主要风险", "不是真编队；评审质疑；多基站同标签绑定需验证", "无线丢包/路径跟踪/H743 平台迁移/进度风险；需设阶段门与回退"),
    ]
    table(doc, ["维度", "方案 A：伪编队", "方案 B：真实编队"], rows, [2.5, 6.9, 6.9], font_size=8.4, first_col_bold=True)
    note(doc, ("成本口径：不含已有底盘、F103RCT6 驱动板、电机/电池及已有 1 套 PDoA 的基站与标签；B 基础含 3 块 H743VIT6、领航 1 块 RK3562、3 块 ESP32-C3、补 2 个 PDoA 基站（复用现有标签）、安全件与电源/线束，领航雷达按借用计。B 基础配置约 1,244–1,494 元，与三台全高配（约 2,610 元）相比少约 0.11–0.14 万元（若领航加 Astra Pro 则少约 0.09–0.12 万元；不含调试工时）。" if current == "B" else "成本口径：不含已有底盘、F103RCT6 驱动板、电机/电池及已有 1 套 PDoA；B 基础含 3 块 H743VIT6、领航 1 块 RK3562、3 块 ESP32-C3、补 2 套 PDoA、安全件与电源/线束，领航雷达按借用计。与三台全高配（单台约 870 元、三台约 2,610 元）相比，从车不复制 RK3562/Astra Pro/2D 雷达/4G，预计少投入约 0.16–0.20 万元（估算，不含调试工时）。"))


def make_pseudo():
    doc = Document()
    setup_document(doc, "方案 A：伪编队")
    cover(
        doc, "A", "伪编队（三车独立跟标、固定间距纵队）",
        "阶段性保底方案 → 三台车各自跟随同一标签，外观形成单纵队",
        [
            "定义：三台车各自用 PDoA 跟随同一个标签，仅设置不同目标距离（1.5 m / 3.0 m / 4.5 m）形成纵队；车与车之间没有通信、没有状态共享、没有协同规划。",
            "优点：改动最小、风险最低、1–2 周可出演示；可直接复用已调通的单台 PDoA 跟随固件与参数。",
            "局限：不是真正的编队协同；不能做到共享障碍、前后车状态互报、领航等待与掉队重捕；不适合作为最终结题方案。",
            "增量成本：约 0.09–0.11 万元（按已有 1 套 PDoA、需补 2 套；已有安全传感器可冲减）；不含已有底盘/主控/驱动板。",
            "组会建议：作为“时间紧、先出可演示三车队形”的保底方案；若项目要求真正编队或后续要扩展多车，优先转入方案 B，并预留 ESP32-C3 安装位与引脚规划。",
        ],
    )
    common_baseline(doc)
    h2(doc, "1.1 本方案要解决的问题")
    p(doc, "在最短时间内验证三台教学底盘能否以单纵队形式跟随同一个人携带的标签，形成可展示的车队外观，并采集三车之间的间距、速度、跟随稳定性数据。")
    p(doc, "本方案不追求车间通信与协同控制，重点是把“单台 PDoA 跟随”复制到三台，并通过不同的目标距离让三车拉开层次。")

    h1(doc, "2. 系统架构与工作流程")
    h2(doc, "2.1 系统组成")
    bullet(doc, "标签：", "操作人员携带 PDoA 标签；三台车各自基站绑定同一标签 ID（或按实际固件限制使用同步多标签），保证三车看到同一个移动目标。")
    bullet(doc, "单车链路：", "PDoA 基站（USART2）→ C8T6 → 跟随控制（距离环 + 角度环）→ 软件 I2C（PB10/PB11）→ F103RCT6 四路驱动板 → 轮毂电机。")
    bullet(doc, "车载安全：", "每台车独立配置前向超声/ToF、碰撞条、急停；安全状态只作用于本车，不与其它车辆通信。")
    bullet(doc, "无车间通信：", "不新增 ESP32-C3、不占用 USART3；现有 C8T6 引脚和外设保持不变。")
    h2(doc, "2.2 工作流程")
    flow = [
        "1. 上电自检：三台车分别检查 PDoA 连接、驱动板 I2C、电机供电、急停状态。",
        "2. 绑定标签：三台基站确认能看到同一标签，显示屏出现 D/A 数据。",
        "3. 设置目标距离：1 号车 1.5 m、2 号车 3.0 m、3 号车 4.5 m（可按场地调整，保证每台至少 1.0 m 间隔）。",
        "4. 人员移动：三台车各自按目标距离和角度跟随；每台车独立进行速度限幅、前向测距和急停。",
        "5. 异常处理：某台车 PDoA 失联或前方障碍时本车停车/降速；其它车不知道它的状态，可能继续跟随，需人工控制或拉大间距。",
        "6. 演示/记录：记录三车顺序、间距、速度、跟随中断次数；用于评估是否进入方案 B。",
    ]
    for f in flow:
        p(doc, f, size=10.2, space_after=2)

    h1(doc, "3. 各车配置要求")
    p(doc, "本方案三台车硬件基本相同，差异只在目标距离/固件参数；无需主从角色，也无需车间无线模块。若只有 1 套 PDoA，需补 2 套；若已有 3 套，则只需统一固件和标定。")
    rows = [
        ("目标距离 / 角色", "1.5 m；队首（1 号车）", "3.0 m；队中（2 号车）", "4.5 m；队尾（3 号车）"),
        ("主控 / 底盘", "C8T6 + 教学四轮底盘", "C8T6 + 教学四轮底盘", "C8T6 + 教学四轮底盘"),
        ("电机驱动", "F103RCT6 四路驱动板，软件 I2C 接口", "同左", "同左"),
        ("PDoA 定位", "基站 ×1（每车一套），绑定同一标签", "同左", "同左"),
        ("安全感知", "前向超声/ToF + 碰撞条 + 急停（独立）", "同左", "同左"),
        ("车间通信", "无", "无", "无"),
        ("固件/参数", "单台 PDoA 跟随固件；目标 1.5 m；最大速度 165 mm/s；失联 500 ms 停车", "同固件；目标 3.0 m；其余限幅一致", "同固件；目标 4.5 m；其余限幅一致"),
        ("引脚占用", "USART2 PDoA；USART1 调试；PB10/PB11 软件 I2C（保持不变）", "同左", "同左"),
    ]
    table(doc, ["配置项", "1 号车", "2 号车", "3 号车"], rows, [2.7, 4.5, 4.5, 4.5], font_size=8.3, first_col_bold=True)
    note(doc, "注意：PDoA 基站各自绑定同一标签时，需在组会前用现有套件确认“同一标签可被多个基站同时绑定/读取”；若固件限制一标签只能绑定一个基站，则改为三人/多标签同步携带或按实际支持方式处理，成本基本不变，但测试前必须验证。")

    h = h1(doc, "4. 成本预期")
    h.paragraph_format.page_break_before = True
    p(doc, "以下为“三车伪编队”的增量成本估算，按当前已有 1 套 PDoA、已有 3 台教学底盘与 C8T6/F103RCT6 驱动板、已有 1 套可用 2D 雷达（本方案不需要）测算。价格参考 2026 年 12 月项目采购清单/市场询价，最终以实际采购为准。")
    rows = [
        ("1", "PDoA 跟随套件（补足 3 台）", "2 套", "271 元", "542 元", "每套含基站/标签等；按每车 1 套基站；已有 3 套时为 0"),
        ("2", "前向测距 + 碰撞条 + 支架", "3 台", "100–150 元", "300–450 元", "每台 1 套（超声/ToF + 碰撞条 + 支架/线材）；已有库存可冲减"),
        ("3", "线材、接插件、固定件", "1 批", "50–100 元", "50–100 元", "电源线、杜邦线、扎带、固定支架"),
        ("4", "合计（阶段增量）", "—", "—", "约 892–1,092 元", "约 0.09–0.11 万元；不含已有底盘/主控/驱动板/电机/电池"),
        ("5", "敏感性：若需新购 3 套 PDoA", "3 套", "271 元", "约 1,163–1,363 元", "在 1 套已有基础上再加 271 元；约 0.12–0.14 万元"),
        ("6", "敏感性：若 3 套 PDoA 均已具备", "—", "—", "约 350–550 元", "仅安全感知 + 线材；约 0.04–0.06 万元"),
    ]
    table(doc, ["序号", "项目", "数量", "单价", "小计", "说明 / 假设"], rows, [1.0, 4.0, 1.2, 2.2, 3.0, 4.9], font_size=8.1)
    note(doc, "成本口径说明：本方案不新增 ESP32-C3、USART3 或领航雷达，不涉及 H743/RK3562/视觉高配；若把三台都升级为高配，成本按项目采购清单另行计算。与方案 B 相比，A 的硬件增量少约 100–200 元，但 B 换来实现真编队所需的通信与协同能力；若项目最终要真编队，A 可能需要重复投入一部分线束/传感器安装工时。")

    h1(doc, "5. 实施难度与进度")
    p(doc, "实施难度评级：低（★★☆☆☆）。主要工作是把已验证的单台 PDoA 跟随复制到三台，并做目标距离和安全件标定；不涉及新通信协议或复杂状态机。")
    rows = [
        ("W1 第 1–3 天", "补齐 2 套 PDoA；三台绑定/统一固件版本；确认同标签多基站可行", "2–3 天", "2 人（感知 + 电气）", "低", "绑定失败则改为多标签方案或退回单台演示"),
        ("W1 第 4–5 天", "设置 1.5/3.0/4.5 m 目标距离；安装安全测距/碰撞条；单台复测", "2 天", "2 人 + 测试 1 人", "低", "注意每台至少留 1.0 m 间隔"),
        ("W2 第 1–2 天", "三车同场联调：顺序、间距、速度限幅、急停；记录数据", "2 天", "3–4 人", "低", "避免多台同时追同一标签造成抢道"),
        ("W2 第 3 天", "演示与总结；形成进入方案 B 的检查清单", "1 天", "全体", "低", "如需要，保留 ESP32-C3 安装位和引脚规划"),
        ("合计", "——", "约 1–2 周 / 5–9 人日", "1–2 人主导 + 测试", "低", "受 PDoA 补货和绑定验证影响"),
    ]
    table(doc, ["阶段", "主要工作", "预计工期", "人力", "难度", "备注"], rows, [2.2, 5.5, 2.2, 2.3, 1.1, 3.0], font_size=8.0)
    note(doc, "前置条件：3 台可用教学底盘；已有一套调通的 PDoA 跟随；至少确认 2 套 PDoA 的货源/交期；有可用测试场地（建议 ≥15 m 直线）。")

    h1(doc, "6. 方案优点")
    for lead, txt in [
        ("最快出演示：", "现有单台 PDoA 跟随已经跑通，三台只需复制固件、改目标距离、补安全件，预计 1–2 周即可形成三车纵队。"),
        ("改动最小、风险最低：", "不改 C8T6 引脚，不新增无线通信、不加状态机；不涉及 USART3/ESP-NOW/路径跟踪，失败面小。"),
        ("成本低：", "增量约 0.09–0.11 万元（已有 PDoA/传感器时更低），无需每台增加 ESP32 或雷达。"),
        ("可复用现有安全链路：", "每台车独立的超声/碰撞条/急停继续有效；单台故障不影响其它车的跟随逻辑（虽然也意味着其它车不会等待）。"),
        ("可作为数据采集和保底：", "能先拿到三车纵向间距、速度、PDoA 稳定性等实测数据，为方案 B 的槽位和路径参数提供依据；若时间不够可先作为阶段演示。"),
    ]:
        bullet(doc, lead, txt)

    h1(doc, "7. 局限、风险与应对")
    h2(doc, "7.1 主要局限")
    for lead, txt in [
        ("不是真正编队：", "三台车只是各自追同一个标签，没有车间通信、相对定位、状态共享和协同规划；从外部看是纵队，内部仍是三台独立跟标车。"),
        ("无协同避障与等待：", "前车遇到障碍/被挡时，后车不知道前车状态，可能继续靠近或绕过；无法实现领航减速等待、从车故障上报。"),
        ("队形受标签几何和环境影响：", "不同目标距离通过 PDoA 距离环实现，转弯、遮挡、多径、标签高度变化时，实际间距会偏移。"),
        ("无法真正掉队重捕与多车扩展：", "某车被挡或掉队后只能各自重新追标签；加入第 4 台或复杂场地时缺少调度与路径协同。"),
        ("评审/结题风险：", "如果项目目标包含“编队协同”，评审可能认为 A 只是三台跟标车，不能支撑编队创新点；应明确它是阶段性保底/演示方案。"),
        ("同标签多基站不确定：", "需要先验证 PDoA 套件允许多个基站绑定同一标签；若不允许，需改为多标签同步携带，增加操作复杂度。"),
    ]:
        bullet(doc, lead, txt)
    h2(doc, "7.2 风险与应对")
    rows = [
        ("多基站绑定同一标签不通过/互相干扰", "三车看不到同一目标或数据跳变；无法成队", "先用 3 基站+1 标签做 10 分钟静态/慢走测试；确认失败则改用多标签同步携带或分时；组会前完成验证"),
        ("车距偏差/追尾", "碰撞、演示中断", "每车独立超声/碰撞条/急停；速度限幅；目标间距≥1.5 m、至少留 1.0 m 间隔；先低速后高速"),
        ("评审认为不是真编队", "目标验收风险", "定位为阶段保底；保留方案 B 升级路径和 ESP32-C3 安装位；结题前切换到 B 或至少补充通信协同演示"),
        ("三台参数/电量不一致", "队形不齐、跟随速度不同", "统一固件版本/参数表；出发前统一电量和标签高度；每台单独标定"),
        ("补货/交期影响", "W1 无法凑齐三台", "优先借用实验室已有套件/备件；先做 2 台纵队演示或延期；组会确认到货时间"),
    ]
    table(doc, ["风险", "影响", "应对措施"], rows, [4.6, 4.0, 7.7], font_size=8.4)

    h1(doc, "8. 验收指标与适用条件")
    h2(doc, "8.1 建议验收口径（组会确认）")
    for line in [
        "三车按 1 号/2 号/3 号顺序形成单纵队，目标距离 1.5 m / 3.0 m / 4.5 m（可按场地调整）。",
        "直道慢速跟随 5–10 分钟，无碰撞、无急停误触发；静态/慢速间距误差建议控制在 ±0.5 m 内（以实测和组会确认为准）。",
        "三台车均能独立急停、独立停车/重启；PDoA 失联时本车停车。",
        "能记录至少一次三车纵队演示，形成间距/速度/失联次数记录，作为方案 B 的基线数据。",
        "本方案验收不包含车间通信、状态互报、协同避障、掉队重捕等内容。",
    ]:
        bullet(doc, "", line)
    h2(doc, "8.2 适用条件")
    for lead, txt in [
        ("建议选 A 的情况：", "距离组会/演示节点不超过 2 周；当前首要目标是先拿出“三车纵队”可见成果；人手/无线模块/时间不足以同时做通信协议；作为保底或数据采集。"),
        ("不建议选 A 作为最终方案：", "项目要求真正编队、避障协同、掉队回收、多车扩展或结题创新点；有 3–5 周可投入。若选 A，建议明确“阶段性”，在 2 周内决定是否转 B，并预留通信模块安装位与引脚规划。"),
    ]:
        bullet(doc, lead, txt)

    h1(doc, "9. 组会讨论建议")
    p(doc, "建议把 A 作为“保底/两个月内先出演示”的阶段性选项，把 B 作为“最终方向”。如果组会时间紧、必须尽快看到三台车，推荐先启动 A 的两台 PDoA 补货和三车绑定验证，同时并行采购 3 块 ESP32-C3、预留通信安装位；A 的 1–2 周演示结果可直接作为 B 的路径/槽位数据。")
    p(doc, "组会需要确认的问题：① 当前节点离组会/验收还有多少周？② 是否必须在本阶段展示“真编队”还是允许“三车纵队”作为阶段成果？③ 是否已有/愿意补 2 套 PDoA？④ 是否有 3 块 ESP32-C3 的预算与采购渠道？⑤ 谁负责引脚迁移与无线链路测试？")
    comparison_table(doc, "A")
    decision_record(doc)

    path = os.path.join(OUT_DIR, "方案A-伪编队-阶段性选择方案书.docx")
    doc.save(path)
    return path


def make_real():
    doc = Document()
    setup_document(doc, "方案 B：真实编队")
    cover(
        doc, "B", "真实编队（领航—跟随、ESP-NOW 通信协同）",
        "最终方向方案 → 1 台领航车 + 2 台从车，路径协同 + 状态互报 + 安全超时",
        [
            "定义：领航车 PDoA 跟标签并用雷达/超声探路，ESP-NOW 广播路径与状态；从车保存领航路径、按槽位弧长纯追踪，前后测距保距，本地避障并回报状态；通信丢失自动停车。",
            "优点：真正的编队协同；支持避障等待、掉队 REJOIN、状态互报和多车扩展；三车统一 H743VIT6 实时主控，领航车另配 RK3562 承担视觉/语音/APP/云端/4G，每车配 ESP32-C3 做 ESP-NOW；从车不配 RK3562/相机/2D 雷达/4G，保持感知轻量，符合申报书“共享感知 + 协同编队”。",
            "成本：基础增量约 0.12–0.15 万元（三块 H743VIT6 + 领航车 RK3562 + 三块 ESP32-C3 + 补 2 个 PDoA 基站（复用现有标签）+ 安全件/电源线束）；领航 2D 雷达可借用，采购 +0.04 万元；Astra Pro/4G 可选，不计入基础。",
            "实施难度：中高（★★★★☆）；预计 3–5 周 / 20–35 人日，需 2–3 人并行；关键是先做 H743VIT6 平台 bring-up 与 PDoA/电机回归，再做 ESP-NOW 双模块通信测试。",
            "组会建议：若目标包含“真正编队/结题/评审”，优先选 B；若节点在 2 周内，可用 A 保底并同步启动 B 的通信模块采购与接口预留；B 设阶段门，无线链路不通过则回退 A。",
        ],
    )
    common_baseline(doc)
    h2(doc, "1.1 方案定位与当前基线的衔接")
    p(doc, "方案 B 把三车从“各自跟标”升级为“领航—跟随”的真实编队：领航车负责跟随人员标签、路径规划和障碍检测，2 台从车只负责按领航路径与槽位跟随、保持车距、本地避障，并把自己的状态回报给领航车。三台车都保留 PDoA，但角色不同：领航车用 PDoA 跟人；从车用 PDoA 作为掉队后的全局方位/距离修正，不再各自独立追同一标签。")
    p(doc, "本版 V0.2 按最新配置更新：三车统一采用 H743VIT6 实时主控，领航车增加 RK3562 承担视觉/语音/APP/云端/4G，三车各配 ESP32-C3 做 ESP-NOW 车车通信；从车不配 RK3562/Astra Pro/2D 雷达/4G。编队通信作为可独立推进、可设阶段门的子线，其余模块与新底盘按原计划接入。")

    h1(doc, "2. 系统架构与工作流程")
    h2(doc, "2.1 硬件架构")
    bullet(doc, "领航车（1 号车）：", "H743VIT6 实时主控 + RK3562 高层计算 + F103RCT6 四路驱动板 + 轮毂电机；PDoA 基站（USART2）跟标签；2D 激光雷达（USART3，实验室已有/可借用）探路；前向安全测距/碰撞条 + 急停；ESP32-C3（UART4）负责 ESP-NOW 广播 FORM/CMD；RK3562（USART6）负责视觉/语音/APP/云端/4G。")
    bullet(doc, "从车 1/2（2、3 号车）：", "H743VIT6 + F103RCT6 + 电机；PDoA（USART2，保留）；前/后测距（ToF/超声）+ 碰撞条 + 急停；ESP32-C3（UART4）负责接收 FORM、发送 STATUS；不配 RK3562/相机/2D 雷达/4G，不复制领航车高层计算。")
    bullet(doc, "无线链路：", "3 块 ESP32-C3 使用 ESP-NOW，通过各自 UART4 与 H743 通信；领航广播 FORM（20 Hz），从车回报 STATUS（10 Hz），领航按需广播 CMD；每包带序号、CRC8 和帧头；所有模块共地、3.3 V 逻辑。")
    bullet(doc, "本地安全环：", "无论通信是否正常，每台车都有独立急停、碰撞条和本地超声/ToF；急停优先级高于所有运动指令。")
    h2(doc, "2.2 控制流程")
    flow = [
        "1. 上电自检：三车检查 PDoA、驱动板 I2C、ESP32-C3 链路、急停与安全传感器；从车进入 WAIT。",
        "2. 领航车启动：PDoA 锁定人员标签，进入 FOLLOW_TAG；雷达/超声检测前方障碍并规划/调整路径。",
        "3. 领航广播：每 50 ms 广播 FORM，携带自身位姿、速度、角速度、当前路径点、1/2 号从车槽位弧长、障碍/等待/急停 flags。",
        "4. 从车跟随：接收 FORM 并写入路径环形缓冲（建议 200 点），按自身槽位弧长选目标点，纯追踪计算差速；前/后测距保持车距，本地避障。",
        "5. 状态回报：从车每 100 ms 发 STATUS（模式、位姿、前后距、障碍、电量、最近 FORM 序号）；领航汇总并决定等待/减速。",
        "6. 异常处理：从车 500 ms 无 FORM → 停车进入 WAIT；领航 1 s 无某从车 STATUS → 减速/停车等待；从车掉队进入 REJOIN，先沿保存路径回追，再用 PDoA 方位修正。",
        "7. 结束/急停：急停、碰撞或人工接管最高优先级；解除后从待机重新进入跟随。",
    ]
    for f in flow:
        p(doc, f, size=10.2, space_after=2)
    h2(doc, "2.3 引脚规划与接线要求")
    p(doc, "三车统一采用 H743VIT6，不再沿用 C8T6 的 PB10/PB11 电机 I2C 分配。H743 引脚规划如下；若开发板排针占用导致某组 UART 不可用，可换同功能空闲 UART，但必须同步修改代码宏与本表：")
    rows = [
        ("PDoA 数据", "USART2_RX = PA3 / USART2_TX = PA2", "PDoA 基站 TX2/RX2（交叉）", "仅 RX 需用于接收；按现有接线保持"),
        ("调试串口", "USART1_TX = PA9 / USART1_RX = PA10", "USB-TTL RXD/TXD（交叉），GND 共地", "打印状态/日志；程序下载用 ST-Link SWD（PA13/PA14）"),
        ("驱动板 I2C", "PB12 = SCL / PB13 = SDA（软件 I2C）", "F103RCT6 四路驱动板 I2C（地址 0x26）", "H743 需把 C8T6 的软件 I2C 驱动按 HAL 重写；先回归 PDoA 跟随与电机转向"),
        ("领航 2D 激光雷达", "USART3_TX = PB10 / USART3_RX = PB11", "T-mini Plus：雷达 Tx→PB11，Rx→PB10", "230400 8N1；3.3V TTL；雷达 5V/1A 独立供电并共地；仅领航车安装"),
        ("ESP32-C3 通信", "UART4_TX = PA0 / UART4_RX = PA1", "ESP32-C3 RX/TX（交叉）", "115200 8N1；3.3V 逻辑；共地；如 PA0/PA1 被占用可改 USART6 PC6/PC7，需同步代码"),
        ("领航 RK3562 通信", "USART6_TX = PC6 / USART6_RX = PC7（或空闲 UART/USB）", "RK3562 UART（3.3V TTL）", "115200/921600 8N1；仅领航车；高层指令/日志；与 ESP32 分开串口"),
        ("ESP32 / RK3562 供电", "5 V（ESP32）/ 12 V（RK3562）/ GND", "车内 DC-DC 电源 + 共地", "ESP32 独立 5V；RK3562 12V；雷达 5V/1A；DC-DC 留 ≥30% 余量；天线远离电机线"),
        ("安全传感器", "空闲 GPIO/ADC（组会确定）", "前/后 ToF 或超声、碰撞条", "急停用独立硬件回路/最高优先级中断"),
    ]
    table(doc, ["信号", "H743 引脚", "连接对象", "说明 / 注意事项"], rows, [2.2, 4.6, 4.1, 5.4], font_size=7.7, first_col_bold=True)
    note(doc, "H743 平台 bring-up 是本方案 P0 阶段门：先完成 SWD、25MHz HSE 时钟、USART1/2/3/UART4/USART6、PB12/PB13 软件 I2C 配置，三车回归 PDoA 跟标与电机 I2C，再接入 ESP32-C3/RK3562；若 H743 工程按期无法通过，可回退现有 C8T6 方案 A 保底。")

    h1(doc, "3. 通信协议与协同控制")
    h2(doc, "3.1 报文定义")
    rows = [
        ("FORM", "领航 → 广播", "20 Hz", "帧头/版本/类型/车号/序号/时间；领航位姿、速度、角速度；路径编号/点索引；1/2 号从车槽位弧长；急停/障碍/等待 flags；CRC8", "从车 500 ms 未收到 FORM → 停车进入 WAIT"),
        ("STATUS", "从车 → 领航", "10 Hz", "车号/序号/时间；模式；自身位姿；前向/后向测距；障碍 flags；电量；最近 FORM 序号；CRC8", "领航 1 s 未收到某从车 STATUS → 减速/停车并广播等待"),
        ("CMD", "领航 → 广播", "按需", "模式切换、急停/清除、路径重置、编队间距（slot）修改", "急停最高优先级，立即生效"),
    ]
    table(doc, ["报文", "方向", "频率", "关键字段", "超时 / 处理"], rows, [1.9, 2.0, 2.0, 7.2, 3.2], font_size=8.1, first_col_bold=True)
    p(doc, "所有报文采用固定长度二进制、小端字节序；帧头固定为 'F','M'，带版本号与类型；每包带 CRC8 与递增 seq，重复/过期包丢弃。建议单包 ≤ 32 字节，减少空中占用和丢包概率。")
    h2(doc, "3.2 路径与编队控制")
    bullet(doc, "领航路径广播：", "领航车按 20 Hz 广播自己的位姿轨迹；从车维护 200 点环形缓冲（含 x/y/航向/时间/弧长），按自身槽位弧长（如 1.5 m / 3.0 m）从缓冲中取目标点。")
    bullet(doc, "从车路径跟随：", "采用纯追踪（Pure Pursuit）或路径点跟踪：根据目标点与车体航向的偏差计算差速/转向；转向和速度均限幅，先架空轮子调参，再低速地面测试。")
    bullet(doc, "车距保持：", "前向 ToF/超声测前车距离，后向测距防止后车贴近；槽位给出名义间距，测距给出实测安全约束；过近先减速/停车，不依赖无线状态。")
    bullet(doc, "障碍协同：", "从车本地检测障碍 → 先停车/减速并上报 STATUS；领航收到后减速/等待并广播更新路径；领航自己的雷达/超声发现障碍 → 规划绕行路径并广播，从车跟随绕行路径。")
    bullet(doc, "掉队重捕 REJOIN：", "从车发现路径序号落后/间距过大或收到 WAIT 解除后，先沿保存路径回追；再用 PDoA 方位/距离修正回到队尾；重捕过程限速，前方安全传感器优先，必要时人工接管。")
    bullet(doc, "状态机与优先级：", "优先级：硬件急停/碰撞 > 通信丢失/急停 flags > 障碍停车/绕行 > 编队等待/重捕 > 正常跟随。状态：IDLE → FOLLOW_TAG（领航）/ FOLLOW_PATH（从车）→ AVOID → WAIT → REJOIN → ESTOP。")

    h = h1(doc, "4. 各车配置要求")
    h.paragraph_format.page_break_before = True
    p(doc, "方案 B 采用“三车统一 H743 实时主控 + 领航车加 RK3562 高层计算 + 三车 ESP32-C3 无线通信”的分层配置：领航车承担跟人、探路、路径广播和视觉/语音/APP/云端；从车只保留实时跟随、通信与本地安全。三台车均保留 PDoA 以支持掉队回收，但不让从车独立追标。")
    rows = [
        ("角色", "1 号车：领航（Leader）", "2 号车：从车 1", "3 号车：从车 2"),
        ("主控 / 底盘", "H743VIT6 + 教学四轮底盘；RK3562 负责高层计算（领航车）", "H743VIT6 + 教学四轮底盘", "H743VIT6 + 教学四轮底盘"),
        ("电机驱动", "F103RCT6 四路驱动板，软件 I2C（PB12/PB13）", "同左", "同左"),
        ("PDoA 定位", "基站 ×1（USART2），跟人员标签", "基站 ×1（USART2），掉队修正/全局方位参考", "基站 ×1（USART2），同从车 1"),
        ("车间通信", "ESP32-C3（UART4）：广播 FORM/CMD，接收 STATUS", "ESP32-C3（UART4）：接收 FORM，发 STATUS", "ESP32-C3（UART4）：同从车 1"),
        ("安全感知", "前向超声/ToF + 碰撞条 + 急停；2D 雷达（实验室借用，USART3）", "前/后 ToF 或超声 + 碰撞条 + 急停", "前/后 ToF 或超声 + 碰撞条 + 急停"),
        ("软件功能", "H743：PDoA 跟标、路径规划/避障、FORM/CMD、状态汇总与等待逻辑；RK3562：视觉/语音/APP/云端/4G 接口", "路径缓冲、纯追踪、槽位弧长、前/后测距、本地避障、STATUS、REJOIN", "同从车 1；槽位弧长更大"),
        ("扩展配置", "RK3562 已为基础配置；后续按需加 Astra Pro 相机/4G 模组", "不配 RK3562/相机/2D 雷达/4G（保持轻量）", "不配 RK3562/相机/2D 雷达/4G（保持轻量）"),
        ("目标槽位（建议）", "领航基准", "领航后方 1.5 m（可调）", "领航后方 3.0 m（可调，距从车 1 约 1.5 m）"),
    ]
    table(doc, ["配置项", "1 号车（领航）", "2 号车（从车 1）", "3 号车（从车 2）"], rows, [2.5, 5.0, 4.4, 4.4], font_size=7.9, first_col_bold=True)
    note(doc, "三车统一 H743VIT6（参考 84.41 元/块），领航车另配 RK3562（199.90 元），每车 ESP32-C3；从车保留 PDoA + 安全件，不重复领航车的高层计算与传感器。H743 到的核心板/开发板型号和排针以实际采购/实物为准；若 H743 工程延期，可先用现有 C8T6 教学底盘跑方案 A 保底并预留接口。")

    h = h1(doc, "5. 成本预期")
    h.paragraph_format.page_break_before = True
    p(doc, "以下为方案 B 基础配置（3 台车均已有教学底盘、F103RCT6 驱动板、电机与电池，已有 1 套 PDoA 的基站与标签，领航车借用实验室 2D 雷达）的增量成本估算：新增 3 块 H743VIT6、领航车 1 块 RK3562、每车 1 块 ESP32-C3、补 2 个 PDoA 基站（复用现有标签，不买整套）；安全件与电源/线束。价格为市场参考/估算，最终以实际采购询价为准。")
    rows = [
        ("1", "H743VIT6 核心板/开发板（含排针）", "3 块", "84.41 元", "253.23 元", "三车统一；已有可冲减"),
        ("2", "RK3562 主板（领航车高层计算）", "1 块", "199.9 元", "199.9 元", "领航车；视觉/语音/APP/云端/4G 后续接入"),
        ("3", "ESP32-C3 模块（含排针/天线）", "3 块", "20–30 元", "60–90 元", "每车 1 块 ESP-NOW；2.4 GHz"),
        ("4", "PDoA 基站（仅补 2 个，复用现有标签）", "2 个", "约 135.5 元", "约 271 元", "三车各 1 个基站；人员只带现有标签；按原 271 元/套折半估算，实际以商家单卖价为准"),
        ("5", "前/后测距 + 碰撞条 + 支架", "3 台", "100–150 元", "300–450 元", "领航前向 + 从车前/后；已有库存可冲减"),
        ("6", "车内 5V/12V 电源转换与保护", "3 台", "20–30 元", "60–90 元", "48V→12V（领航 RK3562）/5V，含保险/滤波/共地"),
        ("7", "线材、接插件、固定件、电源线", "1 批", "100–140 元", "100–140 元", "UART/I2C/共地/5V/天线固定"),
        ("8", "领航 2D 激光雷达", "1 台", "0 元（借用）", "0 元", "实验室已有；若采购按约 400 元计"),
        ("9", "基础合计（不含雷达采购/Astra Pro/4G）", "—", "—", "约 1,244–1,494 元", "约 0.12–0.15 万元；不含已有底盘/驱动板/电机/电池/已有 PDoA 基站与标签"),
        ("10", "若采购领航雷达", "1 台", "约 400 元", "约 1,644–1,894 元", "约 0.16–0.19 万元"),
        ("11", "可选：领航 Astra Pro 相机", "1 台", "185.91 元", "不计入基础", "约 1,430–1,680 元（基础+相机）；4G 模组另计"),
    ]
    table(doc, ["序号", "项目", "数量", "单价", "小计", "说明 / 假设"], rows, [1.0, 4.0, 1.1, 1.9, 2.7, 5.6], font_size=7.6)
    note(doc, "成本口径：不含已有 3 台教学底盘、F103RCT6 驱动板、电机与电池，不含已有的 1 个 PDoA 基站与现有标签，不含 PC/串口工具、备件与调试工时；H743 84.41 元/块、RK3562 199.9 元/块为参考价，已采购/已有可从合计冲减；PDoA 基站按原 271 元/套折半估算约 135.5 元/个（2 个约 271 元），仅需补 2 个基站以复用现有标签，实际以商家单卖价为准；价格为 2026-12 参考价/估算，最终以询价为准。")
    h2(doc, "5.1 与“三台全高配”对比的省钱逻辑")
    p(doc, "如果三台车都按申报书最终高配（H743VIT6 核心板 84.41 元 + RK3562 主板 199.9 元 + Astra Pro 相机 185.91 元 + 2D 雷达约 400 元）粗略估算，单台高配增量约 870 元、三台约 2,610 元。方案 B 三台统一 H743VIT6，但只在领航车配 RK3562/2D 雷达（可借用）/后续 Astra Pro、4G，从车不配 RK3562/Astra/2D 雷达/4G；基础配置约 1,244–1,494 元，比三台全高配少约 0.11–0.14 万元（若领航加 Astra Pro 则少约 0.09–0.12 万元，若采购领航雷达则再减少；均不含调试工时）。PDoA 只补 2 个基站、复用现有标签，不需要再买 2 套完整套件。需要强调：这是“统一主控、主从分层编队”与“三台全高配”的比较；A 与 B 的硬件增量差主要来自 H743VIT6×3、RK3562×1、ESP32-C3×3、电源线束，约 400–600 元，真正差异是 B 多出 3–5 周的通信/路径协同开发与人手。")

    h1(doc, "6. 实施难度与进度")
    p(doc, "实施难度评级：中高（★★★★☆）。技术难点不是单个传感器，而是“H743 平台迁移 + 无线协议 + 路径跟踪 + 多车联调”四条线并行。建议按阶段门推进，先通信链路、再单从车、最后三车，避免一次性堆功能。")
    rows = [
        ("P0 · 第 1 周", "H743VIT6 工程 bring-up：CubeMX 时钟/引脚/SWD/USART1/2/3/UART4/USART6、PB12/PB13 软件 I2C；三车回归 PDoA 跟随与电机 I2C；RK3562 上电及 UART 联调", "2–3 天", "电气 + 感知", "中", "G0：0 Error/0 Warning；PDoA/电机回归通过；RK3562 串口连通；可回退 C8T6 方案 A"),
        ("P1 · 第 2 周", "ESP32-C3 刷 ESP-NOW 测试固件：领航广播/从车接收；PC 串口测延迟、丢包、距离", "3–5 天", "软件/云端 + 电气", "中", "G1：20–50 m 内丢包≤5%、延迟≤100 ms；不通过则回退 A"),
        ("P2 · 第 3 周", "H743 加 UART4 帧解析（FORM/STATUS/CMD），先只打印不接电机；领航车加 USART3 雷达解析（A5 60/AA 55/超时停车）；验证 CRC/seq/超时", "3–5 天", "软件 + 控制", "中", "G2：三车站点互收；500 ms/1 s 超时动作正确；领航雷达超时停车"),
        ("P3 · 第 4 周", "领航路径广播 + 单从车路径环形缓冲/纯追踪；架空轮子调参，再低速地面", "5–7 天", "控制/算法 + 机械", "中高", "G3：单从车路径跟踪误差≤0.3 m（建议值）"),
        ("P4 · 第 5 周", "双从车 + 前后测距/碰撞条/本地避障/领航等待/掉队 REJOIN；通信丢失和急停测试", "5–7 天", "控制 + 测试 + 软件", "高", "G4：三车不碰撞；断链停车≤500 ms；重捕回队尾"),
        ("P5 · 第 5–6 周", "三车地面长跑、负载/速度调参、演示与数据记录；领航 RK3562 日志/演示界面；整理立项/结题材料", "3–5 天", "全体", "中高", "G5：10 分钟连续运行、演示与验收记录"),
        ("合计", "——", "约 3–5 周 / 20–35 人日", "2–3 人并行 + 测试", "中高", "若 P1 不通过则转 A 保底，不继续消耗"),
    ]
    table(doc, ["阶段", "主要工作", "预计工期", "人力", "难度", "阶段门 / 备注"], rows, [2.1, 6.0, 2.1, 2.3, 1.0, 2.8], font_size=7.8)
    h2(doc, "6.1 建议分工（可按组会调整）")
    rows = [
        ("吴志雄", "总体协调/结构", "领航车雷达、ESP32/RK3562 安装位、三车 H743 与电源结构布置；组会推进与接口冻结"),
        ("李知炫", "电气/供电", "H743 电源/时钟/SWD、UART4 与 USART3 接线、ESP32/RK3562 供电与共地/天线；回归 I2C 驱动"),
        ("马自豪", "感知/控制", "PDoA 跟标、领航路径规划/避障（含 USART3 雷达）、从车路径/纯追踪/槽位/测距控制"),
        ("汪方娇", "软件/云端", "ESP32-C3 ESP-NOW 固件、FORM/STATUS/CMD 协议、RK3562 UART 上层接口/日志/APP"),
        ("宗泓邑", "测试/文档/安全", "阶段门测试、通信丢包/超时/急停/掉队重捕测试、数据记录与验收材料"),
    ]
    table(doc, ["成员", "主责", "本方案任务"], rows, [2.2, 3.0, 11.1], font_size=8.3, first_col_bold=True)
    note(doc, "前置条件：3 台可用教学底盘；3 块 H743VIT6 核心板/开发板；1 块 RK3562；3 块 ESP32-C3（或同兼容模块）；约 1 台实验室 2D 雷达；至少 15–20 m 直线/曲线测试场地；能完成 H743 平台迁移与回归，接受 3–5 周开发周期。")

    h1(doc, "7. 方案优点")
    for lead, txt in [
        ("真正的编队协同：", "有车间通信、领航路径广播、从车槽位跟随、状态互报和统一等待；不是三台各自追标签的“视觉纵队”。"),
        ("支持避障协同和掉队重捕：", "从车本地避障上报、领航减速等待；掉队后沿保存路径回追并用 PDoA 修正，回到队尾；复杂场地可用性明显优于 A。"),
        ("安全边界清晰：", "从车 500 ms 无 FORM 自动停车，领航 1 s 无 STATUS 减速/停车，急停最高优先级；无线丢包不会导致继续盲目跟随。"),
        ("统一主控、主从分层、成本可控：", "三车统一 H743VIT6 实时主控，领航车加 RK3562，每车 ESP32-C3；从车不复制 RK3562/Astra Pro/2D 雷达/4G，兼顾代码统一、性能余量与成本，三车总成本仍低于三台全高配。"),
        ("可扩展、匹配项目目标：", "领航车 RK3562 可自然接入 Astra Pro 视觉、语音、APP、4G、云端；从车保持轻量；申报书、答辩和结题都更容易讲清“编队协同”的创新点。"),
        ("可分阶段验证：", "H743 平台回归、ESP-NOW 双模块、单从车架空跟随、三车地面联调可以分开做，每步有阶段门和回退方案，不至于一次性失败。"),
    ]:
        bullet(doc, lead, txt)

    h1(doc, "8. 局限、风险与应对")
    h2(doc, "8.1 主要局限")
    for lead, txt in [
        ("开发量和周期大：", "需要新增 ESP-NOW 固件、UART 帧协议、路径缓冲/纯追踪、状态机、超时/重捕/避障协同；预计 3–5 周，至少 2–3 人并行。"),
        ("H743 平台迁移风险：", "C8T6 标准库代码需按 HAL 重写 USART/UART/软件 I2C/定时器；时钟、引脚、中断或 I2C 配置错误会导致电机不动、PDoA 失联或调试串口无输出；必须分模块 bring-up 并回归测试。"),
        ("无线链路不确定：", "ESP-NOW 受天线位置、电机干扰、场地遮挡和多车同时发帧影响；需要选信道、控制包长和发送频率，并实测丢包/延迟。"),
        ("路径跟随调参：", "纯追踪/槽位弧长的参数、速度限幅、转向响应需要多轮地面调试；从车在弯道/避让时可能偏离路径或压线。"),
        ("多车状态耦合：", "领航等待、从车避障、掉队重捕之间有较多状态组合；需要清晰状态机和阶段测试，避免死锁/振荡。"),
        ("PDoA 多基站同标签问题：", "与方案 A 一样，需验证多个基站绑定同一标签；从车 PDoA 主要作为重捕修正，不应影响主路径跟随。"),
        ("成本虽低但非零：", "基础增量比 A 多约 500–650 元（三块 H743VIT6 + 领航 RK3562 + ESP32-C3/电源线束），若采购雷达或 Astra Pro/4G 还会增加；更大的成本是 20–35 人日的开发调试时间。"),
    ]:
        bullet(doc, lead, txt)
    h2(doc, "8.2 风险与应对")
    rows = [
        ("H743 平台迁移/引脚/时钟错误导致跟随或电机失效", "P0 bring-up 失败，后续无法开始", "分模块 bring-up（SWD、时钟、USART1/2/3、UART4、USART6、PB12/PB13 软件 I2C）；保存 C8T6 工作版 hex；三车回归 PDoA 跟随/电机；失败可回退现有 C8T6 方案 A"),
        ("H743/RK3562 到货或供电/串口不匹配", "延期、重启、丢包", "下单前确认排针与电压；领航 48V→12V/5V DC-DC 留余量；共地；先串口环回测试，再装车"),
        ("ESP-NOW 丢包/延迟/距离不足", "编队抖动、等待/重捕失效", "20 Hz FORM + 10 Hz STATUS，短包≤32 B；CRC/seq；先双模块 PC 测；调信道/天线/供电；20–50 m 丢包≤5% 才进下一步"),
        ("从车路径跟踪跑偏/弯道压线", "队形散、碰撞风险", "架空轮先调纯追踪；速度限幅从 100–165 mm/s 逐级；前/后测距+碰撞条兜底；必要时领航减速/等待"),
        ("无线断链/领航丢失", "从车继续追、追尾或跑散", "从车 500 ms 无 FORM 停车；领航 1 s 无 STATUS 减速/停；急停最高；地面测试前强制检查超时"),
        ("掉队重捕失败", "从车回不了队尾", "先沿保存路径回追，再 PDoA 方位修正；限速；允许人工接管；P0–P4 逐步测试，不作为首次演示唯一功能"),
        ("进度延期", "结题/组会节点风险", "P0–P5 阶段门；第 2 周 G1 不通过立即回退方案 A 保底；关键路径并行（软件/电气/控制/测试）"),
        ("多基站同标签绑定/干扰", "从车重捕/领航跟标异常", "组会前用三基站一标签验证；失败则按 A 的多标签同步或分时方案；从车 PDoA 仅作辅助，不破坏路径跟随"),
        ("电机干扰 ESP32/RK3562 或供电不足", "随机重启/丢包", "ESP32 5V、RK3562 12V 独立供电+共地；天线远离电机线；加屏蔽/磁环（必要时）；先电机低速/静止测试，再全速"),
    ]
    table(doc, ["风险", "影响", "应对措施"], rows, [4.6, 4.0, 7.7], font_size=8.2)

    h1(doc, "9. 验收指标、适用条件与组会建议")
    h2(doc, "9.1 建议验收口径（组会确认）")
    for line in [
        "通信：20 Hz FORM / 10 Hz STATUS；三车在 20–50 m 场地内丢包率≤5%，端到端延迟≤100 ms（建议值，以实测记录为准）。",
        "单从车：架空轮阶段纯追踪可稳定跟踪；地面直道/弯道路径跟踪误差建议≤0.3 m；前后车距误差建议≤0.3 m（低速阶段）。",
        "三车：单纵队 1.5 m / 3.0 m 槽位；直道+弯道运行 10 分钟无碰撞、无急停误触发；三车顺序保持；领航可减速/等待。",
        "安全：急停有效；从车 500 ms 无 FORM 自动停车；领航 1 s 无 STATUS 减速/停车；碰撞条触发后停车。",
        "协同：领航障碍绕行后从车跟随新路径；从车掉队后可通过保存路径 + PDoA 修正回到队尾；通信丢失/恢复有明确状态。",
    ]:
        bullet(doc, "", line)
    h2(doc, "9.2 适用条件")
    for lead, txt in [
        ("建议选 B 的情况：", "项目目标包含真正编队协同、结题/评审需要创新点；距离节点至少 3–5 周；能安排 2–3 人并行；能准备 3 块 H743VIT6、1 块 RK3562、3 块 ESP32-C3 和 1 台雷达；愿意完成 H743 平台迁移并做回归。"),
        ("谨慎选 B 的情况：", "节点在 1–2 周内、无人手/无线模块、必须马上出三车演示；此时用 A 保底，并预留 H743/RK3562/ESP32-C3 安装位与 UART 规划，节点后再转 B。"),
    ]:
        bullet(doc, lead, txt)
    h2(doc, "9.3 组会建议")
    p(doc, "推荐把 B 作为最终方向方案：它真正回答了“车与车之间如何通信、如何形成编队”的问题，并且“三车统一 H743VIT6 + 领航车 RK3562 + 每车 ESP32-C3”的分层配置避免了从车重复高配。组会若接受 3–5 周周期，建议按 P0→P5 阶段门启动，并把“P1 双模块 ESP-NOW 测试通过”作为是否继续的硬门；若节点很紧，则先启动 A 的 2 个 PDoA 基站补货与三车绑定验证，同时并行准备 H743/RK3562/ESP32-C3，以 A 保底、B 为升级路径。")
    p(doc, "组会需要确认：① 是否接受 3–5 周开发周期和 2–3 人并行？② 是否确认“三车统一 H743VIT6 + 领航车增加 RK3562 + 三车 ESP32-C3（UART4）”的分层配置，从车不配 RK3562/Astra Pro/2D 雷达/4G？③ 是否有 3 块 H743VIT6、1 块 RK3562、3 块 ESP32-C3 的采购/借用渠道？④ 领航车是否可借用实验室 2D 雷达？⑤ 是否同意第 2 周 G1 不通过就回退方案 A？")
    comparison_table(doc, "B")
    decision_record(doc)

    path = os.path.join(OUT_DIR, "方案B-真实编队-阶段性选择方案书.docx")
    doc.save(path)
    return path


if __name__ == "__main__":
    p1 = make_pseudo()
    p2 = make_real()
    print(p1)
    print(p2)
