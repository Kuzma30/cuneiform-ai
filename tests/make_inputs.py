#!/usr/bin/env python3
"""Generate the input files of other formats in tests/data/inputs.

They are made from the synthetic pages in tests/data/synth, so they test the
image readers, not the recognizer:

  g4.tif         two pages, CCITT G4 (table, merged)
  scan.pdf       Pillow's PDF: CCITT G4 page, then a JPEG grey page
  colour.png     the colour page as PNG
  colour.jpg     the colour page as JPEG
  xrefstream.pdf PDF 1.5: xref stream with PNG predictor, objects in an
                 object stream, the image (Flate, PNG predictor) drawn by a
                 form XObject on a page with /Rotate 90 (the image is stored
                 turned), an inline image before it, and a second page with
                 text only (no image: reported and skipped)
  rebuild.pdf    wrong xref offsets (the file is read by scanning), the
                 image 4 bit Indexed, ASCII85 over LZW, its /Length an
                 indirect object that comes after it
  g3.pdf         CCITT G3 data (K >= 0, with EOL codes)
  jbig2.pdf      JBIG2: a symbol dictionary in JBIG2Globals and a text
                 region (table), then a generic region with typical
                 prediction (merged); made by the encoder below
  pages.jb2      a JBIG2 file of two pages: an MMR generic region (merged),
                 then symbols and a text region (table)
  jpx.pdf        JPEG 2000 (reversible wavelet, cut to a rate): a grey JP2
                 file, then a tiled colour codestream

Needs Pillow (with libtiff and openjpeg) and numpy. Rerun only to change a
file, then regenerate the reference outputs.
"""
import base64
import time
import gzip
import io
import os
import struct
import zlib

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SYNTH = os.path.join(HERE, 'data', 'synth')
OUT = os.path.join(HERE, 'data', 'inputs')


def synth(name):
    with gzip.open(os.path.join(SYNTH, name + '.bmp.gz')) as f:
        return Image.open(io.BytesIO(f.read())).copy()


class Pdf:
    """Objects numbered from 1; written with a classic or a stream xref."""

    def __init__(self):
        self.objs = []

    def reserve(self):
        self.objs.append(None)
        return len(self.objs)

    def set(self, n, body):
        self.objs[n - 1] = body if isinstance(body, bytes) else body.encode('latin-1')

    def add(self, body):
        n = self.reserve()
        self.set(n, body)
        return n

    def stream(self, d, data, n=None):
        body = b'<<' + d.encode('latin-1') + b'/Length %d>>\nstream\n' % len(data) + data + b'\nendstream'
        if n is None:
            return self.add(body)
        self.set(n, body)
        return n

    def classic(self, root, shift=0):
        out = b'%PDF-1.4\n%\xe2\xe3\xcf\xd3\n'
        offs = []
        for i, o in enumerate(self.objs):
            offs.append(len(out))
            out += b'%d 0 obj\n' % (i + 1) + o + b'\nendobj\n'
        x = len(out)
        out += b'xref\n0 %d\n0000000000 65535 f \n' % (len(self.objs) + 1)
        for o in offs:
            out += b'%010d 00000 n \n' % (o + shift)
        out += b'trailer\n<</Size %d/Root %d 0 R>>\nstartxref\n%d\n%%%%EOF\n' % (len(self.objs) + 1, root, x)
        return out


def png_predict(raw, row, filt=2):
    """PNG 'Up' (or 'Sub') filtering of rows of 'row' bytes."""
    out = bytearray()
    prev = bytes(row)
    for i in range(0, len(raw), row):
        cur = raw[i:i + row]
        out.append(filt)
        if filt == 2:
            out += bytes((c - p) & 255 for c, p in zip(cur, prev))
        else:
            out += bytes((c - (cur[k - 1] if k else 0)) & 255 for k, c in enumerate(cur))
        prev = cur
    return bytes(out)


