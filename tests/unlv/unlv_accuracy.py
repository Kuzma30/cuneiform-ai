#!/usr/bin/env python3
"""Accuracy of Cuneiform on the UNLV-ISRI test sets (bus, doe3, mag, news:
English business letters, Department of Energy reports, magazines and
newspapers; spn: Spanish newspapers), 300 dpi bitonal ("3B"), the sets the
Fourth Annual Test of OCR Accuracy (1995) and Tesseract's UNLV tests use.

  unlv_accuracy.py fetch DATA-DIR
      downloads and unpacks the sets (about 120 MB) into DATA-DIR
      (--sets bus,news for some)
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

SETS = ['bus', 'doe3', 'mag', 'news', 'spn']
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


# -------------------------------------------------------------------- run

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
    with open(path, encoding='latin-1') as f:
        for line in f:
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
                    crop.convert('1').save(path, dpi=dpi)
                    inputs.append(path)
    cmd = [args.cuneiform, '-l', LANG.get(name, 'eng'), '-f', 'text', '-o', out]
    if inputs[0] != image and not variant and not args.zone_layout:
        cmd.append('--singlecolumn')	# a zone is one block, as Tesseract's --psm 6
    if args.keep_lines:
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
    for path in inputs:
        if path != image:
            os.remove(path)
    return text, proc.returncode, seconds


def run_page(args, name, page, folder, variant=None):
    workdir = os.path.join(args.out, name)
    try:
        text, rc, seconds = recognize(args, name, page, folder, workdir, variant)
    except subprocess.TimeoutExpired:
        text, rc, seconds = '', 'timeout', args.timeout
    with open(os.path.join(folder, page + '.txt'), encoding='latin-1') as f:
        truth = f.read()
    m = measure(truth, text, None if args.tilde_literal else '~')
    m.update({'set': name, 'page': page, 'rc': rc, 'seconds': round(seconds, 2),
              'distortion': variant[0] if variant else ''})
    return m


def accuracy(n, errors):
    return 100.0 * (n - errors) / n if n else 0.0


def summarize(rows, baseline):
    lines = ['%-8s %-9s %8s %8s %8s %8s %8s %8s %6s' % (
        'Testset', 'Pages', 'Chars', 'Errors', 'Acc', 'Words', 'Errors', 'Acc', 'Change')]
    totals = {}
    for name in SETS + ['Total']:
        sel = [r for r in rows if r['set'] == name or (name == 'Total' and r['set'] in SETS)]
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
        lines.append('%-8s %-9s %8d %8d %7.2f%% %8d %8d %7.2f%% %6s' % (
            name + '.3B' if name != 'Total' else name,
            '%d%s' % (t['pages'], ' (%d failed)' % t['failed'] if t['failed'] else ''),
            t['chars'], t['char_errors'], accuracy(t['chars'], t['char_errors']),
            t['words'], t['word_errors'], accuracy(t['words'], t['word_errors']), change))
    return '\n'.join(lines), totals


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
    sets = args.sets.split(',') if args.sets else [s for s in SETS
                                                   if os.path.exists(os.path.join(args.data, s + '.3B', 'pages'))]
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
                               'seconds'])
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


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='command', required=True)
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
    r.add_argument('--paragraphs', dest='keep_lines', action='store_false',
                   help='no --keep-lines: a paragraph a line, broken words joined (as Cuneiform 1.1 measured)')
    r.add_argument('--cuneiform-args', help='more options for cuneiform, as "--deskew off"')
    r.add_argument('-j', '--jobs', type=int, default=os.cpu_count() or 1)
    r.add_argument('--timeout', type=int, default=300, help='seconds a page')
    a = p.parse_args()
    if a.command == 'fetch':
        fetch(a.data, a.sets.split(',') if a.sets else SETS)
        return 0
    a.cuneiform = os.path.abspath(a.cuneiform) if os.path.exists(a.cuneiform) else a.cuneiform
    return run(a)


if __name__ == '__main__':
    sys.exit(main())
