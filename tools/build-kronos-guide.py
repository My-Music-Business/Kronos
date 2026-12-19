#!/usr/bin/env python3
"""Build the illustrated Kronos user guide PDF from guide/kronos-user-guide.md.

Requires reportlab and Pillow. No network, and Kronos itself is never run.

    python3 tools/build-kronos-guide.py

Writes output/pdf/Kronos User Guide.pdf and, beside it, Kronos User Guide.sha256
(64 lowercase hex characters, no newline), which the release scripts check.

The text is one Markdown file split into pages by <!-- page -->. Every page must
fit: the build stops if a chapter starts on a different page from the one planned.

To swap a screenshot, change its file name in IMAGES. Crops and pins are fractions,
so a 600 px or a 1200 px capture of the same view needs no other change.
"""
from pathlib import Path
from xml.sax.saxutils import escape
import argparse
import hashlib
import math
import re

from PIL import Image
from reportlab.lib.colors import HexColor
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Flowable, PageBreak, Paragraph, SimpleDocTemplate, Spacer, Table, TableStyle

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('--output', type=Path, default=ROOT / 'output/pdf/Kronos User Guide.pdf')
parser.add_argument('--draft', action='store_true', help='report pages that overflow instead of stopping; writes no checksum')
parser.add_argument('--no-checksum', action='store_true', help='do not write the .sha256 file')
args = parser.parse_args()

VERSION = '2.1.0 BETA'
EDITION = 'DECEMBER 2026'
SOURCE = ROOT / 'guide/kronos-user-guide.md'
ASSETS = ROOT / 'guide/assets'
FONTS = ROOT / 'Resources/fonts'

for name, file in [('Sans', 'SourceSans3-Regular.ttf'), ('Semi', 'SourceSans3-Semibold.ttf'),
                   ('Bold', 'SourceSans3-Bold.ttf'), ('Mono', 'JetBrainsMono-Regular.ttf'),
                   ('MonoMedium', 'JetBrainsMono-Medium.ttf'), ('MonoLight', 'JetBrainsMono-Light.ttf')]:
    pdfmetrics.registerFont(TTFont(name, FONTS / file))
pdfmetrics.registerFontFamily('Sans', normal='Sans', bold='Semi', italic='Sans', boldItalic='Semi')

W, H, M = 595.276, 841.89, 47
CW = W - 2 * M

# Kronos's dark theme, from Source/LookAndFeel.cpp.
GROUND = HexColor('#0b0c0c')
SURFACE = HexColor('#101212')
RAISED = HexColor('#161919')
LINE = HexColor('#343737')
TEXT = HexColor('#eeece9')
MUTED = HexColor('#b2b3b1')
FAINT = HexColor('#8f918f')
ACCENT = HexColor('#ef593d')
CTA = HexColor('#bc321e')
TRACK = HexColor('#1f2323')
LINK = '#f38a74'  # the accent, lightened so small link text reads on the ground

style = {
    'body': ParagraphStyle('body', fontName='Sans', fontSize=10.8, leading=14.7, textColor=TEXT, spaceAfter=9),
    'h1': ParagraphStyle('h1', fontName='Sans', fontSize=30, leading=32.5, textColor=TEXT, spaceAfter=17),
    'h2': ParagraphStyle('h2', fontName='Semi', fontSize=14, leading=17.5, textColor=TEXT, spaceBefore=9, spaceAfter=7, keepWithNext=True),
    'cell': ParagraphStyle('cell', fontName='Sans', fontSize=10, leading=12.8, textColor=TEXT),
    'cellhead': ParagraphStyle('cellhead', fontName='Mono', fontSize=8, leading=11, textColor=MUTED),
    'bullet': ParagraphStyle('bullet', fontName='Sans', fontSize=10.8, leading=14.7, textColor=TEXT, leftIndent=16, firstLineIndent=-12, spaceAfter=7),
    'note': ParagraphStyle('note', fontName='Semi', fontSize=10.6, leading=14.5, textColor=TEXT),
    'caption': ParagraphStyle('caption', fontName='Sans', fontSize=8.8, leading=11.5, textColor=MUTED, spaceAfter=11),
    'contents': ParagraphStyle('contents', fontName='Sans', fontSize=9.6, leading=12.8, textColor=TEXT),
}

# One line per screenshot. Change a file name here to swap a capture.
# The names follow Kronos's snapshot tool (<view>-1200.png).
IMAGES = {
    'main': 'dark-tracking-1200.png',
    'menu': 'auto-menu-1200.png',
    'light': 'light-menu-1200.png',
    'backup': 'backup-1200.png',
    'restore': 'restore-confirm-1200.png',
    'activation': 'activate-1200.png',
    'licence': 'licence-1200.png',
    'update': 'update-sheet-1200.png',
    'report': 'report-1200.png',      
}


def window(x, y, w, h):
    """A crop given in the editor's own 600 x 450 layout units, as fractions of the image."""
    return [x / 600, y / 450, w / 600, h / 450]