def lzw(data):
    """LZW as PDF's LZWDecode (EarlyChange 1) reads it."""
    table = {bytes([i]): i for i in range(256)}
    nxt, bits = 258, 9
    out, acc, nacc = bytearray(), 0, 0

    def put(code):
        nonlocal acc, nacc
        acc = acc << bits | code
        nacc += bits
        while nacc >= 8:
            nacc -= 8
            out.append(acc >> nacc & 255)

    put(256)
    w = b''
    for b in data:
        wc = w + bytes([b])
        if wc in table:
            w = wc
            continue
        put(table[w])
        table[wc] = nxt
        nxt += 1
        if nxt + 1 > (1 << bits) and bits < 12:
            bits += 1
        if nxt >= 4094:
            put(256)
            table = {bytes([i]): i for i in range(256)}
            nxt, bits = 258, 9
        w = bytes([b])
    if w:
        put(table[w])
    put(257)
    if nacc:
        out.append(acc << (8 - nacc) & 255)
    return bytes(out)


def tiff_strips(tiff_bytes):
    """Strip data, T4Options and Photometric of the first page of a
    little-endian TIFF."""
    t = tiff_bytes
    ifd = struct.unpack_from('<I', t, 4)[0]
    n = struct.unpack_from('<H', t, ifd)[0]
    tags = {}
    for i in range(n):
        tag, typ, cnt, val = struct.unpack_from('<HHII', t, ifd + 2 + 12 * i)
        size = {3: 2, 4: 4}.get(typ, 4)
        if cnt * size > 4:
            fmt = '<%d%s' % (cnt, 'H' if typ == 3 else 'I')
            tags[tag] = list(struct.unpack_from(fmt, t, val))
        else:
            tags[tag] = [val & 0xFFFF if typ == 3 else val][:cnt]
    data = b''.join(t[o:o + c] for o, c in zip(tags[273], tags[279]))
    return data, tags.get(292, [0])[0], tags.get(262, [0])[0]


def xrefstream(path):
    img = synth('grey').convert('L')
    w, h = img.size
    stored = img.rotate(90, expand=True)	# turned left: /Rotate 90 turns it back
    sw, sh = stored.size
    W, H = sw * 72 / 300, sh * 72 / 300
    pdf = Pdf()
    catalog, pages, page, page2 = pdf.reserve(), pdf.reserve(), pdf.reserve(), pdf.reserve()
    image = pdf.stream('/Type/XObject/Subtype/Image/Width %d/Height %d/ColorSpace/DeviceGray/BitsPerComponent 8'
                       '/Filter/FlateDecode/DecodeParms<</Predictor 15/Columns %d>>' % (sw, sh, sw),
                       zlib.compress(png_predict(stored.tobytes(), sw), 9))
    form = pdf.stream('/Type/XObject/Subtype/Form/BBox[0 0 1 1]/Matrix[%.3f 0 0 %.3f 0 0]'
                      '/Resources<</XObject<</Im0 %d 0 R>>>>' % (W, H, image), b'/Im0 Do')
    content = pdf.stream('', b'q 20 0 0 20 5 5 cm BI /W 4 /H 4 /CS /G /BPC 8 /F /AHx ID\n'
                         + b'00FF00FF' * 4 + b'>\nEI Q\nq /Fm0 Do Q\n')
    font = pdf.add('<</Type/Font/Subtype/Type1/BaseFont/Helvetica>>')
    content2 = pdf.stream('', b'BT /F1 24 Tf 72 700 Td (A page of text only) Tj ET')
    # catalog, pages and pages in an object stream
    in_stm = {
        catalog: '<</Type/Catalog/Pages %d 0 R>>' % pages,
        pages: '<</Type/Pages/Kids[%d 0 R %d 0 R]/Count 2>>' % (page, page2),
        page: '<</Type/Page/Parent %d 0 R/MediaBox[0 0 %.3f %.3f]/Rotate 90'
              '/Resources<</XObject<</Fm0 %d 0 R>>>>/Contents %d 0 R>>' % (pages, W, H, form, content),
        page2: '<</Type/Page/Parent %d 0 R/MediaBox[0 0 612 792]'
               '/Resources<</Font<</F1 %d 0 R>>>>/Contents %d 0 R>>' % (pages, font, content2),
    }
    head, body = b'', b''
    for num, d in in_stm.items():
        head += b'%d %d ' % (num, len(body))
        body += d.encode('latin-1') + b'\n'
    objstm = pdf.stream('/Type/ObjStm/N %d/First %d/Filter/FlateDecode' % (len(in_stm), len(head)),
                        zlib.compress(head + body))
    for num in in_stm:
        pdf.objs[num - 1] = None
    out = b'%PDF-1.5\n%\xe2\xe3\xcf\xd3\n'
    offs = {}
    for i, o in enumerate(pdf.objs):
        if o is None:
            continue
        offs[i + 1] = len(out)
        out += b'%d 0 obj\n' % (i + 1) + o + b'\nendobj\n'
    xref_num = len(pdf.objs) + 1
    offs[xref_num] = len(out)
    rows = b'\x00' + struct.pack('>IH', 0, 65535)
    stm_index = {num: i for i, num in enumerate(in_stm)}
    for n in range(1, xref_num + 1):
        if n in stm_index:
            rows += b'\x02' + struct.pack('>IH', objstm, stm_index[n])
        else:
            rows += b'\x01' + struct.pack('>IH', offs[n], 0)
    data = zlib.compress(png_predict(rows, 7))
    out += (b'%d 0 obj\n<</Type/XRef/Size %d/W[1 4 2]/Root %d 0 R/Filter/FlateDecode'
            b'/DecodeParms<</Predictor 12/Columns 7>>/Length %d>>\nstream\n' % (xref_num, xref_num + 1, catalog, len(data))
            + data + b'\nendstream\nendobj\n')
    out += b'startxref\n%d\n%%%%EOF\n' % offs[xref_num]
    open(path, 'wb').write(out)


