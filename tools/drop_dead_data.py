#!/usr/bin/env python3
"""Delete global variables the linker found unreferenced.

Input: a TSV of <source path relative to the repo>\t<mangled>\t<demangled>
for variables whose .bss/.data/.rodata section was discarded from every
object built from that source (see tools/drop_dead.py for how such a
list is made), and a file with the demangled names of variables that
still have a live definition somewhere.

In each source file, the file-level declaration of every listed
variable is removed: the whole statement when it declares only that
name, otherwise just its declarator (the type moves to the next one when
the first is removed). Class statics, function-local statics, constants (they may be folded
into their uses) and function-pointer declarators are skipped. Afterwards 'extern'
declarations of removed names that are defined live nowhere are deleted
wherever the name has no other mention in that file. Files are handled
as latin-1.

usage: drop_dead_data.py <repo> <dead.tsv> <live_names.txt> [keep,names]
"""
import re, sys, os, collections

repo, dead_tsv, live_file = sys.argv[1:4]
live = set(open(live_file).read().split('\n'))
keep = set(sys.argv[4].split(',')) if len(sys.argv) > 4 else set()

todo = collections.defaultdict(set)
for line in open(dead_tsv):
    src, mangled, dem = line.rstrip('\n').split('\t')
    if '::' in dem or '.' in dem or ' ' in dem or dem in keep or not re.fullmatch(r'\w+', dem):
        continue
    todo[src].add(dem)

def blank(t):
    """Comments, strings, chars and preprocessor lines replaced by spaces
    (same length), so offsets stay valid."""
    def sp(m):
        return re.sub(r'[^\n]', ' ', m.group(0))
    t = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', sp, t, flags=re.S)
    t = re.sub(r'(?m)^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', sp, t)
    return t

def strip_comments(t):
    """Comments and literals blanked, preprocessor lines (macro bodies) kept."""
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'',
                  lambda m: re.sub(r'[^\n]', ' ', m.group(0)), t, flags=re.S)

def statements(t, b):
    """(start, end) of file-level statements ending in ';' (end after ';')."""
    depth = 0
    start = 0
    for i, c in enumerate(b):
        if c in '({[':
            depth += 1
        elif c in ')}]':
            depth -= 1
            if depth == 0 and c == '}':
                # a function body or a namespace/extern block closing; a
                # struct/array initializer continues to its ';'
                j = i + 1
                while j < len(b) and b[j] in ' \t\r\n':
                    j += 1
                if j < len(b) and b[j] not in ';,=':
                    start = i + 1
        elif c == ';' and depth == 0:
            yield start, i + 1
            start = i + 1

def split_top(s):
    """Split on commas outside brackets; returns (piece, offset) pairs."""
    out, depth, last = [], 0, 0
    for i, c in enumerate(s):
        if c in '({[<':
            depth += 1
        elif c in ')}]>':
            depth -= 1
        elif c == ',' and depth == 0:
            out.append((s[last:i], last))
            last = i + 1
    out.append((s[last:], last))
    return out

def declared_name(piece):
    """Name declared by a declarator (text before '=' / '[' / ':')."""
    head = re.split(r'[=\[:]', piece, 1)[0]
    if '(' in head:
        return None
    ids = re.findall(r'[A-Za-z_]\w*', head)
    return ids[-1] if ids else None

