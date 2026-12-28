#!/usr/bin/env python3
"""Generate the synthetic test pages in tests/data/synth.

Each page exercises a part of the recognizer that the scanned samples do not
reach: ruled tables, multi-column layout with pictures, skewed and sheared
pages, grey and colour input, fax and dot-matrix modes, dotted form lines,
font styles and non-English text.

The images are committed gzipped (tests/regress.sh unpacks them), so the
regression test does not depend on Pillow or on the fonts. Rerun this script only to change a page, then regenerate the
reference outputs (tests/regress.sh without a reference directory).

Needs Pillow and the DejaVu fonts (fonts-dejavu-core).
"""
import gzip
import io
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONTS = '/usr/share/fonts/truetype/dejavu/'
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'data', 'synth')
DPI = 300

ENGLISH = (
    "The quick brown fox jumps over the lazy dog near the river bank. "
    "Every morning the old miller opened the gates and watched the water "
    "turn the heavy wheel. Bread from his flour was sold in three villages, "
    "and people said it was the best in the whole valley. In winter the "
    "river froze, the wheel stopped, and the miller mended sacks and told "
    "stories to the children who came to skate on the pond behind the mill."
)
UKRAINIAN = (
    "Над річкою стояв старий млин, і щоранку мірошник відчиняв ворота. "
    "Вода крутила важке колесо, а борошно возили до трьох сіл. Люди казали, "
    "що такого хліба немає в цілій долині. Взимку річка замерзала, колесо "
    "зупинялося, і мірошник латав мішки та розповідав дітям казки."
)
GERMAN = (
    "Am Fluss stand eine alte Mühle, und jeden Morgen öffnete der Müller "
    "die Tore. Das Wasser drehte das schwere Rad, und das Mehl wurde in drei "
    "Dörfer gebracht. Die Leute sagten, es gebe im ganzen Tal kein besseres "
    "Brot. Im Winter fror der Fluss zu, und das Rad stand still."
)
RUSSIAN = (
    "У реки стояла старая мельница, и каждое утро мельник открывал ворота. "
    "Вода вращала тяжёлое колесо, а муку возили в три деревни. Люди "
    "говорили, что лучшего хлеба нет во всей долине."
)

# Languages of the other code pages: the recognizer's characters reach
# UTF-8 through cp1252 (Spanish: the inverted marks), cp1250 (Romanian: S
# and T comma below, written from cp1250's cedilla), cp1254 and cp1257.
SPANISH = (
    "Junto al río había un viejo molino, y cada mañana el molinero abría "
    "las puertas. ¿Quién compraba su harina? La gente de tres pueblos decía "
    "que no había mejor pan en todo el valle. En invierno el río se helaba "
    "y la rueda se detenía."
)
ROMANIAN = (
    "Lângă râu era o moară veche, și în fiecare dimineață morarul deschidea "
    "porțile. Apa învârtea roata grea, iar făina era dusă în trei sate. "
    "Oamenii spuneau că nu există pâine mai bună în toată țara. Iarna râul "
    "îngheța și roata se oprea."
)
TURKISH = (
    "Nehrin kıyısında eski bir değirmen vardı ve değirmenci her sabah "
    "kapıları açardı. Su ağır çarkı döndürür, un üç köye götürülürdü. "
    "İnsanlar bütün vadide daha iyi ekmek olmadığını söylerdi. Kışın nehir "
    "donar, çark dururdu."
)
LATVIAN = (
    "Pie upes stāvēja vecas dzirnavas, un katru rītu dzirnavnieks atvēra "
    "vārtus. Ūdens grieza smago ratu, un miltus veda uz trim ciemiem. "
    "Ļaudis teica, ka visā ielejā nav labākas maizes. Ziemā upe aizsala, "
    "un rats apstājās."
)

# Russian with English words in it: the "ruseng" language merges a Russian
# and an English reading of each line (rsadd).
RUSENG = (
    "Мельник купил новый Diesel engine для мельницы и поставил его рядом "
    "с колесом. Инструкция была на английском: Read the manual before you "
    "start the engine. Теперь мельница работает даже зимой, when the river "
    "is frozen, и хлеб пекут каждый день."
)

