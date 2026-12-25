#!/usr/bin/env python3
"""Make char* parameters const where callers pass string literals.

Reads GCC -Wwrite-strings warnings (file:line:col) from a log, works out
for each site which function is called and which argument is the
literal, then rewrites that parameter of every declaration/definition of
the function under the source root from char* (char *, pchar, PCHAR) to
const char*. Files are treated as latin-1 bytes so encodings survive.

usage: constify_params.py <warnings.log> <src-root> [--only f1,f2]
"""
import os, re, sys, collections

def call_at(src_lines, ln, col):
    """(function, argument index) of the literal at line ln, column col."""
    # gather text from a few lines before up to the column
    start = max(0, ln - 6)
    text = '\n'.join(src_lines[start:ln - 1] + [src_lines[ln - 1][:col - 1]])
    depth = 0
    argi = 0
    i = len(text) - 1
    while i >= 0:
        ch = text[i]
        if ch in '"\'':
            q = ch; i -= 1
            while i >= 0 and not (text[i] == q and (i == 0 or text[i-1] != '\\')):
                i -= 1
        elif ch in ')]}':
            depth += 1
        elif ch in '([{':
            if depth == 0:
                if ch != '(':
                    return None
                m = re.search(r'([A-Za-z_]\w*)\s*$', text[:i])
                return (m.group(1), argi) if m else None
            depth -= 1
        elif ch == ',' and depth == 0:
            argi += 1
        elif ch == ';' and depth == 0:
            return None
        i -= 1
    return None

CHARP = re.compile(r'^(\s*)(?:(?:signed\s+)?char\s*\*|pchar\b|PCHAR\b|LPSTR\b)(?!\s*\*)')

def split_params(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch in '([': depth += 1
        if ch in ')]': depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur); cur = ''
        else:
            cur += ch
    out.append(cur)
    return out

def constify_param(p):
    if re.match(r'\s*const\b', p):
        return p
    m = CHARP.match(p)
    if not m:
        return p
    rest = p[m.end():]
    return m.group(1) + 'const char *' + rest.lstrip(' ') if rest.strip() else m.group(1) + 'const char *'

DECL_PREFIX = re.compile(r'(?:^|[\s*&)])(?:void|int|char|short|long|unsigned|signed|Bool|Bool16|Bool32|BOOL|int16_t|int32_t|uint16_t|uint32_t|uchar|FILE\s*\*|static|extern|inline|Handle|[A-Z_]+_FUNC\s*\([^)]*\)|DEC_FUN\s*\([^,]*,|[A-Za-z_]\w*\s*\*?)\s*\**\s*(?:[A-Za-z_]\w*::)?$')

def rewrite(root, wanted):
    """wanted: {func: set(arg indices)}; returns count of changed params"""
    changed = 0
    for dp, _, fs in os.walk(root):
        for f in fs:
            if not f.endswith(('.cpp', '.h', '.c')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='latin-1', newline='').read()
            if not any(fn in s for fn in wanted):
                continue
            orig = s
            for fn, idxs in wanted.items():
                pos = 0
                pat = re.compile(r'\b' + re.escape(fn) + r'\s*(?:,\s*)?\(')
                while True:
                    m = pat.search(s, pos)
                    if not m:
                        break
                    pos = m.end()
                    # declaration/definition: preceded on its line by a type
                    ls = s.rfind('\n', 0, m.start()) + 1
                    before = s[ls:m.start()]
                    if not before.strip() or re.search(r'[=;]|\breturn\b|\bif\b|\bwhile\b', before):
                        continue
                    if before.rstrip().endswith(('.', '->')):
                        continue
                    if not re.search(r'[A-Za-z_*&)]\s*(?:[A-Za-z_]\w*::)?$', before):
                        continue
                    # find matching paren
                    open_i = s.index('(', m.start())
                    depth, j = 0, open_i
                    while j < len(s):
                        if s[j] == '(': depth += 1
                        elif s[j] == ')':
                            depth -= 1
                            if depth == 0: break
                        j += 1
                    params = s[open_i + 1:j]
                    # a declaration has typed parameters
                    parts = split_params(params)
                    if not any(re.search(r'\b(char|pchar|PCHAR|int|void|cell|RecVersions|int16_t|CSTR_rast|FILE|const)\b', x) for x in parts):
                        continue
                    new = list(parts)
                    for k in idxs:
                        if k < len(new):
                            c = constify_param(new[k])
                            if c != new[k]:
                                new[k] = c; changed += 1
                    newp = ','.join(new)
                    s = s[:open_i + 1] + newp + s[j:]
                    pos = open_i + 1 + len(newp)
            if s != orig:
                open(p, 'w', encoding='latin-1', newline='').write(s)
    return changed

def main():
    log, root = sys.argv[1], sys.argv[2]
    only = None
    if len(sys.argv) > 4 and sys.argv[3] == '--only':
        only = set(sys.argv[4].split(','))
    wanted = collections.defaultdict(set)
    cache = {}
    for l in open(log, encoding='latin-1'):
        m = re.match(r'(.+?):(\d+):(\d+): warning: .*\[-Wwrite-strings\]', l)
        if not m:
            continue
        f, ln, col = m.group(1), int(m.group(2)), int(m.group(3))
        if f not in cache:
            cache[f] = open(f, encoding='latin-1').read().split('\n')
        r = call_at(cache[f], ln, col)
        if r and (only is None or r[0] in only):
            wanted[r[0]].add(r[1])
    for fn in sorted(wanted):
        print(fn, sorted(wanted[fn]))
    print('changed params:', rewrite(root, wanted))

if __name__ == '__main__':
    main()