def rebuild(path):
    img = synth('colour').convert('RGB').quantize(16)
    w, h = img.size
    pal = img.getpalette()[:48]
    idx = img.tobytes()
    packed = bytes(idx[i] << 4 | (idx[i + 1] if i + 1 < len(idx) and (i + 1) % w else 0)
                   for r in range(h) for i in range(r * w, r * w + w, 2))
    data = base64.a85encode(lzw(packed)) + b'~>'
    W, H = w * 72 / 300, h * 72 / 300
    pdf = Pdf()
    catalog, pages, page = pdf.reserve(), pdf.reserve(), pdf.reserve()
    image = pdf.reserve()
    length = pdf.reserve()
    pdf.set(image, b'<</Type/XObject/Subtype/Image/Width %d/Height %d/BitsPerComponent 4'
                   b'/ColorSpace[/Indexed/DeviceRGB 15 <%s>]/Filter[/ASCII85Decode/LZWDecode]/Length %d 0 R>>\nstream\n'
            % (w, h, bytes(pal).hex().encode(), length) + data + b'\nendstream')
    pdf.set(length, str(len(data)))
    content = pdf.stream('', b'q %.3f 0 0 %.3f 0 0 cm /Im0 Do Q' % (W, H))
    pdf.set(catalog, '<</Type/Catalog/Pages %d 0 R>>' % pages)
    pdf.set(pages, '<</Type/Pages/Kids[%d 0 R]/Count 1/MediaBox[0 0 %.3f %.3f]>>' % (page, W, H))
    pdf.set(page, '<</Type/Page/Parent %d 0 R/Resources<</XObject<</Im0 %d 0 R>>>>/Contents %d 0 R>>'
            % (pages, image, content))
    open(path, 'wb').write(pdf.classic(catalog, shift=7))	# every offset wrong


