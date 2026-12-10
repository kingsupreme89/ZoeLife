"""Build ZoeLife-Guide.pdf from guide.md (same folder).

Run from the mod folder:  python -I docs\\make_guide_pdf.py
Handles: # / ## / ### headings, paragraphs, - bullets, 1. numbered lists, simple pipe tables,
**bold**, `code`. The first line "Last updated: ..." goes on the title page.
"""
import re
import sys
from pathlib import Path

from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import LETTER
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import inch
from reportlab.platypus import (ListFlowable, ListItem, PageBreak, Paragraph, SimpleDocTemplate, Spacer, Table,
                                TableStyle, KeepTogether)

HERE = Path(__file__).resolve().parent
SRC = HERE / "guide.md"
OUT = HERE / "ZoeLife-Guide.pdf"

ACCENT = colors.HexColor("#1f7a3a")
DARK = colors.HexColor("#1b1b1f")
GREY = colors.HexColor("#5b5b66")
ROW = colors.HexColor("#f2f4f3")

ss = getSampleStyleSheet()
BODY = ParagraphStyle("Body", parent=ss["Normal"], fontName="Helvetica", fontSize=13.5, leading=18.5,
                      textColor=DARK, spaceAfter=6)
H1 = ParagraphStyle("H1", parent=BODY, fontName="Helvetica-Bold", fontSize=25, leading=30, textColor=ACCENT,
                    spaceBefore=4, spaceAfter=10)
H2 = ParagraphStyle("H2", parent=BODY, fontName="Helvetica-Bold", fontSize=20, leading=25, textColor=ACCENT,
                    spaceBefore=14, spaceAfter=8)
H3 = ParagraphStyle("H3", parent=BODY, fontName="Helvetica-Bold", fontSize=16, leading=20, textColor=DARK,
                    spaceBefore=10, spaceAfter=5)
CELL = ParagraphStyle("Cell", parent=BODY, fontSize=12, leading=15.5, spaceAfter=0)
CELLH = ParagraphStyle("CellH", parent=CELL, fontName="Helvetica-Bold", textColor=colors.white)
TITLE = ParagraphStyle("Title", parent=BODY, fontName="Helvetica-Bold", fontSize=34, leading=40,
                       alignment=TA_CENTER, textColor=ACCENT)
SUB = ParagraphStyle("Sub", parent=BODY, fontSize=15, leading=20, alignment=TA_CENTER, textColor=DARK)
SMALL = ParagraphStyle("Small", parent=BODY, fontSize=12, leading=16, alignment=TA_CENTER, textColor=GREY)


def inline(text):
    """Markdown inline -> reportlab mini-HTML."""
    text = text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"`(.+?)`", r'<font face="Courier">\1</font>', text)
    return text


def make_table(rows, width):
    header, body = rows[0], rows[1:]
    data = [[Paragraph(inline(c), CELLH) for c in header]] + [[Paragraph(inline(c), CELL) for c in r] for r in body]
    n = len(header)
    # Give longer columns more room: weight by the longest text in each column.
    lens = [max(len(r[i]) if i < len(r) else 0 for r in rows) for i in range(n)]
    lens = [min(max(l, 8), 70) for l in lens]
    tot = sum(lens)
    widths = [width * l / tot for l in lens]
    for r in data:
        while len(r) < n:
            r.append(Paragraph("", CELL))
    t = Table(data, colWidths=widths, repeatRows=1)
    style = [
        ("BACKGROUND", (0, 0), (-1, 0), ACCENT),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#c9cfcc")),
        ("LEFTPADDING", (0, 0), (-1, -1), 5),
        ("RIGHTPADDING", (0, 0), (-1, -1), 5),
        ("TOPPADDING", (0, 0), (-1, -1), 3),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
    ]
    for i in range(1, len(data)):
        if i % 2 == 0:
            style.append(("BACKGROUND", (0, i), (-1, i), ROW))
    t.setStyle(TableStyle(style))
    return t


def split_row(line):
    line = line.strip()
    if line.startswith("|"):
        line = line[1:]
    if line.endswith("|"):
        line = line[:-1]
    return [c.strip() for c in line.split("|")]