# A page in several languages (-l ukr+eng: Ukrainian read with English in
# two alphabets; -l pol+ukr: a reading in each language, word by word).
UKRENG = (
    "Мірошник купив новий Diesel engine для млина і поставив його поруч "
    "з колесом. Інструкція була англійською: Read the manual before you "
    "start the engine. Тепер млин працює навіть узимку, when the river "
    "is frozen, і хліб печуть щодня."
)
POLUKR = (
    "Nad rzeką stał stary młyn, a młynarz co rano otwierał bramę. "
    "Біля річки стояв старий млин, і щоранку мірошник відчиняв ворота. "
    "Woda obracała ciężkie koło, a mąkę wożono do trzech wsi. "
    "Вода обертала важке колесо, а борошно возили до трьох сіл."
)

def font(name, pt):
    return ImageFont.truetype(FONTS + name, round(pt * DPI / 72))


def wrap(draw, text, fnt, width):
    """Split text into lines no wider than width pixels."""
    lines, cur = [], ''
    for word in text.split():
        trial = (cur + ' ' + word).strip()
        if draw.textlength(trial, font=fnt) <= width or not cur:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)
    return lines


def paragraph(draw, xy, text, fnt, width, fill=0, leading=1.35):
    """Draw wrapped text; return the y below it."""
    x, y = xy
    step = round(fnt.size * leading)
    for line in wrap(draw, text, fnt, width):
        draw.text((x, y), line, font=fnt, fill=fill)
        y += step
    return y


def page(w, h, mode='L', bg=255):
    img = Image.new(mode, (w, h), bg)
    return img, ImageDraw.Draw(img)


def save(img, name, bits=1, dpi=(DPI, DPI)):
    path = os.path.join(OUT, name)
    if bits == 1:
        img = img.convert('L').point(lambda v: 255 if v > 128 else 0).convert('1')
    elif bits == 8:
        img = img.convert('L')
    else:
        img = img.convert('RGB')
    buf = io.BytesIO()
    img.save(buf, format='BMP', dpi=dpi)
    # gzip without a timestamp, so that rerunning gives identical files
    with open(path + '.gz', 'wb') as raw, gzip.GzipFile(fileobj=raw, mode='wb', mtime=0,
                                                         filename='', compresslevel=9) as gz:
        gz.write(buf.getvalue())
    print(path + '.gz')


def table():
    """Ruled 5x4 table with words and numbers, a title and a paragraph."""
    img, d = page(2000, 1500)
    serif = font('DejaVuSerif.ttf', 11)
    bold = font('DejaVuSerif-Bold.ttf', 14)
    d.text((150, 80), "Mill Output by Season", font=bold, fill=0)
    cols = [150, 650, 1050, 1450, 1850]
    rows = [220, 330, 440, 550, 660, 770]
    for x in cols:
        d.line([(x, rows[0]), (x, rows[-1])], fill=0, width=5)
    for y in rows:
        d.line([(cols[0], y), (cols[-1], y)], fill=0, width=5)
    cells = [
        ["Season", "Flour", "Bread", "Price"],
        ["Spring", "1250", "840", "12.50"],
        ["Summer", "1780", "1120", "11.75"],
        ["Autumn", "2310", "1460", "10.90"],
        ["Winter", "420", "390", "14.20"],
    ]
    for r, row in enumerate(cells):
        for c, text in enumerate(row):
            d.text((cols[c] + 30, rows[r] + 25), text,
                   font=bold if r == 0 else serif, fill=0)
    paragraph(d, (150, 860), ENGLISH, serif, 1700)
    save(img, 'table.bmp')


def columns():
    """Heading over two text columns with a picture between them."""
    img, d = page(2400, 2000)
    serif = font('DejaVuSerif.ttf', 10)
    head = font('DejaVuSans-Bold.ttf', 20)
    d.text((150, 80), "Notes from the Valley", font=head, fill=0)
    d.line([(150, 210), (2250, 210)], fill=0, width=6)
    text = ENGLISH + ' ' + ENGLISH
    paragraph(d, (150, 280), text, serif, 950)
    # a halftone picture in the right column, text below it
    rnd = random.Random(7)
    pic = Image.new('L', (900, 700), 255)
    pd = ImageDraw.Draw(pic)
    for _ in range(4000):
        x, y = rnd.randrange(900), rnd.randrange(700)
        r = rnd.randrange(2, 9)
        pd.ellipse([x - r, y - r, x + r, y + r], fill=0)
    pd.ellipse([200, 150, 700, 550], fill=0)
    img.paste(pic, (1300, 280))
    d.rectangle([1300, 280, 2200, 980], outline=0, width=4)
    paragraph(d, (1300, 1060), ENGLISH, serif, 950)
    save(img, 'columns.bmp')