def g3(path):
    img = synth('table')
    w, h = img.size
    buf = io.BytesIO()
    img.save(buf, 'TIFF', compression='group3', tiffinfo={278: h})
    data, t4, photometric = tiff_strips(buf.getvalue())
    k = 1 if t4 & 1 else 0
    # Pillow writes min-is-black: its 1 bits (white) are coded as black runs
    black_is_1 = 'true' if photometric == 1 else 'false'
    W, H = w * 72 / 300, h * 72 / 300
    pdf = Pdf()
    catalog, pages, page = pdf.reserve(), pdf.reserve(), pdf.reserve()
    image = pdf.stream('/Type/XObject/Subtype/Image/Width %d/Height %d/ColorSpace/DeviceGray/BitsPerComponent 1'
                       '/Filter/CCITTFaxDecode/DecodeParms<</K %d/Columns %d/Rows %d/EndOfLine true/BlackIs1 %s>>'
                       % (w, h, k, w, h, black_is_1), data)
    content = pdf.stream('', b'q %.3f 0 0 %.3f 0 0 cm /Im0 Do Q' % (W, H))
    pdf.set(catalog, '<</Type/Catalog/Pages %d 0 R>>' % pages)
    pdf.set(pages, '<</Type/Pages/Kids[%d 0 R]/Count 1>>' % page)
    pdf.set(page, '<</Type/Page/Parent %d 0 R/MediaBox[0 0 %.3f %.3f]/Resources<</XObject<</Im0 %d 0 R>>>>'
            '/Contents %d 0 R>>' % (pages, W, H, image, content))
    open(path, 'wb').write(pdf.classic(catalog))

# ---------------------------------------------------------------- JBIG2
# A small JBIG2 encoder: MQ arithmetic coder, integer coding, generic
# regions (template 0, typical prediction), symbol dictionaries and text
# regions; MMR generic regions through libtiff's G4 coder.

QE = [
    (0x5601, 1, 1, 1), (0x3401, 2, 6, 0), (0x1801, 3, 9, 0), (0x0AC1, 4, 12, 0), (0x0521, 5, 29, 0),
    (0x0221, 38, 33, 0), (0x5601, 7, 6, 1), (0x5401, 8, 14, 0), (0x4801, 9, 14, 0), (0x3801, 10, 14, 0),
    (0x3001, 11, 17, 0), (0x2401, 12, 18, 0), (0x1C01, 13, 20, 0), (0x1601, 29, 21, 0), (0x5601, 15, 14, 1),
    (0x5401, 16, 14, 0), (0x5101, 17, 15, 0), (0x4801, 18, 16, 0), (0x3801, 19, 17, 0), (0x3401, 20, 18, 0),
    (0x3001, 21, 19, 0), (0x2801, 22, 19, 0), (0x2401, 23, 20, 0), (0x2201, 24, 21, 0), (0x1C01, 25, 22, 0),
    (0x1801, 26, 23, 0), (0x1601, 27, 24, 0), (0x1401, 28, 25, 0), (0x1201, 29, 26, 0), (0x1101, 30, 27, 0),
    (0x0AC1, 31, 28, 0), (0x09C1, 32, 29, 0), (0x08A1, 33, 30, 0), (0x0521, 34, 31, 0), (0x0441, 35, 32, 0),
    (0x02A1, 36, 33, 0), (0x0221, 37, 34, 0), (0x0141, 38, 35, 0), (0x0111, 39, 36, 0), (0x0085, 40, 37, 0),
    (0x0049, 41, 38, 0), (0x0025, 42, 39, 0), (0x0015, 43, 40, 0), (0x0009, 44, 41, 0), (0x0005, 45, 42, 0),
    (0x0001, 45, 43, 0), (0x5601, 46, 46, 0)]