# key: (image, crop as fractions of the image or None, pins, caption, tallest it may be drawn in points)
# A pin is (number, x, y[, side]) with x and y as fractions of the crop, from its top left.
# side is 'up', 'down', 'left' or 'right': where the badge sits relative to the point.
FIGURES = {
    'interface': ('main', None,
                  [(1, .665, .062, 'left'), (2, .192, .175, 'up'), (3, .357, .178, 'left'), (4, .357, .443, 'left'),
                   (5, .050, .613, 'left'), (6, .711, .613, 'left')],
                  'The Kronos window with the clock running.', 300),
    'header': ('main', window(300, 0, 300, 56),
               [(1, .49, .82, 'down'), (2, .747, .82, 'down'), (3, .893, .82, 'down')],
               'The right side of the header.', 72),
    'dial': ('main', window(16, 56, 200, 188),
             [(4, .495, .60, 'down'), (5, .228, .225, 'left'), (6, .78, .50, 'right')],
             'The dial, enlarged.', 124),
    'readout': ('main', window(176, 56, 408, 188),
                [(1, .092, .133, 'left'), (2, .604, .133, 'left'), (3, .092, .766, 'left'), (4, .381, .766, 'left'),
                 (5, .670, .766, 'left')],
                'The readouts beside the dial.', 160),
    'sessions': ('main', window(0, 250, 600, 190),
                 [(1, .287, .137, 'right'), (2, .711, .137, 'left'), (3, .064, .337, 'left'), (4, .608, .59, 'up'),
                  (5, .828, .763, 'left')],
                 'The session list, sorted by Recent.', 170),
    'menu': ('menu', window(372, 0, 228, 290),
             [(1, .205, .238, 'left'), (2, .205, .383, 'left'), (3, .205, .500, 'left'), (4, .205, .647, 'left'),
              (5, .205, .764, 'left'), (6, .205, .884, 'left'), (7, .125, .096, 'left')],
             'The menu in Auto mode. 01 MODE, 02 Back up, 03 Restore, 04 Licence, 05 Check for updates, '
             '06 About Kronos and 07 the IDLE status. Beta builds add Report a bug or idea below About.', 200),
    'backup': ('backup', window(52, 66, 496, 318),
               [(1, .105, .607, 'left'), (2, .103, .723, 'left'), (3, .768, .915, 'down')],
               'The backup sheet.', 186),
    'restore': ('restore', window(74, 80, 452, 290),
                [(1, .088, .528, 'left'), (2, .520, .528, 'left'), (3, .542, .905, 'down'), (4, .805, .905, 'down')],
                'Restore shows both logs side by side before anything is replaced.', 188),
    'light': ('light', window(0, 288, 600, 162), [], 'Session rows in the light theme.', 96),
    'activation': ('activation', window(74, 73, 452, 303),
                   [(1, .066, .644, 'left'), (2, .541, .915, 'down'), (3, .802, .915, 'down'), (4, .066, .748, 'left')],
                   'The Activate Kronos sheet. The status line appears under the key field.', 195),
    'licence': ('licence', window(74, 96, 452, 258),
                [(1, .31, .523, 'right'), (2, .475, .893, 'down'), (3, .824, .893, 'down')],
                'The Licence sheet on an activated computer. The date is an example.', 150),
    'update': ('update', window(74, 95, 452, 262), [],
               'The native update sheet, shown with an example beta version and note.', 190),
    'report': ('report', window(74, 22, 452, 420),
               [(1, .066, .343, 'left'), (2, .066, .513, 'left'), (3, .81, .313, 'up'), (4, .796, .902, 'down')],
               'The report sheet in a beta build.', 215),
}

# Drawings that stand in for a capture that does not exist yet. Units are the sheet's own:
# 440 wide, origin top left, laid out from the sheet's code so a capture can replace the drawing
# without the page moving. Each is (height, kicker, title, items, pins, caption).
SCHEMATICS = {
    'activation': (291, 'JACK.LION AUDIO', 'Activate Kronos', [
        ('text', 25, 100, 'Kronos needs a licence key before it counts time. Copy yours'),
        ('text', 25, 118, 'from your Library at plugins.jacklionaudio.com.'),
        ('label', 25, 153, 'LICENCE KEY'),
        ('field', 25, 170, 390, 37, 'KRONOS-...'),
        ('button', 187, 234, 104, 36, 'Get a key', False),
        ('button', 299, 234, 116, 36, 'Activate', True),
    ], [(1, .050, .648, 'left'), (2, .543, .928, 'down'), (3, .811, .928, 'down'), (4, .050, .757, 'left')],
        'A drawing of the Activate Kronos sheet. The status line appears under the key field.'),
    'licence': (246, 'JACK.LION AUDIO', 'Kronos is activated', [
        ('text', 25, 100, 'This computer is activated for every project. Your licence'),
        ('text', 25, 118, 'runs until 16 February 2027.'),
        ('button', 107, 189, 204, 36, 'Remove from this computer', False),
        ('button', 319, 189, 96, 36, 'Done', True),
    ], [(1, .435, .505, 'right'), (2, .475, .915, 'down'), (3, .834, .915, 'down')],
        'A drawing of the Licence sheet on an activated computer. The date is an example.'),
    'report': (392, 'BETA', 'Report a bug or idea', [
        ('text', 25, 99, 'Goes to hello@jacklionaudio.com after you approve it.'),
        ('segment', 26, 124, [('BUG', True), ('FEATURE REQUEST', False)]),
        ('segment', 309, 124, [('LOG ATTACHED', True)]),
        ('field', 25, 159, 390, 100, 'What happened, and what did you expect?'),
        ('small', 25, 268, 'The log holds what you did in Kronos, your host and your system. It has no'),
        ('small', 25, 284, 'audio, no project names and no paths. Nothing is sent unless you send it.'),
        ('button', 25, 335, 92, 36, 'Show log', False),
        ('button', 185, 335, 100, 36, 'Export log', False),
        ('button', 293, 335, 122, 36, 'Send report', True),
    ], [(1, .050, .35, 'left'), (2, .050, .533, 'left'), (3, .83, .316, 'up'), (4, .805, .946, 'down')],
        'A drawing of the report sheet in a beta build.'),
}


