#!/usr/bin/env python3
"""Resolve #ifdef/#ifndef SYM blocks for a symbol known to be defined
(or undefined), like unifdef -DSYM / -USYM, for that one symbol only.

resolve_ifdef.py (-D|-U)SYM file...
Only plain '#ifdef SYM' / '#ifndef SYM' / '#if defined(SYM)' with no other
terms are resolved; nested conditionals of other symbols are kept.
"""
import os, re, sys

flag, files = sys.argv[1], sys.argv[2:]
sym, defined = flag[2:], flag[1] == 'D'


def rd(p): return open(p, 'rb').read().decode('latin-1')


def wr(p, t):
    open(p + '.n', 'wb').write(t.encode('latin-1')); os.replace(p + '.n', p)


for p in files:
    lines = rd(p).split('\n')
    out = []
    # stack entries: (ours, keep_current_branch) ; ours=False -> foreign
    stack = []
    def live():
        return all(k for ours, k in stack if ours)
    n = 0
    for ln in lines:
        s = ln.strip()
        m = re.match(r'#\s*(ifdef|ifndef|if)\b\s*(.*)', s)
        if m:
            cond = re.sub(r'//.*|/\*.*?\*/', '', m.group(2)).strip()
            mine = None
            if m.group(1) in ('ifdef', 'ifndef') and cond == sym:
                mine = (m.group(1) == 'ifdef') == defined
            elif m.group(1) == 'if' and re.fullmatch(r'(!\s*)?defined\s*\(?\s*%s\s*\)?' % sym, cond):
                mine = (not cond.startswith('!')) == defined
            if mine is not None:
                stack.append((True, mine)); n += 1; continue
            stack.append((False, True))
            if live(): out.append(ln)
            continue
        if re.match(r'#\s*else\b', s) and stack:
            ours, k = stack[-1]
            if ours:
                stack[-1] = (True, not k); continue
            if live(): out.append(ln)
            continue
        if re.match(r'#\s*elif\b', s) and stack and stack[-1][0]:
            raise SystemExit('%s: #elif in a %s block' % (p, sym))
        if re.match(r'#\s*endif\b', s) and stack:
            ours, k = stack.pop()
            if ours: continue
            if live(): out.append(ln)
            continue
        if re.match(r'#\s*define\s+%s\b' % sym, s) and live():
            n += 1; continue
        if live():
            out.append(ln)
    if n:
        wr(p, '\n'.join(out)); print(p, n)
