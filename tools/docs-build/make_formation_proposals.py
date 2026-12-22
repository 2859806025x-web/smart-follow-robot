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
    set_run_font(fp.add_run("组会讨论稿 · 2026-12-22　第 "), size=8, color=GRAY)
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
        ("方案编号 / 版本", code + " / V0.1（讨论稿）"),
        ("适用项目", "智能跟随运输机器人（三车单纵队）"),
        ("编制 / 日期", "项目组 / 2026-12-22"),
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
    note(doc, "说明：本方案书中的成本为按当前市场/已有询价整理的阶段性估算，最终以组会确认的配置和实际采购询价为准；工期为按现有 3 台 C8T6 教学底盘、1 套已验证 PDoA 跟随原型测算。")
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
        ("核心方法", "三车各自按 PDoA 跟同一个标签，设不同目标距离形成纵队", "1 领航 + 2 从车；ESP-NOW 通信；领航广播路径，从车按槽位弧长跟随"),
        ("车间通信", "无（车与车不通信）", "ESP32-C3 + ESP-NOW：FORM 20 Hz、STATUS 10 Hz、CMD 按需"),
        ("协同能力", "视觉上像纵队；无共享状态、无等待、无掉队重捕", "路径协同、状态互报、超时停车、避障协同、掉队 REJOIN"),
        ("新增硬件", "补 PDoA 套件/安全感知小件（按现有 1 套计，补 2 套）", "在 A 基础上加 ESP32-C3×3、USART3 接线、线束；领航雷达可借用"),
        ("增量成本", "约 0.09–0.11 万元（已有 PDoA/传感器可冲减）", "基础约 0.10–0.12 万元；采购雷达 +0.04 万元；加 RK3562 +0.02 万元"),
        ("开发周期", "约 1–2 周", "约 3–5 周"),
        ("实施难度", "低（★★☆☆☆）", "中高（★★★★☆）"),
        ("适合场景", "保底演示、快速采集三车队形/间距数据、时间不足时", "最终方向、真编队/结题/评审、可接受 3–5 周并行开发"),
        ("主要风险", "不是真编队；评审质疑；多基站同标签绑定需验证", "无线丢包/路径跟踪/引脚迁移/进度风险；需设阶段门与回退"),
    ]
    table(doc, ["维度", "方案 A：伪编队", "方案 B：真实编队"], rows, [2.5, 6.9, 6.9], font_size=8.4, first_col_bold=True)
    note(doc, "成本口径：不含已有底盘、C8T6、F103RCT6 驱动板、电机/电池及已有 1 套 PDoA；B 基础不含领航雷达采购/RK3562。与三台全高配（单台约 870 元、三台约 2,610 元）相比，B 仅领航车按需高配，预计可少投入约 1,700 元（估算，不含调试工时）。")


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
            "优点：真正的编队协同；支持避障等待、掉队 REJOIN、状态互报和多车扩展；从车不复制 H743/RK3562/雷达/视觉，主从轻量配置，符合申报书“共享感知 + 协同编队”。",
            "成本：基础增量约 0.10–0.12 万元；采购雷达 +0.04 万元；加 RK3562 +0.02 万元；与三台全高配相比，仅领航车按需上高配，从车轻量化可省约 0.17 万元（估算）。",
            "实施难度：中高（★★★★☆）；预计 3–5 周 / 20–35 人日，需 2–3 人并行；关键是先做 I2C 引脚迁移回归和 ESP-NOW 双模块通信测试。",
            "组会建议：若目标包含“真正编队/结题/评审”，优先选 B；若节点在 2 周内，可用 A 保底并同步启动 B 的通信模块采购与接口预留；B 设阶段门，无线链路不通过则回退 A。",
        ],
    )
    common_baseline(doc)
    h2(doc, "1.1 方案定位与当前基线的衔接")
    p(doc, "方案 B 把三车从“各自跟标”升级为“领航—跟随”的真实编队：领航车负责跟随人员标签、路径规划和障碍检测，2 台从车只负责按领航路径与槽位跟随、保持车距、本地避障，并把自己的状态回报给领航车。三台车都保留 PDoA，但角色不同：领航车用 PDoA 跟人；从车用 PDoA 作为掉队后的全局方位/距离修正，不再各自独立追同一标签。")
    p(doc, "本方案不改动项目的总体 8 周方向，只把“编队通信与协同”作为其中一条可独立推进、可设阶段门的子线；后续视觉、语音、APP、云端、4G 与新底盘按原计划接入。")

    h1(doc, "2. 系统架构与工作流程")
    h2(doc, "2.1 硬件架构")
    bullet(doc, "领航车（1 号车）：", "C8T6 主控 + F103RCT6 四路驱动板 + 轮毂电机；PDoA 基站（USART2）跟标签；2D 激光雷达（实验室已有，可借用）探路；前向安全测距/碰撞条 + 急停；ESP32-C3（USART3）负责 ESP-NOW 广播 FORM/CMD。")
    bullet(doc, "从车 1/2（2、3 号车）：", "C8T6 + F103RCT6 + 电机；PDoA（USART2，保留）；前/后测距（ToF/超声）+ 碰撞条 + 急停；ESP32-C3（USART3）负责接收 FORM、发送 STATUS。从车不配 H743/RK3562/相机/激光雷达。")
    bullet(doc, "无线链路：", "3 块 ESP32-C3 使用 ESP-NOW；领航广播 FORM（20 Hz），从车回报 STATUS（10 Hz），领航按需广播 CMD；每包带序号、CRC8 和帧头；所有模块共地、3.3 V 逻辑。")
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
    h2(doc, "2.3 引脚迁移与接线要求")
    p(doc, "当前 C8T6 的 PB10/PB11 被驱动板软件 I2C 占用，无法直接给 ESP32-C3 用 USART3。方案 B 必须先把软件 I2C 移到 PB6/PB7，释放 PB10/PB11：")
    rows = [
        ("PDoA 数据", "USART2_RX = PA3 / USART2_TX = PA2", "PDoA 基站 TX2/RX2（交叉）", "仅 RX 需用于接收；按现有接线保持"),
        ("调试串口", "USART1_TX = PA9 / USART1_RX = PA10", "USB-TTL RXD/TXD（交叉），GND 共地", "用于打印状态/日志；下载仍走 BOOT0/板载 USB"),
        ("驱动板 I2C（改后）", "PB6 = SCL / PB7 = SDA", "F103RCT6 四路驱动板 I2C", "修改 `bsp_motor_usart.c`：GPIO_Pin_10/11→6/7，`scl_high/low`、`sda_high/low/read` 与初始化同步改；改完先回归 PDoA 跟随"),
        ("ESP32-C3 通信", "USART3_TX = PB10 / USART3_RX = PB11", "ESP32-C3 RX/TX（交叉）", "115200 8N1；3.3 V 逻辑；共地；ESP32 侧用 UART1 或自定义 UART 引脚，避免占用 USB 下载口"),
        ("ESP32 供电", "5 V / GND", "车内 5 V 电源 + 共地", "建议 5 V 进 ESP32-C3 开发板，避免电机启停造成欠压；天线远离电机线/金属件"),
        ("安全传感器", "空闲 GPIO/ADC（组会确定）", "前/后 ToF 或超声、碰撞条", "具体引脚待电机 I2C 迁移后统一分配；急停用独立硬件回路/最高优先级中断"),
    ]
    table(doc, ["信号", "C8T6 引脚", "连接对象", "说明 / 注意事项"], rows, [2.5, 4.2, 4.1, 5.5], font_size=8.1, first_col_bold=True)
    note(doc, "引脚迁移是本方案 P0 阶段门：只改软件 I2C 引脚并物理改线，先不接 ESP32；回归现有 PDoA 跟随 0 Error / 0 Warning 且地面跟随正常，再进入无线开发，避免同时引入太多变量。")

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
    p(doc, "方案 B 采用“主从轻量”配置：领航车承担跟人、探路和路径广播；从车只保留跟随执行与本地安全。三台车均保留 PDoA 以支持掉队回收，但不让从车独立追标。")
    rows = [
        ("角色", "1 号车：领航（Leader）", "2 号车：从车 1", "3 号车：从车 2"),
        ("主控 / 底盘", "C8T6 + 教学四轮底盘（阶段一）；后续可按需升级 H743VIT6", "C8T6 + 教学四轮底盘", "C8T6 + 教学四轮底盘"),
        ("电机驱动", "F103RCT6 四路驱动板，软件 I2C（PB6/PB7）", "同左", "同左"),
        ("PDoA 定位", "基站 ×1（USART2），跟人员标签", "基站 ×1（USART2），掉队修正/全局方位参考", "基站 ×1（USART2），同从车 1"),
        ("车间通信", "ESP32-C3（USART3）：广播 FORM/CMD，接收 STATUS", "ESP32-C3（USART3）：接收 FORM，发 STATUS", "ESP32-C3（USART3）：同从车 1"),
        ("安全感知", "前向超声/ToF + 碰撞条 + 急停；2D 雷达（实验室借用）", "前/后 ToF 或超声 + 碰撞条 + 急停", "前/后 ToF 或超声 + 碰撞条 + 急停"),
        ("软件功能", "PDoA 跟标、路径规划/避障、FORM/CMD、状态汇总与等待逻辑", "路径缓冲、纯追踪、槽位弧长、前/后测距、本地避障、STATUS、REJOIN", "同从车 1；槽位弧长更大"),
        ("可选高配", "后续按需加 RK3562 + Astra Pro/4G，用于视觉/语音/云端", "不配 H743/RK3562/相机/雷达（保持轻量）", "不配 H743/RK3562/相机/雷达（保持轻量）"),
        ("目标槽位（建议）", "领航基准", "领航后方 1.5 m（可调）", "领航后方 3.0 m（可调，距从车 1 约 1.5 m）"),
    ]
    table(doc, ["配置项", "1 号车（领航）", "2 号车（从车 1）", "3 号车（从车 2）"], rows, [2.5, 5.0, 4.4, 4.4], font_size=7.9, first_col_bold=True)
    note(doc, "阶段一不强制上 H743VIT6/RK3562/Astra Pro：先用 C8T6 跑通三车编队与安全闭环，后续需要视觉/语音/4G 时再给领航车升级。若按申报书最终形态配置，领航车可升级 H743VIT6 + RK3562/3568 + 相机，从车保持 C8T6 + ESP32-C3 + PDoA + 安全传感器的轻量结构。")

    h = h1(doc, "5. 成本预期")
    h.paragraph_format.page_break_before = True
    p(doc, "以下为方案 B 基础配置（3 台车均已有教学底盘/C8T6/F103RCT6 驱动板，已有 1 套 PDoA，领航车借用实验室 2D 雷达）的增量成本估算。ESP32-C3 与安全小件为市场估算价，最终以实际采购询价为准。")
    rows = [
        ("1", "PDoA 跟随套件（补足 3 台）", "2 套", "271 元", "542 元", "三台均保留 PDoA；已有 3 套时为 0"),
        ("2", "ESP32-C3 模块（含排针/天线）", "3 块", "20–30 元", "60–90 元", "每车 1 块；可用现有 USB-TTL 下载；无线 2.4 GHz"),
        ("3", "前/后测距 + 碰撞条 + 支架", "3 台", "100–150 元", "300–450 元", "领航前向 + 从车前/后；已有库存可冲减"),
        ("4", "线材、接插件、固定件、电源线", "1 批", "80–120 元", "80–120 元", "UART 线、共地、5V 供电、天线固定"),
        ("5", "领航 2D 激光雷达", "1 台", "0 元（借用）", "0 元", "实验室已有；若采购按约 400 元计"),
        ("6", "领航 RK3562（可选，阶段一不强求）", "1 块", "199.9 元", "—", "后续视觉/语音/4G 时再上；不计入基础合计"),
        ("7", "基础合计（不含雷达采购/RK3562）", "—", "—", "约 982–1,202 元", "约 0.10–0.12 万元；不含已有底盘/主控/驱动板/电机/电池"),
        ("8", "若采购领航雷达", "1 台", "约 400 元", "约 1,382–1,602 元", "约 0.14–0.16 万元"),
        ("9", "若加领航 RK3562", "1 块", "199.9 元", "约 1,182–1,402 元", "约 0.12–0.14 万元；基础 + RK3562"),
        ("10", "若雷达 + RK3562 都上", "—", "—", "约 1,582–1,802 元", "约 0.16–0.18 万元"),
    ]
    table(doc, ["序号", "项目", "数量", "单价", "小计", "说明 / 假设"], rows, [1.0, 4.2, 1.2, 2.0, 3.0, 4.9], font_size=7.9)
    note(doc, "成本口径：不含已有 3 台教学底盘、C8T6、F103RCT6 驱动板、电机与电池，不含已有的 1 套 PDoA，不含 PC/串口工具、备件与调试工时；价格为 2026-12 参考价/估算，最终以询价为准。若需新购 3 套 PDoA，基础合计再加 271 元（约 0.13–0.15 万元）。")
    h2(doc, "5.1 与“三台全高配”对比的省钱逻辑")
    p(doc, "如果三台车都按申报书最终高配（H743VIT6 核心板 84.41 元 + RK3562 主板 199.9 元 + Astra Pro 相机 185.91 元 + 2D 雷达约 400 元）粗略估算，单台高配增量约 870 元、三台约 2,610 元。方案 B 只在领航车按需上高配，从车保持 C8T6 + PDoA + ESP32-C3 + 安全传感器的轻量配置，可少重复投入两台从车的高配，预计少投入约 1,700 元（不含调试工时）。需要强调：这是“主从轻量编队 vs 三台全高配”的比较，不是“方案 B 比方案 A 贵很多”的理由——A 与 B 的硬件增量差主要就是 ESP32-C3 和线束约 100–200 元，真正差异是 B 多出 3–5 周的通信/路径协同开发与人手。")

    h1(doc, "6. 实施难度与进度")
    p(doc, "实施难度评级：中高（★★★★☆）。技术难点不是单个传感器，而是“引脚迁移 + 无线协议 + 路径跟踪 + 多车联调”四条线并行。建议按阶段门推进，先通信链路、再单从车、最后三车，避免一次性堆功能。")
    rows = [
        ("P0 · 第 1 周", "软件 I2C 从 PB10/PB11 迁到 PB6/PB7；改 bsp_motor_usart.c；三台各自回归 PDoA 跟随与急停", "2–3 天", "电气 + 感知", "低", "G0：0 Error/0 Warning；地面跟随不退化；可回滚"),
        ("P1 · 第 2 周", "ESP32-C3 刷 ESP-NOW 测试固件：领航广播/从车接收；PC 串口测延迟、丢包、距离", "3–5 天", "软件/云端 + 电气", "中", "G1：20–50 m 内丢包≤5%、延迟≤100 ms；不通过则回退 A"),
        ("P2 · 第 3 周", "C8T6 加 USART3 驱动和帧解析；先只打印 FORM/STATUS，不接电机；验证 CRC/seq/超时", "3–5 天", "软件 + 控制", "中", "G2：三车站点互收；500 ms/1 s 超时动作正确"),
        ("P3 · 第 4 周", "领航路径广播 + 单从车路径环形缓冲/纯追踪；架空轮子调参，再低速地面", "5–7 天", "控制/算法 + 机械", "中高", "G3：单从车路径跟踪误差≤0.3 m（建议值）"),
        ("P4 · 第 5 周", "双从车 + 前后测距/碰撞条/本地避障/领航等待/掉队 REJOIN；通信丢失和急停测试", "5–7 天", "控制 + 测试 + 软件", "高", "G4：三车不碰撞；断链停车≤500 ms；重捕回队尾"),
        ("P5 · 第 5–6 周", "三车地面长跑、负载/速度调参、演示与数据记录；整理立项/结题材料", "3–5 天", "全体", "中高", "G5：10 分钟连续运行、演示与验收记录"),
        ("合计", "——", "约 3–5 周 / 20–35 人日", "2–3 人并行 + 测试", "中高", "若 P1 不通过则转 A 保底，不继续消耗"),
    ]
    table(doc, ["阶段", "主要工作", "预计工期", "人力", "难度", "阶段门 / 备注"], rows, [2.1, 6.0, 2.1, 2.3, 1.0, 2.8], font_size=7.8)
    h2(doc, "6.1 建议分工（可按组会调整）")
    rows = [
        ("吴志雄", "总体协调/结构", "领航车雷达与 ESP32 安装位、结构与线束布置；组会推进与接口冻结"),
        ("李知炫", "电气/供电", "I2C 迁 PB6/PB7、USART3 接线、ESP32 供电/共地/天线位置；回归 I2C 驱动"),
        ("马自豪", "感知/控制", "PDoA 跟标、领航路径规划/避障、从车路径缓冲与纯追踪、槽位/测距控制"),
        ("汪方娇", "软件/云端", "ESP32-C3 ESP-NOW 固件、FORM/STATUS/CMD 协议、日志/上位机/APP 接口"),
        ("宗泓邑", "测试/文档/安全", "阶段门测试、通信丢包/超时/急停/掉队重捕测试、数据记录与验收材料"),
    ]
    table(doc, ["成员", "主责", "本方案任务"], rows, [2.2, 3.0, 11.1], font_size=8.3, first_col_bold=True)
    note(doc, "前置条件：3 台可用教学底盘；3 块 ESP32-C3（或同兼容模块）；约 1 台实验室 2D 雷达；至少 15–20 m 直线/曲线测试场地；能接受 PB10/PB11 引脚迁移与 3–5 周开发周期。")

    h1(doc, "7. 方案优点")
    for lead, txt in [
        ("真正的编队协同：", "有车间通信、领航路径广播、从车槽位跟随、状态互报和统一等待；不是三台各自追标签的“视觉纵队”。"),
        ("支持避障协同和掉队重捕：", "从车本地避障上报、领航减速等待；掉队后沿保存路径回追并用 PDoA 修正，回到队尾；复杂场地可用性明显优于 A。"),
        ("安全边界清晰：", "从车 500 ms 无 FORM 自动停车，领航 1 s 无 STATUS 减速/停车，急停最高优先级；无线丢包不会导致继续盲目跟随。"),
        ("主从轻量、成本可控：", "领航车承担 PDoA/雷达/路径规划；从车只保留 C8T6 + 驱动 + PDoA + ESP32-C3 + 安全传感器，不复制 H743/RK3562/相机/雷达，三车总成本远低于三台全高配。"),
        ("可扩展、匹配项目目标：", "后续可自然接入 H743VIT6/RK3562/Astra Pro/语音/APP/4G/云端；从车保持轻量；申报书、答辩和结题都更容易讲清“编队协同”的创新点。"),
        ("可分阶段验证：", "引脚回归、ESP-NOW 双模块、单从车架空跟随、三车地面联调可以分开做，每步有阶段门和回退方案，不至于一次性失败。"),
    ]:
        bullet(doc, lead, txt)

    h1(doc, "8. 局限、风险与应对")
    h2(doc, "8.1 主要局限")
    for lead, txt in [
        ("开发量和周期大：", "需要新增 ESP-NOW 固件、UART 帧协议、路径缓冲/纯追踪、状态机、超时/重捕/避障协同；预计 3–5 周，至少 2–3 人并行。"),
        ("引脚迁移风险：", "软件 I2C 从 PB10/PB11 改到 PB6/PB7 会动到当前已经调通的驱动板链路；若改脚/接线错误会导致电机不动或跟随退化，必须做回归测试。"),
        ("无线链路不确定：", "ESP-NOW 受天线位置、电机干扰、场地遮挡和多车同时发帧影响；需要选信道、控制包长和发送频率，并实测丢包/延迟。"),
        ("路径跟随调参：", "纯追踪/槽位弧长的参数、速度限幅、转向响应需要多轮地面调试；从车在弯道/避让时可能偏离路径或压线。"),
        ("多车状态耦合：", "领航等待、从车避障、掉队重捕之间有较多状态组合；需要清晰状态机和阶段测试，避免死锁/振荡。"),
        ("PDoA 多基站同标签问题：", "与方案 A 一样，需验证多个基站绑定同一标签；从车 PDoA 主要作为重捕修正，不应影响主路径跟随。"),
        ("成本虽低但非零：", "基础增量比 A 多约 100–200 元（ESP32-C3 + 线束），若采购雷达或 RK3562 还会增加；更大的成本是 20–35 人日的开发调试时间。"),
    ]:
        bullet(doc, lead, txt)
    h2(doc, "8.2 风险与应对")
    rows = [
        ("I2C 改脚导致现有跟随/电机失效", "P0 回归失败，后续无法开始", "只改 PB6/PB7 两脚并物理改线；先不接 ESP32；保存工作版 hex；逐台回归；失败立即回滚到 PB10/PB11"),
        ("ESP-NOW 丢包/延迟/距离不足", "编队抖动、等待/重捕失效", "20 Hz FORM + 10 Hz STATUS，短包≤32 B；CRC/seq；先双模块 PC 测；调信道/天线/供电；20–50 m 丢包≤5% 才进下一步"),
        ("从车路径跟踪跑偏/弯道压线", "队形散、碰撞风险", "架空轮先调纯追踪；速度限幅从 100–165 mm/s 逐级；前/后测距+碰撞条兜底；必要时领航减速/等待"),
        ("无线断链/领航丢失", "从车继续追、追尾或跑散", "从车 500 ms 无 FORM 停车；领航 1 s 无 STATUS 减速/停；急停最高；地面测试前强制检查超时"),
        ("掉队重捕失败", "从车回不了队尾", "先沿保存路径回追，再 PDoA 方位修正；限速；允许人工接管；P0–P4 逐步测试，不作为首次演示唯一功能"),
        ("进度延期", "结题/组会节点风险", "P0–P5 阶段门；第 2 周 G1 不通过立即回退方案 A 保底；关键路径并行（软件/电气/控制/测试）"),
        ("多基站同标签绑定/干扰", "从车重捕/领航跟标异常", "组会前用三基站一标签验证；失败则按 A 的多标签同步或分时方案；从车 PDoA 仅作辅助，不破坏路径跟随"),
        ("电机干扰 ESP32/供电不足", "随机重启/丢包", "ESP32 5V 独立供电+共地；天线远离电机线；加屏蔽/磁环（必要时）；先电机低速/静止测试，再全速"),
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
        ("建议选 B 的情况：", "项目目标包含真正编队协同、结题/评审需要创新点；距离节点至少 3–5 周；能安排 2–3 人并行；能采购/借用 3 块 ESP32-C3 和 1 台雷达；愿意完成 PB6/PB7 引脚迁移并做回归。"),
        ("谨慎选 B 的情况：", "节点在 1–2 周内、无人手/无线模块、必须马上出三车演示；此时用 A 保底，并预留 ESP32-C3 安装位/USART3 引脚规划，节点后再转 B。"),
    ]:
        bullet(doc, lead, txt)
    h2(doc, "9.3 组会建议")
    p(doc, "推荐把 B 作为最终方向方案：它真正回答了“车与车之间如何通信、如何形成编队”的问题，并且主从轻量配置避免了从车重复高配。组会若接受 3–5 周周期，建议按 P0→P5 阶段门启动，并把“P1 双模块 ESP-NOW 测试通过”作为是否继续的唯一硬门；若节点很紧，则先启动 A 的两套 PDoA 补货与三车绑定验证，同时并行采购 ESP32-C3、预留安装位，以 A 保底、B 为升级路径。")
    p(doc, "组会需要确认：① 是否接受 3–5 周开发周期和 2–3 人并行？② 是否同意把软件 I2C 从 PB10/PB11 迁到 PB6/PB7？③ 是否有 3 块 ESP32-C3 的采购/借用渠道？④ 领航车是否可借用实验室 2D 雷达？⑤ 是否同意第 2 周 G1 不通过就回退方案 A？")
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
