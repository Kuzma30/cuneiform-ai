#!/usr/bin/env python3
"""Accuracy of Cuneiform on the UNLV-ISRI test sets (bus, doe3, mag, news:
English business letters, Department of Energy reports, magazines and
newspapers; spn: Spanish newspapers), 300 dpi bitonal ("3B"), the sets the
Fourth Annual Test of OCR Accuracy (1995) and Tesseract's UNLV tests use;
and two more of the same collection that Tesseract's tests leave out
(legal: English legal documents; rep: English reports and letters).

  unlv_accuracy.py fetch DATA-DIR
      downloads and unpacks the sets (about 150 MB) into DATA-DIR
      (--sets bus,news for some)
  unlv_accuracy.py selftest
      checks the order-free measures (--order-free) on small cases
  unlv_accuracy.py run --data DATA-DIR --out OUT-DIR [options]
      recognizes the pages and measures them; OUT-DIR gets the text of
      each page, pages.csv (a line a page) and summary.txt

Each page is recognized zone by zone, as in Tesseract's test: the page's
.uzn file lists the text zones in reading order, each is cut out and the
zones of a page go to cuneiform together, each read as one column
(--singlecolumn, like Tesseract's --psm 6 there) (--whole-page recognizes the page
with Cuneiform's own layout analysis instead, which also tests it).
Cuneiform gets --keep-lines, so that its text keeps the page's lines and
the words broken at their ends, as the ground truth does (--paragraphs
leaves it out: lines joined into paragraphs then count as errors).

Measures, like the ISRI tools' accuracy and wordacc:
  character errors  the fewest characters to insert, delete or change to
                    turn the result into the ground truth; accuracy is
                    (characters - errors) / characters
  word errors       ground truth words missing from the longest common
                    subsequence of the two word sequences; accuracy is
                    (words - errors) / words
A ~ in the ground truth stands for a character that could not be typed
(dot leaders, symbols) and matches any one character, as with the ISRI
tools. Before the comparison both texts lose blank lines, leading and trailing
spaces and repeated spaces (tabs count as spaces); a word is a run of
letters and digits. The figures come close to the ISRI tools' but are not
theirs, so compare them with runs of this script (--baseline) rather than
with published tables.

--order-free adds measures that do not depend on the order of the text,
for whole pages read with Cuneiform's layout analysis (--whole-page): the
plain measures count text read in another order than the ground truth's,
and text outside the zones the ground truth transcribed, as errors. The
page is read once more as TSV; only the words in the zones of the .uzn
file are compared; the lines are matched in any order, a line split or
joined costing nothing (flexible character accuracy, after Clausner et al.
2020); and the words are compared as a bag (recall, and the words of the
result not in the truth). See "order-free measures" below.

--distort turns or bends every page before recognition, to see how
Cuneiform copes (it straightens and turns pages unless told otherwise:
--cuneiform-args "--deskew off --orientation off" compares). A
comma-separated list of distortions, each measured on its own:
  none       the page as it is
  rot:D      turned D degrees counterclockwise (rot:-3 clockwise)
  turn:N     turned N = 90, 180 or 270 degrees clockwise
  persp:K    in perspective: the top edge narrower by K of the width
The distorted page is made bilevel again, like the 3B scans, and is
recognized whole (the zones no longer fit it), so compare with "none".

Needs numpy and Pillow (for the zones and distortions).
"""
import argparse, csv, gzip, io, json, os, re, shlex, shutil, subprocess, sys, tarfile, tempfile, time, urllib.request
from concurrent.futures import ThreadPoolExecutor

SETS = ['bus', 'doe3', 'mag', 'news', 'spn', 'legal', 'rep']
LANG = {'spn': 'spa'}
SOURCES = [
    'https://sourceforge.net/projects/isri-ocr-evaluation-tools-alt/files/%s.3B.tar.gz/download',
    'https://storage.googleapis.com/google-code-archive-downloads/v2/code.google.com/isri-ocr-evaluation-tools/%s.3B.tar.gz',
]
# Tesseract's test leaves this page out: it crashed Tesseract
SKIP = {('spn', '7733_005.3B')}


# ------------------------------------------------------------------ fetch

