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

Needs Pillow (with libtiff). Rerun only to change a file, then regenerate
the reference outputs.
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
    for n in sorted(os.listdir(OUT)):
        print(os.path.join(OUT, n), os.path.getsize(os.path.join(OUT, n)))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
