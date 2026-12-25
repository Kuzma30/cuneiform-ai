#!/usr/bin/env python3
"""Act on gcc's unused-entity warnings.

Reads gcc output (lines 'path:line:col: warning: ... [-Wunused-...]') and
edits the sources:

  unused variable 'x'                 the declarator x is removed from its
  'x' defined but not used (variable)  declaration (the whole statement
                                       when it is the only one)
  'f' declared 'static' but never      the prototype is removed
      defined
  'f' defined but not used (function)  the function definition is removed

A variable whose initializer calls something (could have side effects),
one in a for/if/while header, a constructor-style declaration or
anything else not plainly a declaration is reported and left alone.
Paths in the warnings are taken relative to --root. Files are handled as
latin-1.

usage: drop_unused.py --root <dir> <warnings.txt>
"""
import collections, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ctext import blank, split_top, declared_name

args = sys.argv[1:]
root = args[args.index('--root') + 1]
wfile = [a for a in args if a not in ('--root', root)][0]

KINDS = [
    (re.compile(r"unused variable '(\w+)'"), 'var'),
    (re.compile(r"'(?:const )?(?:[\w:<>*& ]+ )?\**(\w+)(?:\[\d*\])*' defined but not used \[-Wunused-(?:const-)?variable"), 'var'),
    (re.compile(r"'[^']*?(\w+)\([^']*\)' declared 'static' but never defined"), 'proto'),
    (re.compile(r"'[^']*?(\w+)\([^']*\)' defined but not used \[-Wunused-function"), 'func'),
]

todo = collections.defaultdict(set)
for line in open(wfile):
    m = re.match(r'([^:]+):(\d+):(\d+): warning: (.*)', line.strip())
    if not m:
        continue
    path, ln, col, msg = m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)
    for rx, kind in KINDS:
        mm = rx.search(msg)
        if mm:
            todo[os.path.join(root, path)].add((ln, col, kind, mm.group(1)))
            break
    else:
        print('unhandled:', line.strip())


def rd(p):
    return open(p, 'rb').read().decode('latin-1')


def wr(p, t):
    open(p + '.new', 'wb').write(t.encode('latin-1'))
    os.replace(p + '.new', p)


def line_offsets(t):
    offs = [0]
    for i, c in enumerate(t):
        if c == '\n':
            offs.append(i + 1)
    return offs


def find_name(t, b, offs, ln, col, name):
    """Offset of the occurrence of name on line ln nearest to gcc's
    (display, tab = 8) column col."""
    ls = offs[ln - 1]
    le = t.find('\n', ls)
    le = len(t) if le < 0 else le
    best = None
    for m in re.finditer(r'\b%s\b' % re.escape(name), b[ls:le]):
        disp = 1
        for c in t[ls:ls + m.start()]:
            disp = (disp - 1) // 8 * 8 + 9 if c == '\t' else disp + 1
        d = abs(disp - col)
        if best is None or d < best[0]:
            best = (d, ls + m.start())
    return None if best is None else best[1]


def stmt_at(b, pos):
    """(start, end) of the statement around pos, end after its ';'.
    None when pos is inside parentheses (a for/if header, an argument)."""
    d = 0
    i = pos - 1
    while i >= 0:
        c = b[i]
        if c in ')]':
            d += 1
        elif c in '([':
            if d == 0:
                return None
            d -= 1
        elif c == '}':
            j = i + 1
            while j < len(b) and b[j] in ' \t\r\n':
                j += 1
            if d == 0 and b[j:j + 1] not in (',', ';'):
                break
            d += 1
        elif c == '{':
            if d == 0:
                break
            d -= 1
        elif c == ';' and d == 0:
            break
        i -= 1
    s = i + 1
    d = 0
    j = pos
    while j < len(b):
        c = b[j]
        if c in '([{':
            d += 1
        elif c in ')]}':
            if d == 0:
                return None
            d -= 1
        elif c == ';' and d == 0:
            return s, j + 1
        j += 1
    return None


def cut_statement(t, b, s, e):
    """Remove t[s:e], with its line when nothing else is on it."""
    while s < e and b[s] in ' \t\r\n':
        s += 1
    ls = t.rfind('\n', 0, s) + 1
    le = t.find('\n', e)
    le = len(t) if le < 0 else le
    if not b[ls:s].strip() and not b[e:le].strip():
        return t[:ls] + t[le + 1 if le < len(t) else le:]
    return t[:s] + t[e:]


def remove_declarator(t, b, s, e, name, allow_calls):
    while s < e and b[s] in ' \t\r\n':
        s += 1
    stmt = b[s:e - 1]
    if re.match(r'\s*(return|typedef|using|goto|case|delete)\b', stmt):
        return None, 'not a declaration'
    parts = split_top(stmt)
    if allow_calls:
        # prototypes: the declarator is 'name(' (possibly '(*name)(')
        names = [name if re.search(r'\b%s\s*\(' % re.escape(name), p) else None for p, _ in parts]
    else:
        names = [declared_name(p) for p, _ in parts]
    if name not in names:
        return None, 'declarator not found'
    k = names.index(name)
    piece, off = parts[k]
    init = piece.split('=', 1)[1] if '=' in piece else ''
    if not allow_calls and re.search(r'\b(?!sizeof\b)[A-Za-z_]\w*\s*\(', init):
        return None, 'initializer calls a function'
    if len(parts) == 1:
        return cut_statement(t, b, s, e), None
    if k == 0:
        m = re.search(r'[\s*&]*\b%s\b' % re.escape(name), piece)
        typ = piece[:m.start()]
        return t[:s] + typ.rstrip() + ' ' + t[s + parts[1][1]:e - 1].lstrip() + ';' + t[e:], None
    return t[:s + off - 1] + t[s + off + len(piece):], None


def remove_function(t, b, pos):
    """Remove the definition whose name is at pos: from the start of its
    declaration to the closing brace of its body."""
    i = pos - 1
    while i >= 0 and b[i] not in ';}{':
        i -= 1
    s = i + 1
    o = b.find('{', pos)
    if o < 0 or ';' in b[pos:o]:
        return None
    d = 0
    for j in range(o, len(b)):
        if b[j] == '{':
            d += 1
        elif b[j] == '}':
            d -= 1
            if d == 0:
                return cut_statement(t, b, s, j + 1)
    return None


stats = collections.Counter()
for p, items in sorted(todo.items()):
    t = rd(p)
    for ln, col, kind, name in sorted(items, reverse=True):
        b = blank(t)
        offs = line_offsets(t)
        pos = find_name(t, b, offs, ln, col, name)
        if pos is None:
            print('name not on line: %s:%d %s' % (p, ln, name))
            stats['notfound'] += 1
            continue
        if kind == 'func':
            nt = remove_function(t, b, pos)
            why = 'no body found'
        else:
            se = stmt_at(b, pos)
            if se is None:
                nt, why = None, 'inside parentheses'
            else:
                nt, why = remove_declarator(t, b, se[0], se[1], name, kind == 'proto')
        if nt is None:
            print('skip %s:%d %s (%s)' % (p, ln, name, why))
            stats['skip'] += 1
            continue
        t = nt
        stats[kind] += 1
    wr(p, t)
print(dict(stats))