def fetch(dest, sets):
    os.makedirs(dest, exist_ok=True)
    for name in sets:
        if os.path.exists(os.path.join(dest, name + '.3B', 'pages')):
            print(name, 'already there')
            continue
        data = None
        for url in SOURCES:
            for attempt in range(3):
                try:
                    with urllib.request.urlopen(url % name, timeout=120) as r:
                        blob = r.read()
                    gzip.decompress(blob)	# a broken transfer fails here
                    data = blob
                    break
                except Exception as e:
                    print('%s: %s (%s)' % (name, e, url % name), file=sys.stderr)
            if data:
                break
        if not data:
            sys.exit('could not download ' + name)
        with tarfile.open(fileobj=io.BytesIO(data)) as tar:
            for member in tar.getmembers():
                target = os.path.realpath(os.path.join(dest, member.name))
                if not target.startswith(os.path.realpath(dest) + os.sep) or not (member.isfile() or member.isdir()):
                    sys.exit('unexpected member %s in %s' % (member.name, name))
            tar.extractall(dest)
        print(name, 'unpacked')


# ------------------------------------------------------------ distortions

def parse_distortions(spec):
    result = []
    for item in spec.split(','):
        item = item.strip()
        kind, _, value = item.partition(':')
        try:
            if kind == 'none' and not value:
                result.append((item, kind, 0.0))
            elif kind == 'rot':
                result.append((item, kind, float(value)))
            elif kind == 'turn' and value in ('90', '180', '270'):
                result.append((item, kind, int(value)))
            elif kind == 'persp' and 0 < float(value) < 0.5:
                result.append((item, kind, float(value)))
            else:
                raise ValueError
        except ValueError:
            sys.exit('bad distortion %r (none, rot:D, turn:90|180|270, persp:K with 0 < K < 0.5)' % item)
    return result


def perspective_coeffs(size, k):
    """PIL's perspective coefficients for a page whose top edge is k narrower."""
    import numpy as np
    w, h = size
    d = w * k / 2
    target = [(0, 0), (w, 0), (w, h), (0, h)]	# output corners ...
    source = [(-d, 0), (w + d, 0), (w, h), (0, h)]	# ... come from these: the top spreads out
    rows, rhs = [], []
    for (x, y), (u, v) in zip(target, source):
        rows.append([x, y, 1, 0, 0, 0, -u * x, -u * y]); rhs.append(u)
        rows.append([0, 0, 0, x, y, 1, -v * x, -v * y]); rhs.append(v)
    return np.linalg.solve(np.array(rows, float), np.array(rhs, float)).tolist()


def distort(image_path, kind, value, out_path):
    from PIL import Image
    with Image.open(image_path) as im:
        dpi = tuple(int(round(float(v))) for v in im.info.get('dpi', (300, 300)))
        page = im.convert('L')
    if kind == 'rot' and value:
        page = page.rotate(value, resample=Image.BICUBIC, expand=True, fillcolor=255)
    elif kind == 'turn':
        page = page.transpose({90: Image.ROTATE_270, 180: Image.ROTATE_180, 270: Image.ROTATE_90}[value])
    elif kind == 'persp':
        page = page.transform(page.size, Image.PERSPECTIVE, perspective_coeffs(page.size, value),
                              Image.BICUBIC, fillcolor=255)
    page.point(lambda p: 255 if p >= 128 else 0).convert('1').save(out_path, dpi=dpi)


# --------------------------------------------------------------- measures

def normalize(text):
    text = text.replace('\r', '').replace('\t', ' ').replace('\f', '\n')
    lines = (re.sub(' +', ' ', line).strip() for line in text.split('\n'))
    return '\n'.join(line for line in lines if line)


def words(text):
    return re.findall(r'[^\W_]+', text)


def edit_distance(truth, result, wildcard=None):
    """Levenshtein distance; a row at a time, the insertions of a row as a
    running minimum, so that numpy does the inner loop. A wildcard
    character of the truth matches any one character of the result."""
    import numpy as np
    if not truth or not result:
        return len(truth) + len(result)
    x = np.frombuffer(truth.encode('utf-32-le'), dtype=np.uint32)
    y = np.frombuffer(result.encode('utf-32-le'), dtype=np.uint32)
    any_char = ord(wildcard) if wildcard else -1
    m = len(y)
    idx = np.arange(m + 1)
    prev = idx.copy()
    row = np.empty(m + 1, dtype=np.int64)
    for i in range(1, len(x) + 1):
        row[0] = i
        cost = 0 if x[i - 1] == any_char else (y != x[i - 1])
        np.minimum(prev[1:] + 1, prev[:-1] + cost, out=row[1:])
        prev = np.minimum.accumulate(row - idx) + idx
    return int(prev[m])


