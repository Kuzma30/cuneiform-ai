#!/usr/bin/env python3
"""Delete lines consisting of a lone ';' that the working-tree diff
added (left behind when a 'void f() {...};' definition was removed)."""
import subprocess, re, collections
d = subprocess.run(['git', 'diff', '-U0', 'cuneiform_src'], capture_output=True, text=True, errors='replace').stdout
todo = collections.defaultdict(list); f = None; ln = 0
for l in d.split('\n'):
    if l.startswith('+++ b/'):
        f = l[6:]; continue
    m = re.match(r'@@ -\S+ \+(\d+)', l)
    if m:
        ln = int(m[1]); continue
    if l.startswith('+'):
        if l.strip() == '+;':
            todo[f].append(ln)
        ln += 1
for f, lns in todo.items():
    L = open(f, 'rb').read().decode('latin-1').split('\n')
    for n in sorted(lns, reverse=True):
        assert L[n - 1].strip() == ';', (f, n, L[n - 1])
        del L[n - 1]
    open(f, 'wb').write('\n'.join(L).encode('latin-1'))
print(sum(map(len, todo.values())))