def fmt(text):
    s = escape(text)
    s = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', s)
    s = re.sub(r'`(.+?)`', r'<font name="Mono" size="-1.4">\1</font>', s)
    s = s.replace('hello@jacklionaudio.com', f'<link href="mailto:hello@jacklionaudio.com" color="{LINK}">hello@jacklionaudio.com</link>')
    s = s.replace('https://plugins.jacklionaudio.com/', f'<link href="https://plugins.jacklionaudio.com/" color="{LINK}">plugins.jacklionaudio.com</link>')
    s = re.sub(r'(?<![\w./@>])jacklionaudio\.com', f'<link href="https://jacklionaudio.com/" color="{LINK}">jacklionaudio.com</link>', s)
    return s


def chamfered(c, x, y, w, h, cut=7):
    """Kronos's panel shape: the top left and bottom right corners are cut."""
    p = c.beginPath()
    p.moveTo(x, y); p.lineTo(x + w - cut, y); p.lineTo(x + w, y + cut); p.lineTo(x + w, y + h)
    p.lineTo(x + cut, y + h); p.lineTo(x, y + h - cut); p.close()
    return p


def draw_pins(c, pins, x, y, w, h):
    upper = y + h
    for pin in pins:
        n, px, py = pin[:3]
        side = pin[3] if len(pin) > 3 else None
        bx = x + px * w
        by = y + (1 - py) * h
        lx, ly = bx, by
        if side in ('left', 'right'):
            lx = max(x + 9, min(x + w - 9, bx + (18 if side == 'right' else -18)))
        else:
            ly = by + 18 if side == 'up' or (side is None and by + 25 <= upper) else by - 18
            ly = max(y + 9, min(upper - 9, ly))
        c.setStrokeColor(ACCENT); c.setLineWidth(.8); c.line(bx, by, lx, ly)
        c.setFillColor(TEXT); c.circle(bx, by, 1.5, stroke=0, fill=1)
        c.setFillColor(GROUND); c.circle(lx, ly, 7.4, stroke=1, fill=1)
        c.setFont('Mono', 7); c.setFillColor(TEXT); c.drawCentredString(lx, ly - 2.4, str(n).zfill(2))