class MQ:
    """T.88 E.2; a context is index << 1 | MPS in a list."""

    def __init__(self):
        self.a, self.c, self.ct = 0x8000, 0, 12
        self.buf = bytearray(b'\0')	# the byte before the data, not written

    def byteout(self):
        buf = self.buf
        if buf[-1] == 0xFF:
            buf.append((self.c >> 20) & 0xFF)
            self.c &= 0xFFFFF
            self.ct = 7
        elif self.c < 0x8000000:
            buf.append((self.c >> 19) & 0xFF)
            self.c &= 0x7FFFF
            self.ct = 8
        else:
            buf[-1] += 1
            if buf[-1] == 0xFF:
                self.c &= 0x7FFFFFF
                buf.append((self.c >> 20) & 0xFF)
                self.c &= 0xFFFFF
                self.ct = 7
            else:
                buf.append((self.c >> 19) & 0xFF)
                self.c &= 0x7FFFF
                self.ct = 8

    def encode(self, cx, i, d):
        st = cx[i]
        mps = st & 1
        qe, nmps, nlps, sw = QE[st >> 1]
        self.a -= qe
        if d == mps:
            if self.a & 0x8000:
                self.c += qe
                return
            if self.a < qe:
                self.a = qe
            else:
                self.c += qe
            cx[i] = nmps << 1 | mps
        else:
            if self.a < qe:
                self.c += qe
            else:
                self.a = qe
            if sw:
                mps ^= 1
            cx[i] = nlps << 1 | mps
        while True:
            self.a <<= 1
            self.c <<= 1
            self.ct -= 1
            if self.ct == 0:
                self.byteout()
            if self.a & 0x8000:
                break

    def flush(self):
        tempc = self.c + self.a
        self.c |= 0xFFFF
        if self.c >= tempc:
            self.c -= 0x8000
        self.c <<= self.ct
        self.byteout()
        self.c <<= self.ct
        self.byteout()
        if self.buf[-1] != 0xFF:
            self.buf.append(0xFF)
        self.buf.append(0xAC)
        return bytes(self.buf[1:])


def enc_int(mq, cx, v):
    """A.2, v None for OOB; cx a list of 512."""
    prev = 1

    def bit(d):
        nonlocal prev
        mq.encode(cx, prev, d)
        prev = (prev << 1 | d) if prev < 256 else (((prev << 1) | d) & 511) | 256

    if v is None:
        s, a, low, prefix, n = 1, 0, 0, [0], 2
    else:
        s, a = int(v < 0), abs(v)
        for low, high, prefix, n in ((0, 3, [0], 2), (4, 19, [1, 0], 4), (20, 83, [1, 1, 0], 6),
                                     (84, 339, [1, 1, 1, 0], 8), (340, 4435, [1, 1, 1, 1, 0], 12),
                                     (4436, 1 << 40, [1, 1, 1, 1, 1], 32)):
            if a <= high:
                break
    bit(s)
    for d in prefix:
        bit(d)
    for k in range(n - 1, -1, -1):
        bit((a - low) >> k & 1)


def enc_id(mq, cx, v, n):
    prev = 1
    for k in range(n - 1, -1, -1):
        d = v >> k & 1
        mq.encode(cx, prev, d)
        prev = prev << 1 | d


def contexts0(bits):
    """Generic template 0 contexts (nominal AT pixels) of every pixel of a
    0/1 numpy array, in the standard's bit order."""
    import numpy as np
    h, w = bits.shape
    p = np.zeros((h + 2, w + 8), dtype=np.uint32)
    p[2:, 4:w + 4] = bits

    def g(dx, dy):
        return p[2 + dy:2 + dy + h, 4 + dx:4 + dx + w]
    taps = [(-1, 0), (-2, 0), (-3, 0), (-4, 0), (3, -1), (2, -1), (1, -1), (0, -1), (-1, -1), (-2, -1),
            (-3, -1), (2, -2), (1, -2), (0, -2), (-1, -2), (-2, -2)]
    c = np.zeros((h, w), dtype=np.uint32)
    for k, (dx, dy) in enumerate(taps):
        c |= g(dx, dy) << k
    return c


AT0 = bytes(struct.pack('8b', 3, -1, -3, -1, 2, -2, -2, -2))


def enc_generic(mq, cx, bits, tpgdon):
    """Codes a 0/1 numpy array with template 0."""
    c = contexts0(bits)
    h, w = bits.shape
    rows = bits.tolist()
    ctx = c.tolist()
    ltp = 0
    for y in range(h):
        if tpgdon:
            same = rows[y] == (rows[y - 1] if y else [0] * w)
            mq.encode(cx, 0x9B25, int(same) ^ ltp)
            ltp = int(same)
            if same:
                continue
        r, cr = rows[y], ctx[y]
        for x in range(w):
            mq.encode(cx, cr[x], r[x])


def seg(num, typ, refs, page, data):
    h = struct.pack('>IB', num, typ | (64 if page > 255 else 0)) + bytes([len(refs) << 5])
    rs = '>B' if num <= 256 else '>H' if num <= 65536 else '>I'
    for r in refs:
        h += struct.pack(rs, r)
    h += struct.pack('>B', page) if page <= 255 else struct.pack('>I', page)
    return h + struct.pack('>I', len(data)) + data