def styles():
    """One line per font family, weight, slant and size."""
    img, d = page(2400, 1900)
    y = 80
    line = "Bread from the mill was sold in three villages 1234"
    # (font, size in points, slanted): the core DejaVu package has no italic
    # faces, so slanted lines are sheared after drawing
    for name, pt, slant in [('DejaVuSerif.ttf', 9, False), ('DejaVuSerif.ttf', 12, False),
                            ('DejaVuSerif-Bold.ttf', 12, False), ('DejaVuSerif.ttf', 12, True),
                            ('DejaVuSans.ttf', 12, False), ('DejaVuSans-Bold.ttf', 12, False),
                            ('DejaVuSans.ttf', 12, True), ('DejaVuSansMono.ttf', 11, False),
                            ('DejaVuSerif.ttf', 18, False), ('DejaVuSans-Bold.ttf', 26, False)]:
        f = font(name, pt)
        if slant:
            strip = Image.new('L', (2300, round(f.size * 1.5)), 255)
            ImageDraw.Draw(strip).text((20, 0), line, font=f, fill=0)
            k = 0.2
            strip = strip.transform(strip.size, Image.AFFINE, (1, k, -k * strip.size[1], 0, 1, 0),
                                    resample=Image.BICUBIC, fillcolor=255)
            img.paste(strip, (100, y))
        else:
            d.text((120, y), line, font=f, fill=0)
        y += round(f.size * 1.6)
    # underlined words
    f = font('DejaVuSerif.ttf', 12)
    d.text((120, y), "The miller signed the paper here.", font=f, fill=0)
    x0 = 120 + d.textlength("The miller ", font=f)
    x1 = 120 + d.textlength("The miller signed", font=f)
    d.line([(x0, y + f.size + 8), (x1, y + f.size + 8)], fill=0, width=4)
    save(img, 'styles.bmp')


def form():
    """A form with dotted leaders, dashed and solid rules and boxes."""
    img, d = page(2200, 1600)
    f = font('DejaVuSans.ttf', 11)
    y = 120
    for label in ["Name", "Village", "Sacks of flour", "Date"]:
        d.text((150, y), label, font=f, fill=0)
        x = 150 + d.textlength(label, font=f) + 30
        while x < 1900:
            d.ellipse([x, y + 50, x + 7, y + 57], fill=0)
            x += 22
        y += 140
    # dashed rule
    for x in range(150, 2050, 60):
        d.line([(x, y + 40), (x + 35, y + 40)], fill=0, width=4)
    y += 120
    # check boxes with labels
    for i, label in enumerate(["Paid", "Delivered", "Returned"]):
        bx = 150 + i * 650
        d.rectangle([bx, y, bx + 60, y + 60], outline=0, width=5)
        d.text((bx + 90, y), label, font=f, fill=0)
    y += 160
    d.line([(150, y), (2050, y)], fill=0, width=5)
    d.text((150, y + 40), "Signature of the miller", font=f, fill=0)
    save(img, 'form.bmp')


def skew():
    """Text and rules rotated by 2.5 degrees."""
    img, d = page(2200, 1500)
    serif = font('DejaVuSerif.ttf', 11)
    d.line([(150, 120), (2050, 120)], fill=0, width=5)
    paragraph(d, (150, 180), ENGLISH, serif, 1900)
    d.line([(150, 1000), (2050, 1000)], fill=0, width=5)
    img = img.rotate(2.5, resample=Image.BICUBIC, expand=True, fillcolor=255)
    save(img, 'skew.bmp')


def shear():
    """A ruled table whose vertical rules lean while the horizontals stay level."""
    # enough rule length in both directions for the skew of vertical rules
    # to be measured apart from the page skew (smetric wants weight >= 6000
    # each way), which makes the preprocessing straighten them (OrtoMove)
    img, d = page(2200, 1900)
    serif = font('DejaVuSerif.ttf', 11)
    paragraph(d, (150, 80), ENGLISH[:200], serif, 1900)
    cols = [150, 450, 750, 1050, 1350, 1650, 1950]
    rows = [450, 600, 750, 900, 1050, 1200, 1350, 1500, 1650, 1800]
    for x in cols:
        d.line([(x, rows[0]), (x, rows[-1])], fill=0, width=5)
    for y in rows:
        d.line([(cols[0] - 40, y), (cols[-1] + 60, y)], fill=0, width=5)
    for r in range(len(rows) - 1):
        for c in range(len(cols) - 1):
            d.text((cols[c] + 40, rows[r] + 40), "cell %d" % (r * 10 + c + 11),
                   font=serif, fill=0)
    # horizontal shear: x' = x + k*y keeps horizontals level, tilts verticals
    k = 0.03
    img = img.transform(img.size, Image.AFFINE, (1, k, -k * img.size[1] / 2, 0, 1, 0),
                        resample=Image.BICUBIC, fillcolor=255)
    save(img, 'shear.bmp')