class Figure(Flowable):
    """A cropped screenshot with numbered pins, or a drawing while the capture is missing."""

    def __init__(self, key):
        super().__init__()
        self.key = key
        image, crop, self.pins, self.caption, limit = FIGURES[key]
        self.path = ASSETS / IMAGES[image]
        self.schematic = None
        if not self.path.exists():
            if key not in SCHEMATICS:
                raise FileNotFoundError(f'{self.path} is missing and figure {key!r} has no drawing to stand in')
            self.schematic = SCHEMATICS[key]
            self.pins, self.caption = self.schematic[4], self.schematic[5]
            aspect = 440 / self.schematic[0]
        else:
            self.iw, self.ih = Image.open(self.path).size
            fx, fy, fw, fh = crop or [0, 0, 1, 1]
            self.crop = [fx * self.iw, fy * self.ih, fw * self.iw, fh * self.ih]
            aspect = self.crop[2] / self.crop[3]
        self.width = CW
        self.picture_h = min(CW / aspect, limit)
        self.picture_w = self.picture_h * aspect
        self.height = self.picture_h + 16

    def draw(self):
        c = self.canv
        x = (CW - self.picture_w) / 2
        y = 8
        if self.schematic:
            self.draw_schematic(c, x, y)
        else:
            cx, cy, cw, ch = self.crop
            scale = self.picture_w / cw
            c.saveState()
            p = c.beginPath(); p.rect(x, y, self.picture_w, self.picture_h); c.clipPath(p, stroke=0, fill=0)
            c.drawImage(str(self.path), x - cx * scale, y - (self.ih - cy - ch) * scale,
                        width=self.iw * scale, height=self.ih * scale, mask='auto')
            c.restoreState()
            c.setStrokeColor(LINE); c.setLineWidth(.6); c.rect(x, y, self.picture_w, self.picture_h, stroke=1, fill=0)
        draw_pins(c, self.pins, x, y, self.picture_w, self.picture_h)

    def draw_schematic(self, c, x, y):
        height, kicker, title, items = self.schematic[:4]
        k = self.picture_w / 440

        def at(px, py):  # sheet units, from the top left
            return x + px * k, y + (height - py) * k

        c.saveState()
        c.setFillColor(RAISED); c.setStrokeColor(LINE); c.setLineWidth(.8)
        c.drawPath(chamfered(c, x, y, self.picture_w, self.picture_h, 14 * k), fill=1, stroke=1)
        rx, ry = at(25, 38)
        c.setFillColor(ACCENT); c.rect(rx, ry, 18 * k, 2 * k, fill=1, stroke=0)
        c.setFont('Mono', 10 * k); c.setFillColor(MUTED); c.drawString(*at(53, 40.5), kicker, charSpace=2 * k)
        bx, by = at(383, 53)
        c.setStrokeColor(LINE); c.rect(bx, by, 32 * k, 32 * k, fill=0, stroke=1)
        c.setStrokeColor(MUTED); c.setLineWidth(1.1 * k)
        c.line(bx + 11 * k, by + 11 * k, bx + 21 * k, by + 21 * k); c.line(bx + 11 * k, by + 21 * k, bx + 21 * k, by + 11 * k)
        c.setFont('Bold', 22 * k); c.setFillColor(TEXT); c.drawString(*at(25, 84), title)
        for item in items:
            kind = item[0]
            if kind in ('text', 'small'):
                size = 13 if kind == 'text' else 12
                c.setFont('Sans', size * k); c.setFillColor(MUTED if kind == 'text' else FAINT); c.drawString(*at(item[1], item[2] + size), item[3])
            elif kind == 'label':
                c.setFont('MonoMedium', 10 * k); c.setFillColor(MUTED); c.drawString(*at(item[1], item[2] + 10), item[3], charSpace=1.2 * k)
            elif kind == 'field':
                _, fx, fy, fw, fh, placeholder = item
                px, py = at(fx, fy + fh)
                c.setFillColor(GROUND); c.setStrokeColor(LINE); c.setLineWidth(.8); c.rect(px, py, fw * k, fh * k, fill=1, stroke=1)
                c.setFillColor(ACCENT); c.rect(px, py, fw * k, 2 * k, fill=1, stroke=0)
                c.setFont('Mono', 13 * k); c.setFillColor(FAINT); c.drawString(px + 12 * k, py + fh * k - 24 * k, placeholder)
            elif kind == 'button':
                _, fx, fy, fw, fh, label, primary = item
                px, py = at(fx, fy + fh)
                c.setFillColor(CTA if primary else RAISED); c.setStrokeColor(CTA if primary else LINE); c.setLineWidth(.8)
                c.rect(px, py, fw * k, fh * k, fill=1, stroke=1)
                c.setFont('Semi', 13 * k); c.setFillColor(TEXT); c.drawCentredString(px + fw * k / 2, py + fh * k / 2 - 4.4 * k, label)
            elif kind == 'segment':
                _, fx, fy, parts = item
                cursor = fx
                for label, active in parts:
                    width = pdfmetrics.stringWidth(label, 'Mono', 10) + len(label) * 1.4 + 20
                    px, py = at(cursor, fy + 26)
                    c.setStrokeColor(LINE); c.setFillColor(RAISED); c.setLineWidth(.8); c.rect(px, py, width * k, 26 * k, fill=1, stroke=1)
                    if active:
                        c.setFillColor(ACCENT); c.rect(px, py, width * k, 2 * k, fill=1, stroke=0)
                    c.setFont('Mono', 10 * k); c.setFillColor(TEXT if active else MUTED)
                    c.drawString(px + 10 * k, py + 9 * k, label, charSpace=1.4 * k)
                    cursor += width
        c.restoreState()