def common_words(a, b):
    """Length of the longest common subsequence of two word lists."""
    import numpy as np
    if not a or not b:
        return 0
    ids = {}
    x = np.array([ids.setdefault(w, len(ids)) for w in a])
    y = np.array([ids.setdefault(w, len(ids)) for w in b])
    prev = np.zeros(len(y) + 1, dtype=np.int64)
    cand = np.zeros(len(y) + 1, dtype=np.int64)
    for i in range(len(x)):
        cand[1:] = np.maximum(prev[1:], prev[:-1] + (y == x[i]))
        prev = np.maximum.accumulate(cand)
    return int(prev[-1])


def measure(truth, result, wildcard='~'):
    t, r = normalize(truth), normalize(result)
    tw, rw = words(t), words(r)
    return {'chars': len(t), 'char_errors': edit_distance(t, r, wildcard),
            'words': len(tw), 'word_errors': len(tw) - common_words(tw, rw)}


# ------------------------------------------------------- order-free measures
#
# A whole page read with Cuneiform's own layout analysis is not read in the
# order of the ground truth, and it has text the ground truth leaves out
# (the zones transcribed are not all the page). measure() counts both as
# errors. These measures do not:
#
#  - The words of the result are those of its TSV whose centre lies in a
#    zone of the .uzn file (widened by ZONE_MARGIN pixels); the others are
#    counted apart (outside_words) and not compared. A page Cuneiform
#    turned or straightened is compared whole, its boxes being those of the
#    turned page (unfiltered).
#  - Flexible character errors, after Clausner, Pletschacher and
#    Antonacopoulos, "Flexible character accuracy measure for reading-order-
#    independent evaluation" (Pattern Recognition Letters 131, 2020): the
#    lines of the two texts are matched greedily, the match that gets the
#    most characters right first; the shorter line of a match is aligned
#    with the best stretch of the longer, whose parts left and right of it
#    go back to be matched again (a line split in two columns, or two
#    lines read as one, costs nothing more); crumbs left over that cost less
#    to take in are taken in. A match must get at least half of its
#    characters right; lines read worse are then paired as the edit
#    distance would pair them, where that costs less than leaving them
#    unmatched. Errors are the edit distances of the matches and the
#    characters of both sides left unmatched; accuracy is
#    (characters - errors) / characters, line breaks not counted. On zones
#    read alone it comes within a few per cent of the plain measure.
#  - Bag of words: the words of the truth found among those of the result,
#    each word as often as it is in both (recall), and the words of the
#    result that are not in the truth (extra_words).

ZONE_MARGIN = 15


def _codes(text):
    import numpy as np
    return np.frombuffer(text.encode('utf-32-le'), dtype=np.uint32)


def _semiglobal(x, y, wx, wy):
    """Edit distance of all of x against the best stretch of y, and where the
    stretch ends (exclusive). wx, wy: wildcard codes of each side (-1: none)."""
    import numpy as np
    m = len(y)
    idx = np.arange(m + 1)
    prev = np.zeros(m + 1, dtype=np.int64)	# a stretch may start anywhere in y
    row = np.empty(m + 1, dtype=np.int64)
    wild_y = (y == wy) if wy >= 0 else None
    for i in range(1, len(x) + 1):
        row[0] = i
        if x[i - 1] == wx:
            cost = 0
        else:
            cost = (y != x[i - 1])
            if wild_y is not None:
                cost = cost & ~wild_y
        np.minimum(prev[1:] + 1, prev[:-1] + cost, out=row[1:])
        prev = np.minimum.accumulate(row - idx) + idx
    end = int(np.argmin(prev))
    return int(prev[end]), end


def _align(short, long, wild_short, wild_long):
    """(cost, start, end) of short against its best stretch long[start:end]."""
    x, y = _codes(short), _codes(long)
    cost, end = _semiglobal(x, y, wild_short, wild_long)
    # the start: the same alignment from the end backwards
    _, back = _semiglobal(x[::-1], y[:end][::-1], wild_short, wild_long)
    return cost, end - back, end


def _trigrams(text):
    # without spaces: words run together or split apart still share them
    t = ' %s ' % ''.join(text.lower().split())
    return {t[i:i + 3] for i in range(len(t) - 2)}


