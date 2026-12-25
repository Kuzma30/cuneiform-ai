#!/usr/bin/env python3
"""Make char* variables/arrays const where they are initialised with or
assigned string literals (GCC -Wwrite-strings sites that are not calls).

For each warning site, walks back to the enclosing declaration
'[static] char *name[...] = {' / 'char *name = "..."' (also pchar) and
rewrites its type to const char *. Assignments 'name = "..."' make the
declaration of name in the same file const. Latin-1 bytes, newlines kept.

usage: constify_decls.py <warnings.log>
"""
import re, sys, collections

DECL = re.compile(r'(?P<pre>(?:^|[;{}\n])[ \t]*(?:static[ \t]+|extern[ \t]+)?)(?P<t>(?:signed[ \t]+)?char[ \t]*\*|pchar\b|PCHAR\b)(?P<post>[ \t]*(?:const[ \t]+)?\**[ \t]*(?P<name>[A-Za-z_]\w*)[ \t]*(?:\[[^\]]*\][ \t]*)*=)')

def main():
    sites = collections.defaultdict(set)
    for l in open(sys.argv[1], encoding='latin-1'):
        m = re.match(r'(.+?):(\d+):(\d+): warning: .*\[-Wwrite-strings\]', l)
        if m:
            sites[m.group(1)].add((int(m.group(2)), int(m.group(3))))
    total = 0
    for f, locs in sites.items():
        s = open(f, encoding='latin-1', newline='').read()
        lines = s.split('\n')
        starts = [0]
        for ln in lines:
            starts.append(starts[-1] + len(ln) + 1)
        targets = set()   # offsets of declaration type tokens
        names = set()
        for ln, col in locs:
            off = starts[ln - 1] + col - 1
            # assignment 'name = "lit"' on this line?
            line = lines[ln - 1]
            ma = re.search(r'([A-Za-z_]\w*)\s*=\s*$', line[:col - 1])
            if ma and not re.search(r'char|pchar|PCHAR', line[:col - 1]):
                names.add(ma.group(1)); continue
            # enclosing declaration: last DECL match ending before off whose
            # initializer has not been closed by ';' in between
            best = None
            for m in DECL.finditer(s, max(0, off - 20000), off):
                seg = s[m.end():off]
                depth = seg.count('{') - seg.count('}')
                if ';' in re.sub(r'"(?:\\.|[^"\\])*"', '', seg) and depth <= 0:
                    continue
                best = m
            if best:
                targets.add(best.start('t'))
        for name in names:
            for m in DECL.finditer(s):
                pass
            mm = re.search(r'(?:^|[;{}\n])[ \t]*(?:static[ \t]+|extern[ \t]+)?((?:signed[ \t]+)?char[ \t]*\*|pchar\b)[ \t]*' + re.escape(name) + r'\b[ \t]*[;=\[]', s, re.M)
            if mm:
                targets.add(mm.start(1))
            else:
                print('no declaration of', name, 'in', f)
        for t in sorted(targets, reverse=True):
            m = re.match(r'(?:signed[ \t]+)?char[ \t]*\*|pchar\b|PCHAR\b', s[t:])
            s = s[:t] + 'const char *' + s[t + m.end():]
            total += 1
        open(f, 'w', encoding='latin-1', newline='').write(s)
    print('declarations changed:', total)

main()