def parse(md, width):
    lines = md.splitlines()
    updated, title = "", "Player Guide"
    if lines and lines[0].lower().startswith("last updated:"):
        updated = lines.pop(0).strip()
    story, para, i = [], [], 0

    def flush_para():
        if para:
            story.append(Paragraph(inline(" ".join(para)), BODY))
            para.clear()

    while i < len(lines):
        line = lines[i]
        s = line.strip()
        if not s:
            flush_para()
            i += 1
            continue
        if s.startswith("# "):
            flush_para()
            title = s[2:].strip()  # the H1 is the title page; not repeated in the body
            i += 1
            continue
        if s.startswith("### "):
            flush_para()
            story.append(Paragraph(inline(s[4:]), H3))
            i += 1
            continue
        if s.startswith("## "):
            flush_para()
            story.append(Paragraph(inline(s[3:]), H2))
            i += 1
            continue
        if s.startswith("|"):
            flush_para()
            rows = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                cells = split_row(lines[i])
                if not all(re.fullmatch(r":?-{2,}:?", c) for c in cells if c):
                    rows.append(cells)
                i += 1
            if rows:
                story.append(make_table(rows, width))
                story.append(Spacer(1, 8))
            continue
        m_b = re.match(r"^[-*] (.*)", s)
        m_n = re.match(r"^(\d+)\. (.*)", s)
        if m_b or m_n:
            flush_para()
            numbered = bool(m_n)
            items = []
            while i < len(lines):
                t = lines[i].strip()
                mb, mn = re.match(r"^[-*] (.*)", t), re.match(r"^(\d+)\. (.*)", t)
                if numbered and mn:
                    items.append(mn.group(2))
                elif not numbered and mb:
                    items.append(mb.group(1))
                elif t and items and not (mb or mn or t.startswith("|") or t.startswith("#")):
                    items[-1] += " " + t  # wrapped continuation line
                else:
                    break
                i += 1
            lf = ListFlowable(
                [ListItem(Paragraph(inline(x), BODY), leftIndent=16) for x in items],
                bulletType="1" if numbered else "bullet", start="1" if numbered else None,
                bulletFontName="Helvetica-Bold" if numbered else "Helvetica", bulletFontSize=13 if numbered else 10,
                bulletColor=ACCENT, leftIndent=16,
            ) if numbered else ListFlowable(
                [ListItem(Paragraph(inline(x), BODY), leftIndent=14) for x in items],
                bulletType="bullet", start="•", bulletFontSize=11.5, bulletColor=ACCENT, leftIndent=14,
            )
            story.append(lf)
            continue
        para.append(s)
        i += 1
    flush_para()
    return title, updated, story


def title_page(title, updated):
    main, _, rest = title.partition(":")
    out = [Spacer(1, 2.2 * inch), Paragraph(inline(main.strip()), TITLE), Spacer(1, 14)]
    if rest:
        out.append(Paragraph(inline(rest.strip()), SUB))
    out += [Spacer(1, 10),
            Paragraph("A plain-English guide to the ZoeLife mod for GTA VI on PC", SMALL),
            Spacer(1, 2.4 * inch)]
    if updated:
        out.append(Paragraph(inline(updated), SMALL))
    out.append(PageBreak())
    return out


def on_page(canvas, doc):
    if doc.page == 1:
        return
    canvas.saveState()
    canvas.setFont("Helvetica", 8.5)
    canvas.setFillColor(GREY)
    w, _ = LETTER
    canvas.drawString(doc.leftMargin, 0.5 * inch, "The Come Up: ZoeLife Player Guide")
    canvas.drawRightString(w - doc.rightMargin, 0.5 * inch, f"Page {doc.page}")
    canvas.setStrokeColor(colors.HexColor("#d5d9d7"))
    canvas.line(doc.leftMargin, 0.65 * inch, w - doc.rightMargin, 0.65 * inch)
    canvas.restoreState()


def main():
    md = SRC.read_text(encoding="utf-8")
    doc = SimpleDocTemplate(str(OUT), pagesize=LETTER, leftMargin=0.8 * inch, rightMargin=0.8 * inch,
                            topMargin=0.8 * inch, bottomMargin=0.9 * inch,
                            title="The Come Up: ZoeLife Player Guide", author="ZoeLife mod")
    title, updated, story = parse(md, doc.width)
    doc.build(title_page(title, updated) + story, onFirstPage=on_page, onLaterPages=on_page)
    print(f"Wrote {OUT} ({OUT.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
