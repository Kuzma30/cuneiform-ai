#!/usr/bin/env python3
"""Other ground-truth corpora as UNLV-style sets, for unlv_accuracy.py.

Each corpus becomes DATA-DIR/<set>.3B/: a pages file, and for each page an
image (.tif), its ground truth (.txt, UTF-8, the zones' text in reading
order) and its zones (.uzn: left top width height type, in reading order);
a lang file names Cuneiform's language, and a paragraphs file marks ground
truth with a paragraph a line (read without --keep-lines). Then

  unlv_accuracy.py run --data DATA-DIR --sets <set> --out OUT --order-free ...

  more_sets.py omni OmniDocBench.json IMAGE-DIR DATA-DIR
      OmniDocBench (opendatalab/OmniDocBench on Hugging Face; research use
      only): its English pages but handwritten notes, the text blocks,
      titles, headers, footers, captions and footnotes; blocks with
      formulas or letters Cuneiform's English does not read left out.
      A paragraph a line. Set: omni.
  more_sets.py page NAME LANG PAGE-XML-DIR IMAGE-DIR DATA-DIR
      pages with PAGE XML ground truth (PRImA), as the IMPACT ground truth
      of the KB (lab.kb.nl/dataset/ground-truth-impact-project, public
      domain): the text regions in reading order, their lines as lines.
      Set: NAME, read with Cuneiform's language LANG.
  more_sets.py ddi BOOK-DIR... DATA-DIR
      DDI-100 (github.com/machine-intelligence-laboratory/DDI-100), Russian
      and English: the original pages of the books (orig_texts/*.png, the
      text without its background) and their word boxes (orig_boxes/*.pkl),
      words gathered into lines; a line a zone. Set: ddi.

The images are written as TIFF, grey unless bitonal already. Characters
the transcribers could not read become UNLV's wildcard ~ (see clean()).
"""
import argparse
import os
import re
import sys
import unicodedata


def clean(text):
    """The ground truth as UNLV writes it: a character its transcriber could
    not read (U+FFFD, or one of the private use area) is the wildcard ~;
    ligatures as their letters, hyphens and full-width forms as ASCII."""
    out = []
    for ch in text:
        o = ord(ch)
        if o == 0xFFFD or 0xE000 <= o <= 0xF8FF:
            out.append('~')
        elif 0xFB00 <= o <= 0xFB06 or o in (0x132, 0x133) or 0xFF01 <= o <= 0xFF5E:
            out.append(unicodedata.normalize('NFKC', ch))
        elif o in (0x2010, 0x2011):
            out.append('-')
        else:
            out.append(ch)
    return ''.join(out)


def save_tif(src, dst, dpi=None):
    from PIL import Image
    if os.path.exists(dst) and os.path.getmtime(dst) >= os.path.getmtime(src):
        return None  # made before
    with Image.open(src) as im:
        im.load()
        if dpi is None:
            dpi = im.info.get('dpi')
        if im.mode != '1':
            im = im.convert('L')
        kw = {'compression': 'group4' if im.mode == '1' else 'tiff_lzw'}
        if dpi:
            kw['dpi'] = tuple(int(round(float(v))) for v in dpi[:2])
        im.save(dst, **kw)
        return im.size


def write_set(data, name, pages, lang, paragraphs=False):
    """pages: (page id, image source, [(l, t, w, h, text)], dpi or None),
    zones in reading order; a zone's text may hold several lines."""
    root = os.path.join(data, name + '.3B')
    folder = os.path.join(root, '0')
    os.makedirs(folder, exist_ok=True)
    listed = []
    for page, image, zones, dpi in pages:
        page = re.sub(r'[^\w.-]+', '_', page)  # a file name, one word
        zones = [z for z in zones if z[2] > 0 and z[3] > 0 and z[4].strip()]
        if not zones:
            continue
        stem = os.path.join(folder, page + '.3B')
        try:
            save_tif(image, stem + '.tif', dpi)
        except Exception as e:  # a broken image: the page left out
            print('%s: %s' % (image, e), file=sys.stderr)
            continue
        with open(stem + '.txt', 'w', encoding='utf-8') as f:
            f.write('\n'.join(clean(z[4].strip()) for z in zones) + '\n')
        with open(stem + '.uzn', 'w', encoding='utf-8') as f:
            for l, t, w, h, _ in zones:
                f.write('%d %d %d %d Text\n' % (l, t, w, h))
        listed.append(page)
    with open(os.path.join(root, 'pages'), 'w') as f:
        f.writelines('%s.3B 0\n' % p for p in listed)
    with open(os.path.join(root, 'lang'), 'w') as f:
        f.write(lang + '\n')
    marker = os.path.join(root, 'paragraphs')
    if paragraphs:
        open(marker, 'w').close()
    elif os.path.exists(marker):
        os.remove(marker)
    print('%s: %d pages' % (name, len(listed)))