class Diagram(Flowable):
    """Vector illustrations in Kronos's own shapes and colours."""
    HEIGHTS = {'start': 112, 'status': 92, 'auto': 166, 'idle': 106, 'midnight': 126, 'saved': 128}

    def __init__(self, kind):
        super().__init__()
        self.kind = kind
        self.width = CW
        self.height = self.HEIGHTS[kind]

    def draw(self):
        c = self.canv
        c.saveState()
        top = self.height - 5
        c.setFillColor(SURFACE); c.setStrokeColor(LINE); c.setLineWidth(.8)
        c.drawPath(chamfered(c, 0, 7, CW, self.height - 12, 9), fill=1, stroke=1)

        def label(x, y, s, color=TEXT, size=9, font='Sans', centre=False, right=False, space=0):
            c.setFont(font, size); c.setFillColor(color)
            if centre:
                c.drawCentredString(x, y, s, charSpace=space)
            elif right:
                c.drawRightString(x, y, s, charSpace=space)
            else:
                c.drawString(x, y, s, charSpace=space)

        def line(x1, y1, x2, y2, color=LINE, width=1.0):
            c.setStrokeColor(color); c.setLineWidth(width); c.line(x1, y1, x2, y2)

        def arrow(x1, y1, x2, y2, color=ACCENT):
            line(x1, y1, x2, y2, color)
            angle = math.atan2(y2 - y1, x2 - x1)
            for turn in (2.6, -2.6):
                line(x2, y2, x2 + 5.5 * math.cos(angle + turn), y2 + 5.5 * math.sin(angle + turn), color)

        def card(x, y, w, h, title, first='', second='', tone=ACCENT):
            c.setFillColor(GROUND); c.setStrokeColor(LINE); c.setLineWidth(.8); c.rect(x, y, w, h, fill=1, stroke=1)
            c.setFillColor(tone); c.rect(x, y + h - 2, w, 2, fill=1, stroke=0)
            label(x + 10, y + h - 19, title, tone, 8, 'MonoMedium', space=.9)
            if first:
                label(x + 10, y + h - 37, first, TEXT, 9.4)
            if second:
                label(x + 10, y + h - 50, second, MUTED, 8.6)

        def chip(x, y, word, lit):
            width = 78
            c.setFillColor(GROUND); c.setStrokeColor(LINE); c.setLineWidth(.8); c.rect(x, y, width, 20, fill=1, stroke=1)
            if lit:
                c.setFillColor(ACCENT); c.circle(x + 12, y + 10, 2.6, fill=1, stroke=0)
            else:
                c.setStrokeColor(MUTED); c.setLineWidth(.9); c.circle(x + 12, y + 10, 2.4, fill=0, stroke=1)
            label(x + 22, y + 7.2, word, TEXT if lit else MUTED, 7.6, 'Mono', space=1.2)
            return width

        k = self.kind
        if k == 'start':
            cards = {
                'start': [('01 / ADD', 'Kronos on a track', 'Audio passes through'),
                          ('02 / ACTIVATE', 'Paste your key', 'Once on each computer'),
                          ('03 / START', 'Middle of the dial', 'TRACKING means counting'),
                          ('04 / SAVE', 'Save the project', 'Your time is kept with it')],
            }[k]
            gap = 8
            width = (CW - 24 - gap * (len(cards) - 1)) / len(cards)
            for i, (title, first, second) in enumerate(cards):
                x = 12 + i * (width + gap)
                card(x, 22, width, self.height - 44, title, first, second)
        elif k == 'status':
            rows = [('TRACKING', True, 'Time is being added', 'to the project.'),
                    ('PAUSED', False, 'You stopped the clock.', 'Press Start to carry on.'),
                    ('IDLE', False, 'Auto mode is waiting', 'for you to come back.'),
                    ('LOCKED', False, 'Kronos needs a licence', 'key before it counts.')]
            width = (CW - 28) / 4
            for i, (word, lit, first, second) in enumerate(rows):
                x = 16 + i * width
                chip(x, top - 36, word, lit)
                label(x, top - 53, first, TEXT, 9.2)
                label(x, top - 66, second, MUTED, 8.6)
        elif k == 'auto':
            rows = [('Is your DAW playing or recording?', 'TRACKING', True),
                    ('Is your DAW in front, with mouse or keyboard input', 'TRACKING', True),
                    ('Anything else, with Start on', 'IDLE', False)]
            y = top - 46
            for i, (question, result, lit) in enumerate(rows):
                c.setFillColor(GROUND); c.setStrokeColor(LINE); c.setLineWidth(.8); c.rect(14, y, 306, 34, fill=1, stroke=1)
                if i == 1:
                    label(26, y + 20, question, TEXT, 9.4)
                    label(26, y + 8, 'in the last five minutes?', TEXT, 9.4)
                else:
                    label(26, y + 13, question, TEXT, 9.4)
                if i < 2:
                    label(340, y + 21, 'YES', ACCENT, 7.4, 'MonoMedium', space=1)
                arrow(322, y + 17, 384, y + 17, ACCENT if lit else MUTED)
                chip(392, y + 7, result, lit)
                if i < 2:
                    arrow(40, y - 2, 40, y - 13, MUTED)
                    label(50, y - 10.5, 'NO', MUTED, 7.4, 'MonoMedium', space=1)
                y -= 50
        elif k == 'idle':
            x0, x1, y = 24, CW - 24, 52
            span = x1 - x0
            last, limit, back = .26, .60, .80
            c.setFillColor(TRACK); c.rect(x0, y, span, 10, fill=1, stroke=0)
            c.setFillColor(ACCENT); c.rect(x0, y, span * limit, 10, fill=1, stroke=0)
            c.rect(x0 + span * back, y, span * (1 - back), 10, fill=1, stroke=0)
            for t in (.04, .09, .13, .19, last, back, .86, .93):
                line(x0 + span * t, y + 14, x0 + span * t, y + 21, TEXT, 1)
            label(x0, y + 27, 'INPUT', MUTED, 7.2, 'Mono', space=.8)
            label(x0 + span * last, y + 27, 'LAST INPUT', TEXT, 7.2, 'Mono', centre=True, space=.8)
            label(x0 + span * back, y + 27, 'YOU RETURN', TEXT, 7.2, 'Mono', centre=True, space=.8)
            line(x0 + span * last, y - 5, x0 + span * last, y - 9, MUTED); line(x0 + span * limit, y - 5, x0 + span * limit, y - 9, MUTED)
            line(x0 + span * last, y - 9, x0 + span * limit, y - 9, MUTED)
            label(x0 + span * (last + limit) / 2, y - 21, 'Five quiet minutes, counted', TEXT, 8.8, centre=True)
            label(x0 + span * (limit + back) / 2, y - 21, 'IDLE, left out', MUTED, 8.8, centre=True)
            label(x0 + span * (back + 1) / 2, y - 21, 'Counting again', TEXT, 8.8, centre=True)
        elif k == 'midnight':
            x0, x1, y = 24, CW - 24, 62
            span = x1 - x0
            hours = ['21:00', '22:00', '23:00', '00:00', '01:00', '02:00', '03:00']
            c.setFillColor(TRACK); c.rect(x0, y, span, 12, fill=1, stroke=0)
            start, mid, end = (1 + 40 / 60) / 6, 3 / 6, (4 + 15 / 60) / 6
            c.setFillColor(MUTED); c.rect(x0 + span * start, y, span * (mid - start), 12, fill=1, stroke=0)
            c.setFillColor(ACCENT); c.rect(x0 + span * mid, y, span * (end - mid), 12, fill=1, stroke=0)
            for i, hour in enumerate(hours):
                x = x0 + span * i / 6
                line(x, y - 3, x, y - 7, LINE)
                label(x, y - 18, hour, TEXT if i == 3 else FAINT, 7.2, 'Mono', centre=True)
            line(x0 + span * mid, y - 3, x0 + span * mid, y + 34, TEXT, .9)
            label(x0 + span * mid, y + 39, 'MIDNIGHT', TEXT, 7.2, 'Mono', centre=True, space=1)
            label(x0 + span * (start + mid) / 2, y + 19, 'Tuesday  01:20:00', TEXT, 9.2, centre=True)
            label(x0 + span * (mid + end) / 2, y + 19, 'Wednesday  01:15:00', TEXT, 9.2, centre=True)
            label(x0, y - 35, 'One sitting from 22:40 to 01:15 adds 02:35:00 to the project and is shared between two days.', MUTED, 8.6)
        elif k == 'saved':
            card(14, 24, 190, self.height - 48, 'YOUR DAW PROJECT', 'The time log, day by day', 'Mode, theme and sort order')
            card(CW - 204, 24, 190, self.height - 48, 'A .KRONOS BACKUP', 'A copy you choose to make', 'Keep it wherever you like', TEXT)
            arrow(212, 78, CW - 212, 78, ACCENT)
            label(CW / 2, 84, 'BACK UP', ACCENT, 7.4, 'MonoMedium', centre=True, space=1)
            arrow(CW - 212, 52, 212, 52, MUTED)
            label(CW / 2, 40, 'RESTORE', MUTED, 7.4, 'MonoMedium', centre=True, space=1)
        c.restoreState()


