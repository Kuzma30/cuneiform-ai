#!/usr/bin/env python3
"""Delete statements that follow return/break/continue/goto in the same
block (up to the closing brace, a label, case/default, or a preprocessor
line, any of which may make later code reachable again).

usage: drop_unreachable.py file...
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fold_debug as fd

JUMP = re.compile(r'\b(return|break|continue|goto)\b')

def once(t):
    b = fd.blank(t)
    for m in JUMP.finditer(b):
        i = m.start()
        if i > 0 and (b[i - 1].isalnum() or b[i - 1] == '_'):
            continue
        j = fd.skip_ws_back(b, i)
        if j >= 0 and b[j] not in ';{}:':
            continue
        if j >= 0 and b[j] == ':' and b[j - 1:j + 1] == '::':
            continue
        if fd.is_body_position(b, i):
            continue
        try:
            e = fd.statement_end(b, i)
        except (ValueError, AssertionError, IndexError):
            continue
        k = fd.skip_ws(b, e)
        if k >= len(b) or b[k] == '}':
            continue
        if re.search(r'(?m)^[ \t]*#', t[e:k]):
            continue
        w = fd.word_at(b, k)
        if w in ('case', 'default'):
            continue
        if w and re.fullmatch(r'[A-Z][A-Z0-9_]*', w):
            continue                     # a macro may expand to case labels
        if w and re.match(r'\s*:(?!:)', b[k + len(w):]):
            continue                     # a label
        try:
            z = fd.statement_end(b, k)
        except (ValueError, AssertionError, IndexError):
            continue
        if re.search(r'(?m)^[ \t]*#', t[k:z]) and not fd.pp_balanced(t[k:z]):
            continue
        if re.search(r'\b(case|default)\b', b[k:z]) and re.search(r'\bswitch\b', b[:k]):
            # a case label nested in the dropped statement may be jumped to
            if not re.search(r'\bswitch\b', b[k:z]):
                continue
        # a label inside the dropped statement could be a goto target
        if re.search(r'(?<![:\w])[A-Za-z_]\w*\s*:(?!:)', re.sub(r'\b(case|default)\b[^:]*:', '', b[k:z])) \
                and re.search(r'\bgoto\b', b):
            continue
        a2, z2 = fd.line_span(t, k, z)
        if (a2, z2) == (k, z):
            continue                     # shares a line with other code (macros?)
        return t[:a2] + t[z2:], True
    return t, False

def main():
    n = 0
    for p in sys.argv[1:]:
        t0 = t = open(p, 'rb').read().decode('latin-1')
        while True:
            t, ch = once(t)
            if not ch:
                break
        if t != t0:
            open(p, 'wb').write(t.encode('latin-1'))
            n += 1
    print('changed files:', n, file=sys.stderr)

if __name__ == '__main__':
    main()