def box(xs, ys):
    l, t = int(min(xs)), int(min(ys))
    return l, t, int(max(xs) + 0.999) - l, int(max(ys) + 0.999) - t


# ---------------------------------------------------------------- omni

OMNI_KINDS = {'text_block', 'title', 'header', 'footer', 'page_number', 'figure_caption',
              'table_caption', 'equation_caption', 'reference', 'page_footnote',
              'table_footnote', 'figure_footnote'}


def latin_text(text):
    """Text Cuneiform's English can read: Latin letters, digits, punctuation
    and symbols; no formulas."""
    if '$' in text or '\\' in text:
        return False
    for ch in text:
        if ord(ch) < 0x250 or ch.isspace():
            continue
        cat = unicodedata.category(ch)
        if cat[0] in 'PSZ' or 0x2000 <= ord(ch) <= 0x206F:
            continue
        return False
    return True


def omni(args):
    import json
    with open(args.json, encoding='utf-8') as f:
        doc = json.load(f)
    pages = []
    for p in doc:
        info = p['page_info']
        attr = info['page_attribute']
        if attr.get('language') != 'english' or attr.get('data_source') == 'note':
            continue
        image = os.path.join(args.images, info['image_path'])
        if not os.path.exists(image):
            continue
        zones = []
        for b in sorted((b for b in p['layout_dets'] if b.get('order') is not None),
                        key=lambda b: b['order']):
            text = re.sub(r'\s+', ' ', b.get('text') or '').strip()
            if b['category_type'] not in OMNI_KINDS or b.get('ignore') or not text or not latin_text(text):
                continue
            poly = b['poly']
            zones.append(box(poly[0::2], poly[1::2]) + (text,))
        # 200 dpi or so: the page's long side as 11 inches
        dpi = round(max(info['width'], info['height']) / 11.0)
        pages.append((os.path.splitext(info['image_path'])[0], image, zones, (dpi, dpi)))
    write_set(args.data, 'omni', pages, 'eng', paragraphs=True)


# ---------------------------------------------------------------- PAGE XML

def page_xml(args):
    import xml.etree.ElementTree as ET

    def local(tag):
        return tag.rsplit('}', 1)[-1]

    def points(el):
        for c in el:
            if local(c.tag) == 'Coords':
                if c.get('points'):
                    pts = [tuple(map(float, p.split(','))) for p in c.get('points').split()]
                else:
                    pts = [(float(q.get('x')), float(q.get('y'))) for q in c if local(q.tag) == 'Point']
                return pts
        return []

    def unicode_of(el):
        for c in el:
            if local(c.tag) == 'TextEquiv':
                for u in c:
                    if local(u.tag) == 'Unicode':
                        return u.text or ''
        return ''

    images = {}
    for dirpath, _, files in os.walk(args.images):
        for f in files:
            if f.lower().endswith(('.tif', '.tiff', '.png', '.jpg')):
                images[os.path.splitext(f)[0]] = os.path.join(dirpath, f)
    pages = []
    for dirpath, _, files in os.walk(args.xml):
        for f in sorted(files):
            if not f.endswith('.xml'):
                continue
            root = ET.parse(os.path.join(dirpath, f)).getroot()
            page = next((e for e in root.iter() if local(e.tag) == 'Page'), None)
            if page is None:
                continue
            stem = os.path.splitext(page.get('imageFilename') or f)[0]
            image = images.get(os.path.basename(stem)) or images.get(os.path.splitext(f)[0])
            if not image:
                continue
            order = [r.get('regionRef') for r in sorted(
                (e for e in root.iter() if local(e.tag) == 'RegionRefIndexed'),
                key=lambda e: int(e.get('index')))]
            regions = {r.get('id'): r for r in root.iter() if local(r.tag) == 'TextRegion'}
            ids = [i for i in order if i in regions] + [i for i in regions if i not in order]
            zones = []
            for rid in ids:
                region = regions[rid]
                lines = [unicode_of(l) for l in region if local(l.tag) == 'TextLine']
                lines = [l.strip() for l in lines if l.strip()]
                if not lines:
                    text = unicode_of(region).strip()
                    lines = [l.strip() for l in text.split('\n') if l.strip()]
                pts = points(region)
                if lines and pts:
                    zones.append(box([p[0] for p in pts], [p[1] for p in pts]) + ('\n'.join(lines),))
            pages.append((os.path.basename(stem), image, zones, None))
    write_set(args.data, args.name, pages, args.lang)