def grey():
    """8-bit grey page: a gradient background, mild noise and dark-grey text."""
    w, h = 1700, 1100
    img = Image.linear_gradient('L').resize((w, h)).point(lambda v: 255 - v // 4)
    rnd = random.Random(3)
    px = img.load()
    for _ in range(w * h // 40):
        x, y = rnd.randrange(w), rnd.randrange(h)
        px[x, y] = max(0, px[x, y] - rnd.randrange(30, 90))
    d = ImageDraw.Draw(img)
    serif = font('DejaVuSerif.ttf', 11)
    d.text((120, 60), "Grey Page", font=font('DejaVuSerif-Bold.ttf', 16), fill=40)
    paragraph(d, (120, 200), ENGLISH, serif, 1450, fill=60)
    save(img, 'grey.bmp', bits=8)


def colour():
    """24-bit page: coloured bands with dark text on them."""
    img, d = page(1600, 1000, mode='RGB', bg=(255, 255, 255))
    d.rectangle([0, 0, 1600, 300], fill=(255, 235, 200))
    d.rectangle([0, 650, 1600, 1000], fill=(210, 230, 255))
    serif = font('DejaVuSerif.ttf', 11)
    d.text((100, 80), "Colour Page", font=font('DejaVuSans-Bold.ttf', 18), fill=(120, 20, 20))
    paragraph(d, (100, 330), ENGLISH[:260], serif, 1400, fill=(20, 20, 90))
    paragraph(d, (100, 700), ENGLISH[260:480], serif, 1400, fill=(0, 60, 0))
    save(img, 'colour.bmp', bits=24)


def fax():
    """Text at fax resolution: 200 dpi across, 100 dpi down."""
    img, d = page(1700, 1100)
    serif = font('DejaVuSerif.ttf', 12)
    paragraph(d, (100, 80), ENGLISH, serif, 1500)
    img = img.resize((1700 * 2 // 3, 1100 // 3), Image.LANCZOS)
    save(img, 'fax.bmp', dpi=(200, 100))


def dotmatrix():
    """Text built from round dots on a grid, like a 9-pin printer."""
    src, d = page(1100, 420)
    mono = ImageFont.truetype(FONTS + 'DejaVuSansMono-Bold.ttf', 34)
    y = 20
    for line in ["INVOICE 1024  MILL OF THE VALLEY",
                 "FLOUR  40 SACKS     PRICE 12.50",
                 "BREAD  25 LOAVES    PRICE  3.75",
                 "TOTAL DUE                593.75"]:
        d.text((20, y), line, font=mono, fill=0)
        y += 95
    pitch = 3
    img, out = page(src.size[0] * 3, src.size[1] * 3)
    px = src.load()
    for y in range(0, src.size[1], pitch):
        for x in range(0, src.size[0], pitch):
            if px[x, y] < 128:
                cx, cy = x * 3, y * 3
                out.ellipse([cx, cy, cx + 6, cy + 6], fill=0)
    save(img, 'dotmatrix.bmp')


def language(name, text, title):
    img, d = page(2000, 1100)
    serif = font('DejaVuSerif.ttf', 11)
    d.text((150, 80), title, font=font('DejaVuSerif-Bold.ttf', 16), fill=0)
    paragraph(d, (150, 230), text, serif, 1700)
    save(img, name)


def blurred(name, text, title):
    """A page of small, blurred and speckled print at 200 dpi: letters read
    for others, that the word lists mend."""
    dpi = 200
    img = Image.new('L', (1650, 900), 255)
    d = ImageDraw.Draw(img)
    serif = ImageFont.truetype(FONTS + 'DejaVuSerif.ttf', round(8 * dpi / 72))
    d.text((110, 60), title, font=ImageFont.truetype(FONTS + 'DejaVuSerif-Bold.ttf', round(12 * dpi / 72)), fill=0)
    paragraph(d, (110, 160), text, serif, 1430)
    img = img.filter(ImageFilter.GaussianBlur(0.9))
    rnd = random.Random(7)
    px = img.load()
    for _ in range(int(img.size[0] * img.size[1] * 0.004)):
        x, y = rnd.randrange(img.size[0]), rnd.randrange(img.size[1])
        px[x, y] = 255 - px[x, y]
    save(img.point(lambda v: 255 if v > 150 else 0), name, dpi=(dpi, dpi))


def grid_text(d, cells, cols, rows, fnt, bold, pad=(30, 25)):
    """Text of cells; a cell is (row, col, text), text lines split on '\\n'."""
    for r, c, text in cells:
        y = rows[r] + pad[1]
        for line in text.split('\n'):
            d.text((cols[c] + pad[0], y), line, font=bold if r == 0 else fnt, fill=0)
            y += 50


def merged():
    """Ruled table with merged cells and cells of two lines."""
    img, d = page(2000, 1500)
    serif = font('DejaVuSerif.ttf', 11)
    bold = font('DejaVuSerif-Bold.ttf', 12)
    d.text((150, 80), "Harvest Report", font=font('DejaVuSerif-Bold.ttf', 14), fill=0)
    cols = [150, 600, 950, 1300, 1700]
    rows = [220, 330, 440, 600, 710, 820]
    w = 5
    hline = lambda y, x0, x1: d.line([(x0, y), (x1, y)], fill=0, width=w)
    vline = lambda x, y0, y1: d.line([(x, y0), (x, y1)], fill=0, width=w)
    # outer frame and full rules
    for y in (rows[0], rows[1], rows[3], rows[5]):
        hline(y, cols[0], cols[-1])
    vline(cols[0], rows[0], rows[-1])
    vline(cols[-1], rows[0], rows[-1])
    # header: "Field" over two rows, "Grain" over two columns
    hline(rows[2], cols[1], cols[-1])     # rows 1/2 split, not under "Field"
    vline(cols[1], rows[0], rows[-1])
    vline(cols[2], rows[1], rows[-1])     # "Grain" spans columns 1-2
    vline(cols[3], rows[0], rows[-1])
    hline(rows[4], cols[0], cols[1])      # last rows split only in column 0
    hline(rows[4], cols[3], cols[-1])
    cells = [
        (0, 0, "Field"), (0, 1, "Grain"), (0, 3, "Notes"),
        (1, 1, "Wheat"), (1, 2, "Barley"), (1, 3, "Dry spring"),
        (2, 0, "North\nmeadow"), (2, 1, "4200"), (2, 2, "3100"), (2, 3, "Early rain\nlate frost"),
        (3, 0, "River"), (3, 1, "5150"), (3, 2, "2800"), (3, 3, "Flooded"),
        (4, 0, "Hill"), (4, 3, "Fallow"),
    ]
    grid_text(d, cells, cols, rows, serif, bold)
    paragraph(d, (150, 930), ENGLISH, serif, 1700)
    save(img, 'merged.bmp')


def openside():
    """Table ruled only between columns and rows: no frame left and right."""
    img, d = page(2000, 1300)
    serif = font('DejaVuSerif.ttf', 11)
    paragraph(d, (150, 80), ENGLISH[:180], serif, 1700)
    cols = [150, 600, 1000, 1400, 1850]
    rows = [300, 410, 520, 630, 740]
    for y in rows:
        d.line([(cols[0], y), (cols[-1], y)], fill=0, width=5)
    for x in cols[1:-1]:
        d.line([(x, rows[0]), (x, rows[-1])], fill=0, width=5)
    data = [["Mill", "Stones", "Wheels", "Workers"],
            ["Upper", "2", "1", "6"],
            ["Lower", "4", "2", "11"],
            ["Valley", "3", "1", "8"]]
    cells = [(r, c, v) for r, row in enumerate(data) for c, v in enumerate(row)]
    grid_text(d, cells, cols, rows, serif, font('DejaVuSerif-Bold.ttf', 11))
    save(img, 'openside.bmp')


def borderless():
    """Columns of figures with no rules at all, between two paragraphs."""
    img, d = page(2000, 1500)
    serif = font('DejaVuSerif.ttf', 11)
    paragraph(d, (150, 80), ENGLISH[:240], serif, 1700)
    x = [150, 650, 1050, 1450]
    data = [["Village", "Sacks", "Loaves", "Price"],
            ["Ashford", "120", "860", "12.50"],
            ["Brook", "75", "410", "11.75"],
            ["Calder", "210", "1290", "10.90"],
            ["Dunmore", "40", "220", "14.20"],
            ["Elm Cross", "95", "630", "12.10"]]
    y = 360
    for r, row in enumerate(data):
        for c, v in enumerate(row):
            d.text((x[c], y), v, font=font('DejaVuSerif-Bold.ttf', 11) if r == 0 else serif, fill=0)
        y += 75
    paragraph(d, (150, y + 80), ENGLISH[240:], serif, 1700)
    save(img, 'borderless.bmp')


def typewriter():
    """A typed letter: a fixed-pitch face, two spaces after a full stop and
    indented paragraphs, which must stay text, then a typed table whose
    columns stand five spaces and more apart, which must be a table."""
    img, d = page(2900, 1900)
    mono = font('DejaVuSansMono.ttf', 12)
    step = round(mono.size * 1.6)
    lines = [
        "     The mill will open again on Monday.  The wheel has been mended",
        "and the race is clear.  Bring your grain early, as the first days",
        "are always busy.  We thank you for your patience this winter.",
        "",
        "     Prices stay as they were.  A sack of wheat is ground for one",
        "shilling, and rye for ten pence.  Oats are ground on Fridays only.",
        "If you need flour sent to the farm, tell the miller in advance.",
        "",
        "     The miller asks that carts wait in the yard.  The lane is",
        "narrow and the bridge is weak.  Thank you all for your help.",
        "",
        "     Grain           Sacks      Price      Day",
        "     Wheat           120        12.50      Monday",
        "     Rye             75         10.20      Tuesday",
        "     Oats            40         8.75       Friday",
        "     Barley          95         11.10      Thursday",
    ]
    # a typewriter's pitch: each letter in a cell wider than the face's own,
    # so that a word space is as wide as a letter and its gaps
    pitch = round(d.textlength('m', font=mono) * 1.25)
    y = 150
    for line in lines:
        for i, ch in enumerate(line):
            if ch != ' ':
                d.text((150 + i * pitch, y), ch, font=mono, fill=0)
        y += step
    save(img, 'typewriter.bmp')


def hrules():
    """A table with rules above, below and under its header only."""
    img, d = page(2000, 1200)
    serif = font('DejaVuSerif.ttf', 11)
    x = [200, 700, 1100, 1500]
    d.line([(150, 150), (1850, 150)], fill=0, width=4)
    d.line([(150, 245), (1850, 245)], fill=0, width=2)
    data = [["Month", "Rain", "Wind", "Sun"],
            ["March", "64", "18", "120"],
            ["April", "51", "15", "165"],
            ["May", "47", "12", "210"],
            ["June", "39", "10", "245"]]
    y = 175
    for r, row in enumerate(data):
        for c, v in enumerate(row):
            d.text((x[c], y), v, font=serif, fill=0)
        y += 100 if r == 0 else 75
    d.line([(150, y + 10), (1850, y + 10)], fill=0, width=4)
    paragraph(d, (150, y + 120), ENGLISH[:300], serif, 1700)
    save(img, 'hrules.bmp')


def main():
    os.makedirs(OUT, exist_ok=True)
    table()
    columns()
    styles()
    form()
    skew()
    shear()
    grey()
    colour()
    fax()
    dotmatrix()
    language('ukr.bmp', UKRAINIAN, "Старий млин")
    language('ger.bmp', GERMAN, "Die alte Mühle")
    language('rus.bmp', RUSSIAN, "Старая мельница")
    language('ruseng.bmp', RUSENG, "Новый двигатель")
    language('spa.bmp', SPANISH, "El viejo molino")
    language('rum.bmp', ROMANIAN, "Moara veche")
    language('tur.bmp', TURKISH, "Eski değirmen")
    language('lav.bmp', LATVIAN, "Vecās dzirnavas")
    language('ukreng.bmp', UKRENG, "Новий двигун")
    language('polukr.bmp', POLUKR, "Stary młyn — Старий млин")
    blurred('ukrbad.bmp', UKRAINIAN, "Старий млин")
    blurred('gerbad.bmp', GERMAN, "Die alte Mühle")
    merged()
    openside()
    borderless()
    hrules()
    typewriter()
    return 0


if __name__ == '__main__':
    sys.exit(main())