def flexible_errors(truth_lines, result_lines, wildcard='~'):
    """(characters, errors) of the result's lines against the truth's, in no
    order (see above)."""
    import heapq
    wild = ord(wildcard) if wildcard else -1
    chars = sum(len(t) for t in truth_lines)
    pools = ({}, {})	# 0: truth, 1: result; id -> text
    grams = ({}, {})
    ids = [0]
    heap = []

    def add(side, text):
        text = text.strip()
        if not text:
            return
        ids[0] += 1
        key = ids[0]
        pools[side][key] = text
        grams[side][key] = _trigrams(text)
        other = 1 - side
        for okey, otext in pools[other].items():
            # a match gets half of the shorter line right, so the two share
            # a good part of its trigrams; others are not aligned at all
            shared = len(grams[side][key] & grams[other][okey])
            if 4 * shared < min(len(grams[side][key]), len(grams[other][okey])) and min(len(text), len(otext)) > 3:
                continue
            t, r = (text, otext) if side == 0 else (otext, text)
            tk, rk = (key, okey) if side == 0 else (okey, key)
            if len(t) <= len(r):
                cost, a, b = _align(t, r, wild, -1)
                longer = r
            else:
                cost, a, b = _align(r, t, -1, wild)
                longer = t
            rest = len(longer[:a].strip()) + len(longer[b:].strip())
            if rest:
                # what is left of the longer line goes back to be matched,
                # unless it is crumbs (no longer than the match's errors) and
                # taking it in costs less than leaving it unmatched: an
                # alignment that could stop here or there, or the ends of a
                # line read badly; a line that holds a second one is split
                whole = edit_distance(t, r, wildcard)
                if whole - cost < rest and rest <= max(2, cost):
                    cost, a, b = whole, 0, len(longer)
            right = min(len(t), len(r)) - cost
            if 2 * right >= min(len(t), len(r)) and right > 0:
                heapq.heappush(heap, (-right, cost, tk, rk, a, b))

    for line in truth_lines:
        add(0, line)
    for line in result_lines:
        add(1, line)
    errors = 0
    while heap:
        _, cost, tk, rk, a, b = heapq.heappop(heap)
        if tk not in pools[0] or rk not in pools[1]:
            continue	# one side was matched already
        t, r = pools[0].pop(tk), pools[1].pop(rk)
        errors += cost
        # the longer line's parts left and right of the match go back
        if len(t) <= len(r):
            add(1, r[:a]); add(1, r[b:])
        else:
            add(0, t[:a]); add(0, t[b:])
    # lines read too badly for a match above: paired as the edit distance
    # pairs garbage with what it stands for, when that costs less than
    # leaving both unmatched (the most saved first)
    pairs = []
    for tk, t in pools[0].items():
        for rk, r in pools[1].items():
            if min(len(t), len(r)) * 2 >= max(len(t), len(r)):
                saved = len(t) + len(r) - edit_distance(t, r, wildcard)
                if saved > 0:
                    pairs.append((-saved, tk, rk))
    for saved, tk, rk in sorted(pairs):
        if tk in pools[0] and rk in pools[1]:
            errors += len(pools[0].pop(tk)) + len(pools[1].pop(rk)) + saved
    errors += sum(len(t) for t in pools[0].values()) + sum(len(r) for r in pools[1].values())
    return chars, errors


def read_tsv(path):
    """The words of a TSV result: (page, block, paragraph, line, left, top,
    width, height, text)."""
    found = []
    try:
        with open(path, encoding='utf-8', errors='replace') as f:
            for line in f:
                p = line.rstrip('\n').split('\t')
                if len(p) < 12 or p[0] != '5':
                    continue
                try:
                    nums = [int(v) for v in p[1:5] + p[6:10]]
                except ValueError:
                    continue
                found.append(tuple(nums[:4]) + tuple(nums[4:]) + (p[11],))
    except OSError:
        pass
    return found


def order_free(truth, tsv_words, boxes):
    """Order-free measures of a page; boxes: the zones to keep words of, or
    None to keep them all."""
    import collections
    kept, outside = [], 0
    for page, block, par, line, l, t, w, h, text in tsv_words:
        cx, cy = l + w / 2.0, t + h / 2.0
        if boxes is None or any(zl - ZONE_MARGIN <= cx <= zl + zw + ZONE_MARGIN and
                                zt - ZONE_MARGIN <= cy <= zt + zh + ZONE_MARGIN for zl, zt, zw, zh in boxes):
            kept.append(((page, block, par, line), text))
        else:
            outside += 1
    lines, order = {}, []
    for key, text in kept:
        if key not in lines:
            lines[key] = []
            order.append(key)
        lines[key].append(text)
    result_lines = [normalize(' '.join(lines[k])) for k in order]
    truth_text = normalize(truth)
    chars, errors = flexible_errors(truth_text.split('\n'), result_lines)
    tw = collections.Counter(words(truth_text))
    rw = collections.Counter(words(' '.join(result_lines)))
    found = sum((tw & rw).values())
    return {'flex_chars': chars, 'flex_errors': errors, 'bag_words': sum(tw.values()),
            'bag_found': found, 'extra_words': sum(rw.values()) - found, 'outside_words': outside}


