#!/usr/bin/env python3
"""Convert K&R-style function definitions to ANSI prototypes-style definitions.

    int16_t f(a, b, c)            int16_t f(struct segm *a, char *b, int c)
      struct segm *a;      ==>    {
      char *b;
    {

Parameters without a declaration become `int`, as in C89.
Comments between the parameter list and the body are kept above the body.

Usage: knr_to_ansi.py file.cpp [...]
Files are read/written as latin-1 so CP1251 comments survive byte for byte.
"""
import re, sys

IDENT = r'[A-Za-z_]\w*'
# function header: name ( ident, ident ... )  -- nothing else inside parens
HDR = re.compile(r'(?P<name>' + IDENT + r')\s*\(\s*(?P<params>' + IDENT + r'(?:\s*,\s*' + IDENT + r')*)\s*\)')
COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)

KEYWORDS = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'case'}


def split_declarators(decl):
    """'struct x *a, b[10], (*f)(int)' -> base type, [(name, full declarator)]"""
    # split on top-level commas
    parts, depth, cur = [], 0, ''
    for ch in decl:
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        if ch == ',' and depth == 0:
            parts.append(cur); cur = ''
        else:
            cur += ch
    parts.append(cur)
    first = parts[0].strip()
    # base type = everything before the first declarator of the first part
    m = re.match(r'^(.*?)([\s*(]*' + IDENT + r'\s*(?:\[[^\]]*\]|\([^)]*\))*\s*)$', first, re.S)
    if not m:
        return None
    base = m.group(1).strip()
    if not base:
        return None
    # base may have swallowed leading '*' or '(' of declarator
    decls = [m.group(2).strip()] + [p.strip() for p in parts[1:]]
    while base and base[-1] in '*(':
        decls[0] = base[-1] + decls[0]
        base = base[:-1].rstrip()
    out = []
    for d in decls:
        names = re.findall(IDENT, d)
        if not names:
            return None
        # the declared name is the first identifier in the declarator
        out.append((names[0], d))
    return base, out


def convert(text):
    n = 0
    pos = 0
    res = []
    for m in HDR.finditer(text):
        if m.start() < pos:
            continue
        if m.group('name') in KEYWORDS:
            continue
        # must start a line-level definition: preceded on its line by a type, not inside an expression
        line_start = text.rfind('\n', 0, m.start()) + 1
        prefix = text[line_start:m.start()]
        if not prefix.strip() or re.search(r'[=;{}(),]', prefix):
            continue
        # after ')' we need declarations then '{' (comments allowed)
        rest_start = m.end()
        brace = text.find('{', rest_start)
        if brace < 0:
            continue
        between = text[rest_start:brace]
        stripped = COMMENT.sub(' ', between)
        if not stripped.strip() or not stripped.strip().endswith(';'):
            continue
        if re.search(r'[{}=]', stripped):
            continue
        params = [p.strip() for p in m.group('params').split(',')]
        decl_of = {}
        ok = True
        for decl in [d for d in stripped.split(';') if d.strip()]:
            sd = split_declarators(' '.join(decl.split()))
            if sd is None:
                ok = False; break
            base, items = sd
            for name, d in items:
                if name not in params:
                    ok = False; break
                decl_of[name] = f'{base} {d}'
            if not ok:
                break
        if not ok:
            print(f'cannot convert: {m.group("name")}', file=sys.stderr)
            continue
        new_params = ', '.join(decl_of.get(p, f'int {p}') for p in params)
        comments = COMMENT.findall(between)
        res.append(text[pos:m.start()])
        res.append(f'{m.group("name")}({new_params})\n')
        for c in comments:
            res.append(c + '\n')
        pos = brace
        n += 1
    res.append(text[pos:])
    return ''.join(res), n


if __name__ == '__main__':
    total = 0
    for f in sys.argv[1:]:
        s = open(f, encoding='latin-1').read()
        out, n = convert(s)
        if n:
            open(f, 'w', encoding='latin-1').write(out)
            print(f'{f}: {n}')
            total += n
    print('converted', total)
