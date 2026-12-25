#!/usr/bin/env python3
"""Undo the 'EXTERN' trick of a header.

Such a header declares globals as  EXTERN T a VAL(x);  where EXTERN is
empty and VAL(x) is '= x' in one main source (which #defines a switch
before including it) and 'extern' / nothing everywhere else.

unextern.py <header> <main.cpp> <file>...

<file>... are the sources and headers that may use the variables (the
module).  For every variable declared with the macro:
- used nowhere              -> removed;
- used in exactly one file  -> 'static T a = x;' in that file;
- otherwise                 -> 'extern T a;' in the header and the
                               definition 'T a = x;' in <main.cpp>.
Definitions go after the last top-level #include of their file.  When
every statement could be handled, the macro definitions and the switch
in <main.cpp> are removed too.  Statements inside conditional blocks of
the header (other than the include guard) are left alone.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ctext import blank, strip_comments, split_top, declared_name


def rd(p): return open(p, 'rb').read().decode('latin-1')


def wr(p, t):
    open(p + '.n', 'wb').write(t.encode('latin-1')); os.replace(p + '.n', p)


hdr, main, files = sys.argv[1], sys.argv[2], sys.argv[3:]
h = rd(hdr)

# the macro block: #if[n]def SW / #define EXTERN / #define VAL(a) = a ... / #else ... / #endif
m = next((mm for mm in re.finditer(r'(?m)^[ \t]*#[ \t]*ifdef[ \t]+(\w+)[ \t]*\n((?:(?![ \t]*#[ \t]*(?:else|endif)).*\n)*?)'
              r'[ \t]*#[ \t]*else[ \t]*\n((?:(?![ \t]*#[ \t]*endif).*\n)*?)[ \t]*#[ \t]*endif[^\n]*\n', h)
          if re.search(r'#\s*define\s+(\w+)\s*extern', mm.group(3))), None)
assert m and re.search(r'#\s*define\s+(\w+)\s*extern', m.group(3)), 'no EXTERN block'
switch = m.group(1)
EXT = re.search(r'#\s*define\s+(\w+)\s*extern', m.group(3)).group(1)
macros = {}
for d in re.finditer(r'#\s*define\s+(\w+)\(([^)]*)\)[ \t]*(.*)', m.group(2)):
    macros[d.group(1)] = ([a.strip() for a in d.group(2).split(',')], d.group(3).strip())
block = (m.start(), m.end())


def expand_init(decl):
    """'a[3] VAL2(1,2)' -> ('a[3]', '= { 1,2 }')"""
    for name, (params, body) in macros.items():
        mm = re.search(r'\b%s\s*\(' % name, decl)
        if not mm:
            continue
        i = mm.end(); depth = 1
        while depth:
            depth += {'(': 1, ')': -1}.get(decl[i], 0); i += 1
        args = split_top(decl[mm.end():i - 1])
        out = body
        for p, (a, _) in zip(params, args):
            out = re.sub(r'\b%s\b' % re.escape(p), a.strip(), out)
        return (decl[:mm.start()] + decl[i:]).strip(), out
    return decl.strip(), ''


def live_lines_depth(t):
    """depth of conditional nesting at each offset (include guard ignored)."""
    depth = 0; res = []; off = 0
    for line in t.split('\n'):
        s = line.strip()
        res.append((off, depth))
        if re.match(r'#\s*if', s): depth += 1
        elif re.match(r'#\s*endif', s): depth -= 1
        off += len(line) + 1
    return res


b = blank(h)
# include guard: the first conditional is #ifndef G and G is #defined
g = re.search(r'(?m)^[ \t]*#[ \t]*if(n?def)?\b[ \t]*(\w*)', h)
guard = 1 if g and g.group(1) == 'ndef' and re.search(r'(?m)^[ \t]*#[ \t]*define[ \t]+%s\b' % g.group(2), h) else 0
depths = live_lines_depth(h)


def depth_at(pos):
    d = 0
    for off, dp in depths:
        if off > pos: break
        d = dp
    return d


stmts = []   # (start, end, type, [(name, declarator, init)])
for sm in re.finditer(r'(?m)^[ \t]*%s\b([^;]*);[^\n]*\n?' % EXT, b):
    if block[0] <= sm.start() < block[1]:
        continue
    if depth_at(sm.start()) > guard:
        stmts.append((sm.start(), sm.end(), None, None)); continue
    body = h[sm.start(1):sm.end(1)]
    body = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', body, flags=re.S)
    parts = [(pc.strip(), off) for pc, off in split_top(body)]
    first, _ = parts[0]
    d0, _ = expand_init(first)
    nm = declared_name(d0)
    mt = re.search(r'[\s*&]*\b%s\b' % re.escape(nm), d0) if nm else None
    if not mt:
        stmts.append((sm.start(), sm.end(), None, None)); continue
    typ = ' '.join(first[:mt.start()].split())
    ds = []
    for k, (pc, _) in enumerate(parts):
        pc = pc[mt.start():] if k == 0 else pc
        decl, init = expand_init(pc)
        decl = ' '.join(decl.split())
        ds.append((declared_name(decl), decl, init))
    stmts.append((sm.start(), sm.end(), typ, ds))

texts = {f: strip_comments(rd(f)) for f in files if os.path.abspath(f) != os.path.abspath(hdr)}


def users(name):
    rx = re.compile(r'(?<![\w.$])%s\b' % re.escape(name))
    out = []
    for f, t in texts.items():
        for mm in rx.finditer(t):
            if t[max(0, mm.start() - 2):mm.start()] == '->':
                continue
            out.append(f); break
    return out


keep_macro = False
hdr_edits = []                 # (start, end, text)
adds = {}                      # file -> [lines]
log = []
for s, e, typ, ds in stmts:
    if typ is None:
        keep_macro = True; log.append('kept (conditional/unparsed): %s' % h[s:e].strip()); continue
    externs = []
    for name, decl, init in ds:
        u = users(name)
        definition = '%s %s%s;' % (typ, decl, (' ' + init) if init else '')
        if not u:
            log.append('removed %s' % name)
        elif len(u) == 1 and not u[0].endswith('.h'):
            adds.setdefault(u[0], []).append('static ' + definition)
            log.append('static %s -> %s' % (name, u[0]))
        else:
            externs.append(decl)
            adds.setdefault(main, []).append(definition)
            log.append('shared %s (%d files)' % (name, len(u)))
    indent = re.match(r'[ \t]*', h[s:]).group(0)
    cm = re.search(r'//[^\n]*', h[s:e])
    tail = (' ' + cm.group(0)) if cm and externs else ''
    new = ('%sextern %s %s;%s\n' % (indent, typ, ', '.join(externs), tail)) if externs else ''
    hdr_edits.append((s, e, new))

if not keep_macro:
    hdr_edits.append((block[0], block[1], ''))
for s, e, new in sorted(hdr_edits, reverse=True):
    h = h[:s] + new + h[e:]
wr(hdr, h)


def insert_after_includes(t, lines):
    # right after the header's own #include when the file has one: a later
    # #include may sit in the middle of the code
    mm = re.search(r'(?m)^[ \t]*#[ \t]*include[ \t]*["<]([^">]*/)?%s[">][^\n]*\n' % re.escape(os.path.basename(hdr)), t)
    if mm:
        return t[:mm.end()] + '\n'.join(lines) + '\n' + t[mm.end():]
    depth = 0; last = 0; off = 0
    for line in t.split('\n'):
        st = line.strip()
        if re.match(r'#\s*if', st): depth += 1
        elif re.match(r'#\s*endif', st): depth -= 1
        elif depth == 0 and re.match(r'#\s*include', st): last = off + len(line) + 1
        off += len(line) + 1
    return t[:last] + '\n' + '\n'.join(lines) + '\n' + t[last:]


for f, lines in adds.items():
    t = rd(f)
    t = insert_after_includes(t, lines)
    wr(f, t)
if not keep_macro and not re.search(r'\b%s\b' % switch, h):
    t = rd(main)
    t2 = re.sub(r'(?m)^[ \t]*#[ \t]*define[ \t]+%s\b[^\n]*\n' % switch, '', t)
    if t2 != t:
        wr(main, t2)
print('\n'.join(log))
print('switch %s macro %s %s' % (switch, EXT, 'kept' if keep_macro else 'removed'))
