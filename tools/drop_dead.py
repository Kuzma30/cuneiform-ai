#!/usr/bin/env python3
"""Delete function definitions the linker found unreferenced.

Input: a TSV of <source path relative to the repo>\t<mangled>\t<demangled>
(made from an -ffunction-sections / --gc-sections --print-gc-sections
build, keeping only symbols removed from every object that defines them)
and a file of '<source>\t<qualified name>' lines for every live definition
(an overload in the same file that is still used keeps the name).

For each source file, every listed function whose qualified name has no
live definition in that file is removed: its definition (found as 'Name(' or
'Class::Name(' at statement level, followed by a body) up to the
matching brace, plus a directly preceding '//'-separator block. Then
prototypes of the removed free functions ('...Name(...);' as a whole
statement at file level) are dropped (DEC_FUN-style declarations are
left alone: their macros may paste a prefix onto the name) in every file where the bare name no longer occurs
otherwise. Files are handled as latin-1.

usage: drop_dead.py <repo> <dead.tsv> <live_quals.txt> [keep,names]
"""
import re, sys, os, collections

repo, dead_tsv, live_file = sys.argv[1:4]
live = set(open(live_file).read().split('\n'))
live_anywhere = set(l.split('\t')[-1] for l in live)
# names still referenced from branches the compiler folds away (kept)
keep = set(sys.argv[4].split(',')) if len(sys.argv) > 4 else set()

def qual(d):
    depth = 0
    for i, c in enumerate(d):
        if c == '<': depth += 1
        elif c == '>': depth -= 1
        elif c == '(' and depth == 0: return d[:i]
    return d

todo = collections.defaultdict(collections.Counter)
for line in open(dead_tsv):
    src, _, dem = line.rstrip('\n').split('\t')
    q = qual(dem)
    if src + '\t' + q in live or q in keep or '<' in q or 'operator' in q or '{' in q or '~' in q:
        continue
    todo[src][q] += 1

def skip_string(s, i):
    q = s[i]; i += 1
    while i < len(s) and s[i] != q:
        i += 2 if s[i] == '\\' else 1
    return i + 1

def match(s, i, open_c, close_c):
    """s[i] == open_c; return index after the matching close_c."""
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if s.startswith('//', i):
            i = s.find('\n', i); i = n if i < 0 else i; continue
        if s.startswith('/*', i):
            j = s.find('*/', i + 2); i = n if j < 0 else j + 2; continue
        if c in '"\'':
            i = skip_string(s, i); continue
        if c == open_c: depth += 1
        elif c == close_c:
            depth -= 1
            if depth == 0: return i + 1
        i += 1
    return -1

def remove_definition(s, q):
    name = re.escape(q).replace(r'\:\:', r'\s*::\s*')
    for m in re.finditer(r'(?<![\w:])' + name + r'\s*\(', s):
        # start of the declaration: beginning of its line (after previous ; } or line start)
        ls = s.rfind('\n', 0, m.start()) + 1
        head = s[ls:m.start()]
        if re.search(r'[=;{}]|\breturn\b|//|^\s*#', head):
            continue
        pe = match(s, m.end() - 1, '(', ')')
        if pe < 0: continue
        k = pe
        while True:  # skip const / noexcept / K&R-less whitespace / comments
            mm = re.compile(r'\s+|const\b|noexcept\b|/\*.*?\*/|//[^\n]*', re.S).match(s, k)
            if not mm or mm.end() == k: break
            k = mm.end()
        if k >= len(s) or s[k] != '{':
            continue
        e = match(s, k, '{', '}')
        if e < 0: continue
        if e < len(s) and s[e] == '\n': e += 1
        # a return type / template line directly above belongs to it
        b = ls
        while b > 0:
            pl = s.rfind('\n', 0, b - 1) + 1
            prev = s[pl:b].strip()
            if prev and not re.search(r'[;{}]\s*$|\*/\s*$|^#|^//', prev):
                b = pl
            else:
                break
        # also a separator comment block directly above
        while True:
            pl = s.rfind('\n', 0, b - 1) + 1
            if b > 0 and re.fullmatch(r'[ \t]*//[-=*/#_ \t]*\n', s[pl:b]):
                b = pl
            else:
                break
        return s[:b] + s[e:], True
    return s, False

removed_free = collections.Counter()
stats = collections.Counter()
for src, quals in sorted(todo.items()):
    path = os.path.join(repo, src)
    if not os.path.exists(path):
        print('missing', src); continue
    s = open(path, 'rb').read().decode('latin-1')
    o = s
    for q, n in sorted(quals.items()):
        for _ in range(n):  # one definition per overload
            s, ok = remove_definition(s, q)
            stats['ok' if ok else 'notfound'] += 1
            if ok and '::' not in q:
                removed_free[q] += 1
            if not ok:
                print('not found', src, q)
    if s != o:
        open(path, 'wb').write(s.encode('latin-1'))

def stmt_start(t, pos):
    """True if the previous non-blank line ends a statement or is a
    comment/preprocessor line (so pos starts a declaration of its own,
    not a continuation of 'void a(), b();')."""
    for line in reversed(t[:pos].split('\n')[:-1]):
        l = line.strip()
        if not l:
            continue
        return bool(re.search(r'[;{}]$|\*/$|^#|^//', l))
    return True

def depth0(t, pos):
    """True if pos is outside any brace block (not in a class body)."""
    code = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: ' ' * len(m.group(0)), t[:pos], flags=re.S)
    return code.count('{') == code.count('}')

# prototypes of removed free functions, where the name is otherwise unused
files = []
for d, _, fs in os.walk(os.path.join(repo, 'cuneiform_src')):
    files += [os.path.join(d, f) for f in fs if f.endswith(('.cpp', '.h', '.c'))]
texts = {f: open(f, 'rb').read().decode('latin-1') for f in files}
for name in removed_free:
    if name in live_anywhere:  # a live definition elsewhere still needs them
        continue
    proto = re.compile(r'^[ \t]*(?:extern[ \t]+|static[ \t]+)?[\w \t\*&:<>,]*?\b' + re.escape(name) +
                       r'\s*\([^;{}()]*(?:\([^;{}()]*\)[^;{}()]*)*\)\s*;[ \t]*(//[^\n]*)?\n', re.M)
    dec = re.compile(r'^[ \t]*\w*DEC_FUNC?\s*\([^,]*,\s*' + re.escape(name) + r'\s*,[^\n]*\n', re.M)
    for f, t in texts.items():
        if name not in t: continue
        t2 = proto.sub(lambda m: '' if depth0(t, m.start()) and stmt_start(t, m.start()) else m.group(0), t)
        rest = re.sub(r'//[^\n]*|/\*.*?\*/', '', t2, flags=re.S)
        if re.search(r'\b' + re.escape(name) + r'\b', rest):
            # still used/defined here (another overload or a call): keep prototypes
            continue
        if t2 != t:
            texts[f] = t2
            open(f, 'wb').write(t2.encode('latin-1'))
            stats['proto'] += 1
print(dict(stats))