# -------------------------------------------------------------------- run

def read_text(path):
    """A ground truth file: UTF-8 (the sets more_sets.py makes), else
    Latin-1 (UNLV)."""
    with open(path, 'rb') as f:
        data = f.read()
    try:
        return data.decode('utf-8')
    except UnicodeDecodeError:
        return data.decode('latin-1')


def set_option(data, name, option):
    """A set's own setting, the first line of the file of its name in the
    set's folder (lang: Cuneiform's language; paragraphs: present when the
    ground truth has a paragraph a line), or None."""
    path = os.path.join(data, name + '.3B', option)
    if not os.path.exists(path):
        return None
    with open(path, encoding='utf-8') as f:
        return (f.readline().strip() or 'yes')


def pages_of(data, name):
    """(page id, its folder) as the set's pages file lists them."""
    root = os.path.join(data, name + '.3B')
    with open(os.path.join(root, 'pages')) as f:
        for line in f:
            parts = line.split()
            if len(parts) >= 2 and (name, parts[0]) not in SKIP:
                yield parts[0], os.path.join(root, parts[1])


def zones(folder, page):
    """Rectangles (left, top, width, height) of the .uzn file, in order."""
    result = []
    path = os.path.join(folder, page + '.uzn')
    if not os.path.exists(path):
        return result
    for line in read_text(path).split('\n'):
        parts = line.split()
        if len(parts) >= 4 and all(p.lstrip('-').isdigit() for p in parts[:4]):
            l, t, w, h = map(int, parts[:4])
            if w > 0 and h > 0:
                result.append((l, t, w, h))
    return result


def recognize(args, name, page, folder, workdir, variant=None):
    image = os.path.join(folder, page + '.tif')
    out = os.path.join(workdir, page + ('.%s' % variant[0].replace(':', '_') if variant else '') + '.txt')
    inputs = [image]
    if variant:
        path = out[:-4] + '.bmp'
        distort(image, variant[1], variant[2], path)
        inputs = [path]
    elif not args.whole_page:
        from PIL import Image
        boxes = zones(folder, page)
        if boxes:
            inputs = []
            with Image.open(image) as im:
                im.load()
                dpi = tuple(int(round(float(v))) for v in im.info.get('dpi', (300, 300)))
                for k, (l, t, w, h) in enumerate(boxes):
                    crop = im.crop((max(l, 0), max(t, 0), min(l + w, im.width), min(t + h, im.height)))
                    if crop.width < 8 or crop.height < 8:
                        continue
                    path = os.path.join(workdir, '%s.z%02d.bmp' % (page, k))
                    # bitonal pages stay so (to bitonal others would be
                    # dithered), grey ones grey, colour ones colour
                    crop.convert('1' if im.mode == '1' else 'L' if im.mode in ('L', 'I;16', 'I', 'LA')
                                 else 'RGB').save(path, dpi=dpi)
                    inputs.append(path)
    lang = set_option(args.data, name, 'lang') or LANG.get(name, 'eng')
    cmd = [args.cuneiform, '-l', lang, '-f', 'text', '-o', out]
    if inputs[0] != image and not variant and not args.zone_layout:
        cmd.append('--singlecolumn')	# a zone is one block, as Tesseract's --psm 6
    if args.keep_lines and not set_option(args.data, name, 'paragraphs'):
        cmd.append('--keep-lines')	# the ground truth has the page's lines and broken words
    cmd += shlex.split(args.cuneiform_args or '') + inputs
    started = time.time()
    proc = subprocess.run(cmd, capture_output=True, timeout=args.timeout)
    seconds = time.time() - started
    try:
        with open(out, encoding='utf-8', errors='replace') as f:
            text = f.read()
    except OSError:
        text = ''
    tsv = None
    if args.order_free:
        # the same reading as TSV, for the words' boxes and lines
        tsv_out = out[:-4] + '.tsv'
        tsv_cmd = cmd[:]
        tsv_cmd[tsv_cmd.index('-f') + 1] = 'tsv'
        tsv_cmd[tsv_cmd.index('-o') + 1] = tsv_out
        tsv_proc = subprocess.run(tsv_cmd, capture_output=True, timeout=args.timeout)
        said = (tsv_proc.stdout + tsv_proc.stderr).decode('utf-8', 'replace')
        tsv = {'words': read_tsv(tsv_out),
               # boxes of a turned page are not on the ground truth's page
               'turned': bool(re.search(r'straightened|turned \d+ degrees', said))}
    for path in inputs:
        if path != image:
            os.remove(path)
    return text, proc.returncode, seconds, tsv