class Note(Flowable):
    """A raised note with an accent rule down its left edge."""

    def __init__(self, text):
        super().__init__()
        self.paragraph = Paragraph(fmt(text), style['note'])
        self.spaceBefore, self.spaceAfter = 5, 12

    def wrap(self, available_width, available_height):
        self.width = available_width
        _, h = self.paragraph.wrap(available_width - 27, available_height)
        self.height = h + 18
        return self.width, self.height

    def draw(self):
        c = self.canv
        c.setFillColor(RAISED); c.rect(0, 0, self.width, self.height, fill=1, stroke=0)
        c.setFillColor(ACCENT); c.rect(0, 0, 2.4, self.height, fill=1, stroke=0)
        self.paragraph.drawOn(c, 15, 9)


def make_table(lines, first):
    rows = [[v.strip() for v in re.split(r'(?<!\\)\|', s.strip().strip('|'))] for s in lines]
    if first is None:
        first = 46 if rows[0][0] == 'Label' else 131
    data = [[Paragraph(fmt(v.replace('\\|', '|')), style['cellhead' if i == 0 else 'cell']) for v in row] for i, row in enumerate(rows)]
    t = Table(data, colWidths=[first, CW - first], hAlign='LEFT')
    t.setStyle(TableStyle([
        ('BACKGROUND', (0, 0), (-1, 0), RAISED), ('ROWBACKGROUNDS', (0, 1), (-1, -1), [SURFACE, GROUND]),
        ('VALIGN', (0, 0), (-1, -1), 'TOP'), ('LEFTPADDING', (0, 0), (-1, -1), 9), ('RIGHTPADDING', (0, 0), (-1, -1), 9),
        ('TOPPADDING', (0, 0), (-1, -1), 7), ('BOTTOMPADDING', (0, 0), (-1, -1), 7), ('LINEBELOW', (0, -1), (-1, -1), .6, LINE)]))
    return t


raw = SOURCE.read_text(encoding='utf-8')
pages = raw.split('<!-- page -->')
headings = [p.strip().splitlines()[0][2:] for p in pages]
CONTENTS_PAGE = next(i for i, p in enumerate(pages, 1) if '<!-- contents -->' in p)
cover_lines = [line.strip() for line in pages[0].strip().splitlines() if line.strip()]
TAGLINE = cover_lines[2]
actual = []