def remove_var(t, name):
    b = blank(t)
    for s, e in statements(t, b):
        # skip leading comments / preprocessor lines / blank space
        while s < e and b[s] in ' \t\r\n':
            s += 1
        stmt_b = b[s:e - 1]
        if not re.search(r'\b%s\b' % re.escape(name), stmt_b):
            continue
        lead = stmt_b.lstrip()
        if re.match(r'(typedef|extern|using|namespace|template|class|struct\s+\w+\s*\{|enum|union\s+\w*\s*\{|return)\b', lead):
            continue
        # constants may be folded into their uses (no data reference left)
        if re.search(r'\b(const|constexpr)\b', re.split(r'\b%s\b' % re.escape(name), stmt_b, 1)[0]):
            continue
        parts = split_top(stmt_b)
        names = [declared_name(p) for p, _ in parts]
        if name not in names:
            continue
        k = names.index(name)
        if len(parts) == 1:
            # whole statement; also its line if nothing else is on it
            a, z = s, e
            # 'static struct { ... } name = ...;': the unnamed (or only
            # locally used) aggregate goes with its only variable
            j = s - 1
            while j >= 0 and b[j] in ' \t\r\n':
                j -= 1
            if j >= 0 and b[j] == '}':
                d, o2 = 0, j
                while o2 >= 0:
                    if b[o2] == '}':
                        d += 1
                    elif b[o2] == '{':
                        d -= 1
                        if d == 0:
                            break
                    o2 -= 1
                ls0 = b.rfind(';', 0, o2)
                ls1 = b.rfind('}', 0, o2)
                hs = max(ls0, ls1) + 1
                head = b[hs:o2]
                m = re.fullmatch(r'\s*((?:static|const|volatile)\s+)*(struct|class|union)(\s+\w+)?\s*', head)
                if m:
                    tag = (m.group(3) or '').strip()
                    if not tag or not re.search(r'\b%s\b' % re.escape(tag), b[:hs] + b[e:]):
                        a = hs
                        while a < o2 and b[a] in ' \t\r\n':
                            a += 1
            ls = t.rfind('\n', 0, a) + 1
            le = t.find('\n', z)
            le = len(t) if le < 0 else le
            at_line_start = not b[ls:a].strip()
            if at_line_start:
                a = ls
                # the rest of the line (a trailing comment) goes too
                if not b[z:le].strip():
                    z = le + 1 if le < len(t) else le
            # leading whitespace of the statement start (blank lines inside)
            while a > ls and t[a - 1] in ' \t':
                a -= 1
            return t[:a] + t[z:], True
        # one declarator of several
        p, off = parts[k]
        if k == 0:
            # keep the type: everything before the declarator's own tokens
            m = re.search(r'[\s*&]*\b%s\b' % re.escape(name), p)
            typ = p[:m.start()]
            nxt, noff = parts[1]
            new_stmt = typ.rstrip() + ' ' + t[s + noff:e - 1].lstrip()
            return t[:s] + new_stmt + ';' + t[e:], True
        ps = s + off - 1          # the comma before it
        pe = s + off + len(p)
        return t[:ps] + t[pe:], True
    return t, False

stats = collections.Counter()
removed = collections.Counter()
for src, names in sorted(todo.items()):
    path = os.path.join(repo, src)
    if not os.path.exists(path):
        print('missing', src)
        continue
    t = open(path, 'rb').read().decode('latin-1')
    o = t
    for n in sorted(names):
        t2, ok = remove_var(t, n)
        if ok and re.search(r'\b%s\b' % re.escape(n), strip_comments(t2)):
            # still named in this file: an argument of a macro that
            # expands to nothing, so the linker never saw the use
            print('kept (still referenced)', src, n)
            stats['kept'] += 1
            continue
        t = t2
        stats['ok' if ok else 'notfound'] += 1
        if ok:
            removed[n] += 1
        else:
            print('not found', src, n)
    if t != o:
        open(path, 'wb').write(t.encode('latin-1'))

files = []
for d, _, fs in os.walk(os.path.join(repo, 'cuneiform_src')):
    files += [os.path.join(d, f) for f in fs if f.endswith(('.cpp', '.h', '.c'))]
for f in files:
    t = open(f, 'rb').read().decode('latin-1')
    o = t
    for n in removed:
        if n in live or n not in t:
            continue
        pat = re.compile(r'^[ \t]*extern\s+[^;(){},]*?\b%s\b\s*(\[[^\]]*\]\s*)*;[ \t]*(//[^\n]*)?\n' % re.escape(n), re.M)
        t2 = pat.sub('', t)
        if t2 != t and not re.search(r'\b%s\b' % re.escape(n), blank(t2)):
            t = t2
            stats['extern'] += 1
    if t != o:
        open(f, 'wb').write(t.encode('latin-1'))
print(dict(stats))