def run_page(args, name, page, folder, variant=None):
    workdir = os.path.join(args.out, name)
    try:
        text, rc, seconds, tsv = recognize(args, name, page, folder, workdir, variant)
    except subprocess.TimeoutExpired:
        text, rc, seconds, tsv = '', 'timeout', args.timeout, ({'words': [], 'turned': False} if args.order_free else None)
    truth = read_text(os.path.join(folder, page + '.txt'))
    m = measure(truth, text, None if args.tilde_literal else '~')
    if tsv is not None:
        # zones read alone hold only zone text; a whole page is cut to the zones
        filtered = args.whole_page and not variant and not tsv['turned']
        m.update(order_free(truth, tsv['words'], zones(folder, page) if filtered else None))
        m['unfiltered'] = int(args.whole_page and not filtered)
    m.update({'set': name, 'page': page, 'rc': rc, 'seconds': round(seconds, 2),
              'distortion': variant[0] if variant else ''})
    return m


def accuracy(n, errors):
    return 100.0 * (n - errors) / n if n else 0.0


def set_names(rows):
    """The sets of the rows: the UNLV ones in their order, then the others."""
    seen = set(r['set'] for r in rows)
    return [s for s in SETS if s in seen] + sorted(seen - set(SETS))


def summarize(rows, baseline):
    lines = ['%-11s %-9s %8s %8s %8s %8s %8s %8s %6s' % (
        'Testset', 'Pages', 'Chars', 'Errors', 'Acc', 'Words', 'Errors', 'Acc', 'Change')]
    totals = {}
    for name in set_names(rows) + ['Total']:
        sel = [r for r in rows if r['set'] == name or name == 'Total']
        if not sel:
            continue
        t = {k: sum(r[k] for r in sel) for k in ('chars', 'char_errors', 'words', 'word_errors')}
        t['pages'] = len(sel)
        t['failed'] = sum(1 for r in sel if r['rc'] != 0)
        totals[name] = t
        change = ''
        if baseline and name in baseline and baseline[name]['char_errors'] and baseline[name]['pages'] == t['pages']:
            change = '%+.1f%%' % (100.0 * (t['char_errors'] - baseline[name]['char_errors']) /
                                  baseline[name]['char_errors'])
        lines.append('%-11s %-9s %8d %8d %7.2f%% %8d %8d %7.2f%% %6s' % (
            name + '.3B' if name != 'Total' else name,
            '%d%s' % (t['pages'], ' (%d failed)' % t['failed'] if t['failed'] else ''),
            t['chars'], t['char_errors'], accuracy(t['chars'], t['char_errors']),
            t['words'], t['word_errors'], accuracy(t['words'], t['word_errors']), change))
    return '\n'.join(lines), totals


FREE = ('flex_chars', 'flex_errors', 'bag_words', 'bag_found', 'extra_words', 'outside_words', 'unfiltered')


def order_free_table(rows, groups, baseline):
    """The order-free measures: a line a group (name, rows)."""
    lines = ['%-12s %8s %8s %8s %9s %8s %8s %9s %6s' % (
        '', 'Chars', 'FlexErr', 'FlexAcc', 'Words', 'Found', 'Recall', 'Extra', 'Change')]
    totals = {}
    for label, sel in groups:
        if not sel:
            continue
        t = {k: sum(r[k] for r in sel) for k in FREE}
        totals[label] = t
        change = ''
        b = ((baseline or {}).get('order_free') or {}).get(label)
        if b and b['flex_errors'] and b['flex_chars'] == t['flex_chars']:
            change = '%+.1f%%' % (100.0 * (t['flex_errors'] - b['flex_errors']) / b['flex_errors'])
        lines.append('%-12s %8d %8d %7.2f%% %9d %8d %7.2f%% %9d %6s' % (
            label, t['flex_chars'], t['flex_errors'], accuracy(t['flex_chars'], t['flex_errors']),
            t['bag_words'], t['bag_found'], 100.0 * t['bag_found'] / t['bag_words'] if t['bag_words'] else 0.0,
            t['extra_words'], change))
    outside = sum(r['outside_words'] for r in rows)
    unfiltered = sum(r['unfiltered'] for r in rows)
    note = 'Order-free (lines matched in any order; Extra: words of the result not in the truth'
    if outside or unfiltered:
        note += '; %d words outside the zones left out' % outside
    if unfiltered:
        note += '; %d turned pages compared whole' % unfiltered
    return note + ')\n' + '\n'.join(lines), totals


