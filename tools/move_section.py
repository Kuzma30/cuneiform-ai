#!/usr/bin/env python3
"""Move the '#ifdef SW ... #endif' sections (no #else) of a header into
the one source that #defines SW, right after its #include of the header,
and drop the #define there when the header no longer mentions SW.

move_section.py <header> <SW> <source>
"""
import os, re, sys
hdr, sw, src = sys.argv[1:4]
def rd(p): return open(p, 'rb').read().decode('latin-1')
def wr(p, t):
    open(p + '.n', 'wb').write(t.encode('latin-1')); os.replace(p + '.n', p)
h = rd(hdr)
moved = []
while True:
    m = re.search(r'(?m)^[ \t]*#[ \t]*ifdef[ \t]+%s\b[^\n]*\n' % sw, h)
    if not m: break
    depth = 1; pos = m.end(); body_end = None
    for lm in re.finditer(r'(?m)^[ \t]*#[ \t]*(if|ifdef|ifndef|else|elif|endif)\b[^\n]*\n', h[pos:]):
        k = lm.group(1)
        if k.startswith('if'): depth += 1
        elif k == 'endif':
            depth -= 1
            if depth == 0:
                body_end = pos + lm.start(); end = pos + lm.end(); break
        elif depth == 1:
            raise SystemExit('#else/#elif in a %s section' % sw)
    moved.append(h[m.end():body_end])
    h = h[:m.start()] + h[end:]
wr(hdr, h)
t = rd(src)
mm = re.search(r'(?m)^[ \t]*#[ \t]*include[ \t]*["<]([^">]*/)?%s[">][^\n]*\n' % re.escape(os.path.basename(hdr)), t)
assert mm, 'no #include of the header in ' + src
t = t[:mm.end()] + ''.join(moved) + t[mm.end():]
if not re.search(r'\b%s\b' % sw, h):
    t = re.sub(r'(?m)^[ \t]*#[ \t]*define[ \t]+%s\b[^\n]*\n' % sw, '', t)
wr(src, t)
print('%s: %d section(s) moved to %s' % (hdr, len(moved), src))