def page_info(w, h):
    res = round(300 / 0.0254)
    return struct.pack('>IIIIBH', w, h, res, res, 1, 0)	# lossless, white, OR


def region_info(w, h, x=0, y=0, op=0):
    return struct.pack('>IIIIB', w, h, x, y, op)


def black(img):
    """0/1 numpy array, 1 black."""
    import numpy as np
    return (np.asarray(img.convert('L')) < 128).astype(np.uint8)


def components(bits):
    """8-connected black components: (x, y, sub-array) each."""
    import numpy as np
    h, w = bits.shape
    seen = np.zeros_like(bits)
    out = []
    ys, xs = np.nonzero(bits)
    for y0, x0 in zip(ys.tolist(), xs.tolist()):
        if seen[y0, x0]:
            continue
        stack = [(y0, x0)]
        seen[y0, x0] = 1
        pts = []
        while stack:
            y, x = stack.pop()
            pts.append((y, x))
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < h and 0 <= xx < w and bits[yy, xx] and not seen[yy, xx]:
                        seen[yy, xx] = 1
                        stack.append((yy, xx))
        py = [p[0] for p in pts]
        px = [p[1] for p in pts]
        top, left = min(py), min(px)
        sub = np.zeros((max(py) - top + 1, max(px) - left + 1), dtype=np.uint8)
        for y, x in pts:
            sub[y - top, x - left] = 1
        out.append((left, top, sub))
    return out


def jbig2_symbols(img, first_seg, page):
    """A symbol dictionary and a text region drawing the page: the
    dictionary segment (page association 0, for the globals), then the
    region segment."""
    bits = black(img)
    h, w = bits.shape
    comps = components(bits)
    syms, index, inst = [], {}, []
    for x, y, sub in comps:
        key = (sub.shape, sub.tobytes())
        if key not in index:
            index[key] = len(syms)
            syms.append(sub)
        inst.append((y, x, index[key]))
    # the dictionary: height classes, widths rising within them
    order = sorted(range(len(syms)), key=lambda i: (syms[i].shape[0], syms[i].shape[1]))
    new_id = {old: k for k, old in enumerate(order)}
    mq = MQ()
    gb = [0] * 65536
    iadh, iadw, iaex = [0] * 512, [0] * 512, [0] * 512
    prev_h, k = 0, 0
    while k < len(order):
        hc = syms[order[k]].shape[0]
        enc_int(mq, iadh, hc - prev_h)
        prev_h, prev_w = hc, 0
        while k < len(order) and syms[order[k]].shape[0] == hc:
            s = syms[order[k]]
            enc_int(mq, iadw, s.shape[1] - prev_w)
            prev_w = s.shape[1]
            enc_generic(mq, gb, s, False)
            k += 1
        enc_int(mq, iadw, None)
    enc_int(mq, iaex, 0)	# none not exported, then all exported
    enc_int(mq, iaex, len(syms))
    dict_data = struct.pack('>H', 0) + AT0 + struct.pack('>II', len(syms), len(syms)) + mq.flush()
    # the region: one strip per top row, symbols left to right (TOPLEFT)
    inst.sort()
    code_len = max(1, (len(syms) - 1).bit_length())
    mq = MQ()
    iadt, iafs, iads, iaid = [0] * 512, [0] * 512, [0] * 512, [0] * (2 << code_len)
    enc_int(mq, iadt, 0)
    strip_t, first_s, i = 0, 0, 0
    while i < len(inst):
        t = inst[i][0]
        enc_int(mq, iadt, t - strip_t)
        strip_t = t
        first = True
        while i < len(inst) and inst[i][0] == t:
            _, s, sid = inst[i]
            if first:
                enc_int(mq, iafs, s - first_s)
                first_s, first = s, False
            else:
                enc_int(mq, iads, s - cur_s)
            enc_id(mq, iaid, new_id[sid], code_len)
            cur_s = s + syms[sid].shape[1] - 1
            i += 1
        enc_int(mq, iads, None)
    region = region_info(w, h) + struct.pack('>HI', 0x0010, len(inst)) + mq.flush()
    return (seg(first_seg, 0, [], 0, dict_data),
            seg(first_seg + 1, 6, [first_seg], page, region))