def weave(c):
    """The chevron weave behind Kronos's window, drawn very quietly."""
    c.saveState()
    c.setStrokeColor(TEXT); c.setStrokeAlpha(.05); c.setLineWidth(.7)
    p = c.beginPath()
    for row in range(int(H // 16) + 2):
        y = H - row * 16
        for col in range(int(W // 28) + 1):
            x = col * 28
            for dy in (0, 8):
                p.moveTo(x, y - 8 - dy); p.lineTo(x + 7, y - 2 - dy); p.lineTo(x + 14, y - 8 - dy)
                p.lineTo(x + 21, y - 2 - dy); p.lineTo(x + 28, y - 8 - dy)
    c.drawPath(p, stroke=1, fill=0)
    c.restoreState()


def decorate(c, doc):
    page = doc.page
    c.setProducer('Jack.Lion Audio guide builder')
    c.setCreator('Jack.Lion Audio')
    actual.append(page)
    if page > len(pages) and not args.draft:
        raise RuntimeError(f'Page {page - 1} ({headings[page - 2]!r}) overflowed onto a new page. Shorten it or move content.')
    c.saveState()
    c.setFillColor(GROUND); c.rect(0, 0, W, H, fill=1, stroke=0)
    c.bookmarkPage(f'p{page:02}')
    c.addOutlineEntry('Kronos user guide' if page == 1 else headings[min(page, len(pages)) - 1], f'p{page:02}', level=0)
    if page == 1:
        weave(c)
        c.setFillColor(ACCENT); c.rect(M, H - 61, 42, 3, fill=1, stroke=0)
        c.setFont('Mono', 9); c.setFillColor(MUTED); c.drawString(M, H - 88, 'JACK.LION AUDIO / PLUGINS', charSpace=.6)
        c.setFont('Bold', 66); c.setFillColor(TEXT); c.drawString(M - 3, H - 180, 'KRONOS', charSpace=17)
        c.setFont('Sans', 25); c.setFillColor(TEXT); c.drawString(M, H - 228, TAGLINE)
        # The dial's two rings, as a quiet rule under the title
        y = H - 262
        c.setStrokeColor(TRACK); c.setLineWidth(3); c.line(M, y, W - M, y)
        c.setStrokeColor(ACCENT); c.line(M, y, M + CW * .62, y)
        c.setFillColor(ACCENT); c.saveState(); c.translate(M + CW * .62, y); c.rotate(45); c.rect(-3, -3, 6, 6, fill=1, stroke=0); c.restoreState()
        shot = ASSETS / IMAGES['main']
        shot_w = CW
        shot_h = shot_w * 3 / 4
        c.drawImage(str(shot), M, 172, width=shot_w, height=shot_h, mask='auto')
        c.setStrokeColor(LINE); c.setLineWidth(.8); c.rect(M, 172, shot_w, shot_h, fill=0, stroke=1)
        c.setStrokeColor(LINE); c.line(M, 140, W - M, 140)
        c.setFont('Sans', 14); c.setFillColor(TEXT); c.drawString(M, 112, 'Quick start and illustrated reference')
        c.setFont('Mono', 8); c.setFillColor(MUTED); c.drawString(M, 71, f'{VERSION} / USER GUIDE'); c.drawRightString(W - M, 71, EDITION)
    else:
        c.setFont('Mono', 7.5); c.setFillColor(MUTED)
        c.drawString(M, H - 39, 'KRONOS / JACK.LION AUDIO'); c.drawRightString(W - M, H - 39, f'USER GUIDE / {VERSION}')
        c.setStrokeColor(LINE); c.setLineWidth(1); c.line(M, H - 51, W - M, H - 51)
        c.setFillColor(ACCENT); c.rect(M, H - 75, 23, 2, fill=1, stroke=0)
        c.setStrokeColor(LINE); c.line(M, 42, W - M, 42)
        c.setFont('Mono', 7); c.setFillColor(MUTED)
        c.drawString(M, 25, f'USER GUIDE / {EDITION}'); c.drawCentredString(W / 2, 25, 'CONTENTS'); c.drawRightString(W - M, 25, f'{page:02}')
        c.linkRect('', f'p{CONTENTS_PAGE:02}', (W / 2 - 30, 18, W / 2 + 30, 35), relative=0, thickness=0)
    c.restoreState()


def contents():
    rows = [(i, headings[i - 1]) for i in range(CONTENTS_PAGE + 1, len(pages) + 1)]
    half = math.ceil(len(rows) / 2)
    tables = []
    for part in (rows[:half], rows[half:]):
        t = Table([[Paragraph(f'<link href="#p{n:02}" color="{LINK}"><font name="Mono" size="8">{n:02}</font></link>', style['contents']),
                    Paragraph(f'<link href="#p{n:02}">{fmt(title)}</link>', style['contents'])] for n, title in part],
                  colWidths=[25, CW / 2 - 36])
        t.setStyle(TableStyle([('VALIGN', (0, 0), (-1, -1), 'TOP'), ('TOPPADDING', (0, 0), (-1, -1), 3.4), ('BOTTOMPADDING', (0, 0), (-1, -1), 3.4),
                               ('LEFTPADDING', (0, 0), (-1, -1), 0), ('RIGHTPADDING', (0, 0), (-1, -1), 9)]))
        tables.append(t)
    t = Table([tables], colWidths=[CW / 2, CW / 2])
    t.setStyle(TableStyle([('VALIGN', (0, 0), (-1, -1), 'TOP'), ('LEFTPADDING', (0, 0), (-1, -1), 0), ('RIGHTPADDING', (0, 0), (-1, -1), 0)]))
    return t


def quick_links():
    labels = (('Get started', 'Quick start'), ('Enter your key', 'Activate Kronos'), ('Choose Manual or Auto', 'Manual and Auto tracking'),
              ('Back up a log', 'Back up your log'), ('Solve a problem', 'When something looks wrong'), ('Look up a key', 'Keep this page nearby'))
    links = [Paragraph(f'<link href="#p{headings.index(target) + 1:02}" color="{LINK}">{label}</link>', style['body']) for label, target in labels]
    t = Table([links[:3], links[3:]], colWidths=[CW / 3] * 3)
    t.setStyle(TableStyle([('BACKGROUND', (0, 0), (-1, -1), RAISED), ('TOPPADDING', (0, 0), (-1, -1), 7), ('BOTTOMPADDING', (0, 0), (-1, -1), 4),
                           ('LEFTPADDING', (0, 0), (-1, -1), 10)]))
    return t


story = [Spacer(1, 1), PageBreak()]
page_start = {}
for num, page in enumerate(pages[1:], 2):
    page_start[num] = len(story)
    lines = page.strip().splitlines()
    i = 0
    first_column = None
    while i < len(lines):
        line = lines[i].strip()
        if not line:
            i += 1
            continue
        if line.startswith('|'):
            block = []
            while i < len(lines) and lines[i].strip().startswith('|'):
                block.append(lines[i]); i += 1
            story.extend([make_table(block, first_column), Spacer(1, 10)])
            first_column = None
            continue
        figure = re.fullmatch(r'<!-- figure:([a-z]+) -->', line)
        diagram = re.fullmatch(r'<!-- diagram:([a-z]+) -->', line)
        columns = re.fullmatch(r'<!-- cols:(\d+) -->', line)
        if figure:
            f = Figure(figure[1])
            story.extend([f, Paragraph(fmt(f.caption), style['caption'])])
        elif diagram:
            story.extend([Diagram(diagram[1]), Spacer(1, 10)])
        elif columns:
            first_column = int(columns[1])
        elif line == '<!-- contents -->':
            story.extend([contents(), Spacer(1, 14)])
        elif line == '<!-- quick-links -->':
            story.extend([quick_links(), Spacer(1, 10)])
        elif line.startswith('# '):
            heading = Paragraph(fmt(line[2:]), style['h1'])
            heading.guide_page = num
            story.append(heading)
        elif line.startswith('## '):
            story.append(Paragraph(fmt(line[3:]), style['h2']))
        elif line.startswith('> '):
            story.append(Note(line[2:]))
        elif re.match(r'^\d+\. ', line):
            story.append(Paragraph(fmt(line), style['bullet']))
        elif line.startswith('- '):
            story.append(Paragraph('• ' + fmt(line[2:]), style['bullet']))
        elif not line.startswith('<!--'):
            story.append(Paragraph(fmt(line), style['body']))
        i += 1
    if num < len(pages):
        story.append(PageBreak())


starts = {}


class GuideDocument(SimpleDocTemplate):
    def afterFlowable(self, flowable):
        intended = getattr(flowable, 'guide_page', None)
        if intended is not None:
            starts[intended] = self.page
        if intended is not None and self.page != intended and not args.draft:
            raise RuntimeError(f'Chapter {headings[intended - 1]!r} began on page {self.page}, expected {intended}. '
                               f'Page {intended - 1} ({headings[intended - 2]!r}) is too long.')


if args.draft:
    # Rough fill of each planned page, measured before the build: heights plus the gaps between flowables.
    room = H - 94 - 60 - 12
    for num in sorted(page_start):
        end = page_start.get(num + 1, len(story))
        used, previous = 0.0, 0.0
        for flowable in story[page_start[num]:end]:
            if isinstance(flowable, PageBreak):
                continue
            _, height = flowable.wrap(CW - 12, 10000)
            used += height + max(previous, flowable.getSpaceBefore()) if used else height
            previous = flowable.getSpaceAfter()
        print(f'page {num:02} {headings[num - 1][:34]:34} {used:5.0f} of {room:.0f}  spare {room - used:5.0f}')

args.output.parent.mkdir(parents=True, exist_ok=True)
doc = GuideDocument(str(args.output), pagesize=(W, H), leftMargin=M, rightMargin=M, topMargin=94, bottomMargin=60,
                    title='Kronos User Guide', author='Jack.Lion Audio',
                    subject='Quick start and illustrated reference for Kronos 2.1.0 beta', pageCompression=1, invariant=1)
doc.build(story, onFirstPage=decorate, onLaterPages=decorate)

digest = hashlib.sha256(args.output.read_bytes()).hexdigest()
if not args.no_checksum and not args.draft:
    args.output.with_suffix('.sha256').write_text(digest, encoding='ascii')
stand_ins = [key for key in SCHEMATICS if not (ASSETS / IMAGES[FIGURES[key][0]]).exists()]
print(args.output)
print('Planned pages', len(pages), 'Rendered pages', len(actual))
print('SHA-256', digest)
if stand_ins:
    print('Drawn stand-ins (no capture yet):', ', '.join(stand_ins))
if args.draft:
    ends = {n: starts.get(n + 1, len(actual) + 1) - 1 for n in starts}
    for n in sorted(starts):
        if ends[n] > starts[n]:
            print(f'TOO LONG: planned page {n} ({headings[n - 1]!r}) takes {ends[n] - starts[n] + 1} pages')