def distortion_table(rows, variants, baseline):
    """A line for each distortion: all the sets together."""
    lines = ['%-12s %6s %8s %8s %8s %8s %8s %8s %6s' % (
        'Distortion', 'Pages', 'Chars', 'Errors', 'Acc', 'Words', 'Errors', 'Acc', 'Change')]
    totals = {}
    for label, _, _ in variants:
        sel = [r for r in rows if r['distortion'] == label]
        t = {k: sum(r[k] for r in sel) for k in ('chars', 'char_errors', 'words', 'word_errors')}
        t['pages'] = len(sel)
        t['failed'] = sum(1 for r in sel if r['rc'] != 0)
        totals[label] = t
        change = ''
        b = (baseline or {}).get(label)
        if b and b['char_errors'] and b['pages'] == t['pages']:
            change = '%+.1f%%' % (100.0 * (t['char_errors'] - b['char_errors']) / b['char_errors'])
        lines.append('%-12s %6d %8d %8d %7.2f%% %8d %8d %7.2f%% %6s' % (
            label, t['pages'], t['chars'], t['char_errors'], accuracy(t['chars'], t['char_errors']),
            t['words'], t['word_errors'], accuracy(t['words'], t['word_errors']), change))
    return '\n'.join(lines), totals


def run(args):
    import numpy  # noqa: F401  (fail early)
    variants = parse_distortions(args.distort) if args.distort else None
    if not args.whole_page or variants:
        import PIL  # noqa: F401
    if args.sets:
        sets = args.sets.split(',')
    else:
        # the UNLV sets first, then any other set in the same layout
        found = sorted(d[:-3] for d in os.listdir(args.data)
                       if d.endswith('.3B') and os.path.exists(os.path.join(args.data, d, 'pages')))
        sets = [s for s in SETS if s in found] + [s for s in found if s not in SETS]
    if not sets:
        sys.exit('no UNLV sets in %s (unlv_accuracy.py fetch %s)' % (args.data, args.data))
    jobs = []
    for name in sets:
        os.makedirs(os.path.join(args.out, name), exist_ok=True)
        pages = list(pages_of(args.data, name))
        if args.limit:
            pages = pages[:args.limit]
        if variants:
            jobs += [(name, p, f, v) for v in variants for p, f in pages]
        else:
            jobs += [(name, p, f) for p, f in pages]
    started = time.time()
    rows = []
    with ThreadPoolExecutor(args.jobs) as pool:
        for k, row in enumerate(pool.map(lambda j: run_page(args, *j), jobs), 1):
            rows.append(row)
            if k % 50 == 0 or k == len(jobs):
                print('%d of %d pages, %.0f s' % (k, len(jobs), time.time() - started), file=sys.stderr)
    with open(os.path.join(args.out, 'pages.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, ['set', 'page', 'distortion', 'chars', 'char_errors', 'words', 'word_errors', 'rc',
                               'seconds'] + (list(FREE) if args.order_free else []))
        w.writeheader()
        w.writerows(rows)
    baseline = None
    if args.baseline:
        with open(args.baseline) as f:
            baseline = json.load(f)
    if variants:
        table, totals = distortion_table(rows, variants, baseline)
        mode = 'distorted whole pages'
    else:
        table, totals = summarize(rows, baseline)
        mode = 'whole pages' if args.whole_page else 'zones' + (' with layout analysis' if args.zone_layout else '')
    if args.order_free:
        if variants:
            groups = [(label, [r for r in rows if r['distortion'] == label]) for label, _, _ in variants]
        else:
            groups = [(n + '.3B', [r for r in rows if r['set'] == n]) for n in set_names(rows)] + \
                     [('Total', rows)]
        free, totals['order_free'] = order_free_table(rows, groups, baseline)
        table += '\n\n' + free
    if not args.keep_lines:
        mode += ', paragraphs'
    if args.cuneiform_args:
        mode += ', ' + args.cuneiform_args
    if args.tilde_literal:
        mode += ', ~ literal'
    text = '%s\n\nCuneiform (%s), %s, %.0f s on %d jobs\n' % (
        table, args.cuneiform, mode, time.time() - started, args.jobs)
    with open(os.path.join(args.out, 'summary.txt'), 'w') as f:
        f.write(text)
    with open(os.path.join(args.out, 'summary.json'), 'w') as f:
        json.dump(totals, f, indent=1)
    print(text)
    return 0