# ---------------------------------------------------------------- DDI-100

def ddi_load(path):
    """A DDI-100 box file: a pickle, of lists, dicts, strings and numpy
    arrays; nothing else is let in (a pickle can run any code)."""
    import pickle
    allowed = {('numpy.core.multiarray', '_reconstruct'), ('numpy._core.multiarray', '_reconstruct'),
               ('numpy', 'ndarray'), ('numpy', 'dtype'), ('numpy.core.multiarray', 'scalar'),
               ('numpy._core.multiarray', 'scalar'), ('builtins', 'slice')}

    class Safe(pickle.Unpickler):
        def find_class(self, module, name):
            if (module, name) in allowed:
                return super().find_class(module, name)
            raise pickle.UnpicklingError('%s.%s not allowed' % (module, name))

    with open(path, 'rb') as f:
        return Safe(f, encoding='latin-1').load()


def ddi_lines(words):
    """Words ((l, t, r, b), text) gathered into lines, top to bottom, each
    left to right: a word joins a line it overlaps by half its height and
    that ends not far left of it."""
    lines = []
    for (l, t, r, b), text in sorted(words, key=lambda w: (w[0][1] + w[0][3], w[0][0])):
        h = b - t
        best = None
        for line in lines:
            lt, lb, lr = line['t'], line['b'], line['r']
            overlap = min(b, lb) - max(t, lt)
            if overlap >= 0.5 * min(h, lb - lt) and l > lr - h and l - lr < 3 * h:
                best = line
                break
        if best is None:
            lines.append({'l': l, 't': t, 'r': r, 'b': b, 'words': [(l, text)]})
        else:
            best['words'].append((l, text))
            best['l'], best['t'] = min(best['l'], l), min(best['t'], t)
            best['r'], best['b'] = max(best['r'], r), max(best['b'], b)
    lines.sort(key=lambda x: (x['t'], x['l']))
    return [((x['l'], x['t'], x['r'] - x['l'], x['b'] - x['t']),
             ' '.join(w for _, w in sorted(x['words']))) for x in lines]


def ddi(args):
    import numpy as np  # noqa: F401  (for the pickles)
    pages = []
    for book in args.books:
        name = os.path.basename(os.path.normpath(book))
        boxes = os.path.join(book, 'orig_boxes')
        for f in sorted(os.listdir(boxes), key=lambda f: (len(f), f)):
            if not f.endswith('.pkl'):
                continue
            n = f[:-4]
            image = os.path.join(book, 'orig_texts', n + '.png')
            if not os.path.exists(image):
                continue
            words = []
            for w in ddi_load(os.path.join(boxes, f)):
                text = (w.get('text') or '').strip()
                if not text:
                    continue
                corners = np.asarray(w['box'], dtype=float)  # [y, x] corners
                ys, xs = corners[:, 0], corners[:, 1]
                words.append(((xs.min(), ys.min(), xs.max(), ys.max()), text))
            zones = []
            for (l, t, w, h), text in ddi_lines(words):
                pad = max(2, int(h * 0.15))
                zones.append((int(l) - pad, int(t) - pad, int(w) + 2 * pad, int(h) + 2 * pad, text))
            pages.append(('%s_%s' % (name, n), image, zones, (300, 300)))
    write_set(args.data, 'ddi', pages, 'ruseng')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='command', required=True)
    o = sub.add_parser('omni')
    o.add_argument('json')
    o.add_argument('images')
    o.add_argument('data')
    g = sub.add_parser('page')
    g.add_argument('name')
    g.add_argument('lang')
    g.add_argument('xml')
    g.add_argument('images')
    g.add_argument('data')
    d = sub.add_parser('ddi')
    d.add_argument('books', nargs='+')
    d.add_argument('data')
    a = p.parse_args()
    {'omni': omni, 'page': page_xml, 'ddi': ddi}[a.command](a)
    return 0


if __name__ == '__main__':
    sys.exit(main())