def jbig2_generic(img, num, page):
    bits = black(img)
    h, w = bits.shape
    mq = MQ()
    enc_generic(mq, [0] * 65536, bits, True)
    data = region_info(w, h) + bytes([0x08]) + AT0 + mq.flush()	# template 0, TPGDON
    return seg(num, 38, [], page, data)


def jbig2_mmr(img, num, page):
    from PIL import ImageOps
    w, h = img.size
    # libtiff codes 1 bits as black runs: the black pixels as 1
    raw = ImageOps.invert(img.convert('L')).point(lambda v: 255 if v > 127 else 0).convert('1')
    buf = io.BytesIO()
    raw.save(buf, 'TIFF', compression='group4', tiffinfo={278: h})
    data, _, photometric = tiff_strips(buf.getvalue())
    assert photometric == 1
    return seg(num, 38, [], page, region_info(w, h) + bytes([0x01]) + data)


def jbig2_pdf(path):
    """Page 1: symbols in JBIG2Globals, a text region; page 2: a generic
    region with typical prediction."""
    table, merged = synth('table'), synth('merged')
    pdf = Pdf()
    catalog, pages = pdf.reserve(), pdf.reserve()
    kids = []
    dict_seg, text_seg = jbig2_symbols(table, 1, 1)
    gen_seg = jbig2_generic(merged, 1, 1)
    for img, globals_, body in ((table, dict_seg, seg(0, 48, [], 1, page_info(*table.size)) + text_seg),
                                (merged, None, seg(0, 48, [], 1, page_info(*merged.size)) + gen_seg)):
        w, h = img.size
        parms = ''
        if globals_:
            parms = '/DecodeParms<</JBIG2Globals %d 0 R>>' % pdf.stream('', globals_)
        image = pdf.stream('/Type/XObject/Subtype/Image/Width %d/Height %d/ColorSpace/DeviceGray'
                           '/BitsPerComponent 1/Filter/JBIG2Decode%s' % (w, h, parms), body)
        W, H = w * 72 / 300, h * 72 / 300
        content = pdf.stream('', b'q %.3f 0 0 %.3f 0 0 cm /Im0 Do Q' % (W, H))
        kids.append(pdf.add('<</Type/Page/Parent %d 0 R/MediaBox[0 0 %.3f %.3f]/Resources<</XObject'
                            '<</Im0 %d 0 R>>>>/Contents %d 0 R>>' % (pages, W, H, image, content)))
    pdf.set(catalog, '<</Type/Catalog/Pages %d 0 R>>' % pages)
    pdf.set(pages, '<</Type/Pages/Kids[%s]/Count %d>>' % (' '.join('%d 0 R' % k for k in kids), len(kids)))
    open(path, 'wb').write(pdf.classic(catalog))


def jbig2_file(path):
    """A JBIG2 file of two pages: an MMR generic region, then symbols and a
    text region."""
    merged, table = synth('merged'), synth('table')
    out = b'\x97JB2\r\n\x1a\n' + bytes([0x01]) + struct.pack('>I', 2)	# sequential, 2 pages
    out += seg(0, 48, [], 1, page_info(*merged.size)) + jbig2_mmr(merged, 1, 1) + seg(2, 49, [], 1, b'')
    dict_seg, text_seg = jbig2_symbols(table, 4, 2)
    out += seg(3, 48, [], 2, page_info(*table.size)) + dict_seg + text_seg + seg(6, 49, [], 2, b'')
    out += seg(7, 51, [], 0, b'')
    open(path, 'wb').write(out)