def selftest(args):
    """The order-free measures on small cases with known answers."""
    T = ['the quick brown fox', 'jumps over the lazy dog', 'pack my box with five']
    cases = [
        ('the same', T, T, 0),
        ('lines in another order', T, T[::-1], 0),
        ('two lines read as one', T, [T[0] + ' ' + T[1], T[2]], 0),
        ('a line in two columns', ['left one right one', 'left two right two'],
         ['left one', 'left two', 'right one', 'right two'], 0),
        ('two letters wrong', T, ['the qulck brown fox', 'jumps ovcr the lazy dog', T[2]], 2),
        ('a line missing', T, T[:2], len(T[2])),
        ('a line of garbage more', T, T + ['xx zz qq'], 8),
        ('a line read badly', T, T[:2] + ['qzck mv bxo wlth flve'], 7),
        ('nothing read', T, [], sum(map(len, T))),
        ('a wildcard of the truth', ['price ~5'], ['price $5'], 0),
        ('crumbs of a tie', ['os callejeros);'], ['os callejeros) ;'], 1),
    ]
    failed = 0
    for label, truth, result, want in cases:
        _, got = flexible_errors(truth, result)
        ok = got == want
        failed += not ok
        print('%-26s %s (errors %d, expected %d)' % (label, 'ok' if ok else 'FAILED', got, want))
    # zones: words outside are left out, the rest compared in any order
    words = [(1, 1, 1, 1, 10, 10, 30, 10, 'fox'), (1, 1, 1, 1, 50, 10, 30, 10, 'den'),
             (1, 2, 1, 1, 500, 500, 30, 10, 'advert')]
    m = order_free('fox den', words, [(0, 0, 100, 40)])
    ok = m['flex_errors'] == 0 and m['outside_words'] == 1 and m['bag_found'] == 2 and m['extra_words'] == 0
    failed += not ok
    print('%-26s %s' % ('words outside the zones', 'ok' if ok else 'FAILED %r' % m))
    return 1 if failed else 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='command', required=True)
    sub.add_parser('selftest', help='check the order-free measures on small cases')
    f = sub.add_parser('fetch', help='download the UNLV sets')
    f.add_argument('data')
    f.add_argument('--sets', help='comma separated (default: all)')
    r = sub.add_parser('run', help='recognize and measure')
    r.add_argument('--data', required=True, help='folder with bus.3B, doe3.3B, ...')
    r.add_argument('--out', required=True)
    r.add_argument('--cuneiform', default=shutil.which('cuneiform') or 'cuneiform')
    r.add_argument('--sets', help='comma separated, as bus,news (default: all there are)')
    r.add_argument('--limit', type=int, default=0, help='first N pages of each set')
    r.add_argument('--whole-page', action='store_true', help="no zones: Cuneiform's layout analysis")
    r.add_argument('--zone-layout', action='store_true',
                   help="Cuneiform's layout analysis inside each zone too (default: a zone is one column)")
    r.add_argument('--tilde-literal', action='store_true',
                   help='a ~ of the ground truth is a tilde (default: it matches any character, as in ISRI)')
    r.add_argument('--baseline', help='summary.json of an earlier run, for the Change column')
    r.add_argument('--distort', help='distortions to measure: none,rot:5,turn:180,persp:0.05 (see above)')
    r.add_argument('--order-free', action='store_true',
                   help='also the order-free measures: flexible character accuracy and bag of words, '
                        'a whole page cut to the zones of the ground truth (see above)')
    r.add_argument('--paragraphs', dest='keep_lines', action='store_false',
                   help='no --keep-lines: a paragraph a line, broken words joined (as Cuneiform 1.1 measured)')
    r.add_argument('--cuneiform-args', help='more options for cuneiform, as "--deskew off"')
    r.add_argument('-j', '--jobs', type=int, default=os.cpu_count() or 1)
    r.add_argument('--timeout', type=int, default=300, help='seconds a page')
    a = p.parse_args()
    if a.command == 'selftest':
        return selftest(a)
    if a.command == 'fetch':
        fetch(a.data, a.sets.split(',') if a.sets else SETS)
        return 0
    a.cuneiform = os.path.abspath(a.cuneiform) if os.path.exists(a.cuneiform) else a.cuneiform
    return run(a)


if __name__ == '__main__':
    sys.exit(main())
