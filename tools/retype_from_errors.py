"""Fix 'invalid conversion from Handle/void* to T' errors by retyping the
declaration of the identifier at the error column (nearest preceding
'Handle|HANDLE|void * <ident>' in the same file). Reads gcc output on stdin,
run from the source root. Prints what it could not resolve."""
import re, sys, collections

ERR = re.compile(r"^(.+?):(\d+):(\d+): error: invalid conversion from '(?:Handle|void\*)'(?: \{aka 'void\*'\})? to '(\w+)'")
def byte_index(L, col):
    """gcc reports display columns (tab stop 8); return the byte index."""
    disp = 1
    for i, c in enumerate(L):
        if disp >= col:
            return i
        disp = (disp - 1) // 8 * 8 + 9 if c == '\t' else disp + 1
    return len(L)

fixes = collections.defaultdict(set)
for line in sys.stdin:
    m = ERR.match(line)
    if m:
        fixes[m[1]].add((int(m[2]), int(m[3]), m[4]))
for f, items in fixes.items():
    lines = open(f, 'rb').read().decode('latin-1').split('\n')
    for ln, col, t in sorted(items):
        L = lines[ln - 1]
        m = re.compile(r'[\w\->.]+').match(L, byte_index(L, col))
        if not m:
            print('no ident', f, ln, L.strip()); continue
        ident = re.split(r'->|\.', m[0])[-1]
        decl = re.compile(r'\b(?:Handle|HANDLE|void\s*\*)(\s*\*?\s*(?:\w+\s*(?:=[^,;]*)?,\s*)*)\b(%s)\b(?=\s*(?:[=;,)\[]))' % re.escape(ident))
        for i in range(ln - 1, -1, -1):
            d = decl.search(lines[i])
            if d:
                lines[i] = lines[i][:d.start()] + t + d[1] + d[2] + lines[i][d.end():]
                print('fixed', f, i + 1, ident, '->', t)
                break
        else:
            print('UNRESOLVED', f, ln, ident, t)
    open(f, 'wb').write('\n'.join(lines).encode('latin-1'))