def jpx_pdf(path):
    """JPEG 2000 with the reversible (integer) wavelet, cut to a rate, so
    that any openjpeg decodes it to the same pixels: a grey JP2 file and a
    tiled colour codestream with the colour space given."""
    grey, colour = synth('grey').convert('L'), synth('colour').convert('RGB')
    pdf = Pdf()
    catalog, pages = pdf.reserve(), pdf.reserve()
    kids = []
    rate = {'quality_mode': 'rates', 'quality_layers': [24]}
    for img, opts, cs in ((grey, rate, ''),
                          (colour, dict(rate, no_jp2=True, tile_size=(512, 512)), '/ColorSpace/DeviceRGB')):
        buf = io.BytesIO()
        img.save(buf, 'JPEG2000', **opts)
        w, h = img.size
        image = pdf.stream('/Type/XObject/Subtype/Image/Width %d/Height %d%s/Filter/JPXDecode' % (w, h, cs),
                           buf.getvalue())
        W, H = w * 72 / 300, h * 72 / 300
        content = pdf.stream('', b'q %.3f 0 0 %.3f 0 0 cm /Im0 Do Q' % (W, H))
        kids.append(pdf.add('<</Type/Page/Parent %d 0 R/MediaBox[0 0 %.3f %.3f]/Resources<</XObject'
                            '<</Im0 %d 0 R>>>>/Contents %d 0 R>>' % (pages, W, H, image, content)))
    pdf.set(catalog, '<</Type/Catalog/Pages %d 0 R>>' % pages)
    pdf.set(pages, '<</Type/Pages/Kids[%s]/Count %d>>' % (' '.join('%d 0 R' % k for k in kids), len(kids)))
    open(path, 'wb').write(pdf.classic(catalog))


def geometry(path):
    """A page upside down, one on its side and one skewed by 10 degrees, for
    --orientation and --deskew."""
    page = Image.open(path).convert('L')
    page.rotate(180).point(lambda v: 255 if v >= 128 else 0).convert('1').save(
        os.path.join(OUT, 'upside.png'), dpi=(300, 300), optimize=True)
    page.rotate(90, expand=True).point(lambda v: 255 if v >= 128 else 0).convert('1').save(
        os.path.join(OUT, 'sideways.png'), dpi=(300, 300), optimize=True)
    page.rotate(10, resample=Image.BICUBIC, expand=True, fillcolor=255).save(
        os.path.join(OUT, 'tilted.png'), dpi=(300, 300), optimize=True)


def large(path):
    """A page of 7200x5700 pixels (styles three times over, 900 dpi), as from a
    camera of 40 megapixels: shrunk to 4000 pixels a side to be read, its
    hOCR and TSV boxes given back in its own pixels."""
    page = synth('styles')
    page.resize((page.width * 3, page.height * 3), Image.NEAREST).save(path, dpi=(900, 900), optimize=True)


def main():
    os.makedirs(OUT, exist_ok=True)
    table, merged = synth('table'), synth('merged')
    table.save(os.path.join(OUT, 'g4.tif'), save_all=True, append_images=[merged],
               compression='group4', dpi=(300, 300))
    grey = synth('grey').convert('L')
    when = time.gmtime(1767225600)	# 2026-01-01, not today: the file stays the same
    table.save(os.path.join(OUT, 'scan.pdf'), save_all=True, append_images=[grey], resolution=300,
               creationDate=when, modDate=when)
    colour = synth('colour').convert('RGB')
    colour.save(os.path.join(OUT, 'colour.png'), dpi=(300, 300), optimize=True)
    colour.save(os.path.join(OUT, 'colour.jpg'), quality=85, dpi=(300, 300))
    xrefstream(os.path.join(OUT, 'xrefstream.pdf'))
    rebuild(os.path.join(OUT, 'rebuild.pdf'))
    g3(os.path.join(OUT, 'g3.pdf'))
    jbig2_pdf(os.path.join(OUT, 'jbig2.pdf'))
    jbig2_file(os.path.join(OUT, 'pages.jb2'))
    jpx_pdf(os.path.join(OUT, 'jpx.pdf'))
    geometry(os.path.join(HERE, 'data', 'phototest.bmp'))
    large(os.path.join(OUT, 'large.png'))
    for n in sorted(os.listdir(OUT)):
        print(os.path.join(OUT, n), os.path.getsize(os.path.join(OUT, n)))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
