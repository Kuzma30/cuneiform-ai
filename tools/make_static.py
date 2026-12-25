#!/usr/bin/env python3
"""Give internal linkage to global variables used by one source file only.

Input: a TSV of <source path relative to the repo>\t<variable name>, one
line per variable whose definition is in that source and which no other
object of the module references (find them with nm: defined there, 'U'
nowhere else).

In each source the file-level definition gets 'static' when every
declarator of its statement is listed; a statement that also declares
names not listed is reported and left alone. Then, in the headers and
sources given with --scan, every 'extern' declaration of a converted
name is removed (the whole statement, or its declarator). A name is
skipped when its definition is not a plain file-level statement
(macro-generated, inside a namespace or an extern "C" block, already
static, const at namespace scope).

Afterwards the compiler's -Wunused-variable / -Wunused-but-set-variable
point at the variables that were only written or never used.

usage: make_static.py <repo> <list.tsv> --scan <file>...
"""
import collections, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ctext import blank, statements, split_top, declared_name

args = sys.argv[1:]
repo, lst = args[0], args[1]
scan = args[args.index('--scan') + 1:] if '--scan' in args else []

todo = collections.defaultdict(set)
for line in open(lst):
    line = line.rstrip('\n')
    if not line:
        continue
    src, name = line.split('\t')
    todo[src].add(name)


def rd(p):
    return open(p, 'rb').read().decode('latin-1')


def wr(p, t):
    open(p + '.new', 'wb').write(t.encode('latin-1'))
    os.replace(p + '.new', p)


def at_file_scope(b, pos):
    """True when pos is outside every brace (namespace / extern block too)."""
    return b[:pos].count('{') == b[:pos].count('}')


stats = collections.Counter()


def split_statement(real, parts, decl, names):
    """'T a, b, c' with b listed -> 'static T b; T a, c' (no ';' at the
    end: the caller keeps the original one).  None when the statement has
    comments inside or a declarator the parser does not understand."""
    if None in decl or '//' in real or '/*' in real:
        return None
    m = re.search(r'[\s*&]*\b%s\b' % re.escape(decl[0]), parts[0][0])
    if m is None:
        return None
    typ = real[:m.start()].strip()
    ends = [off - 1 for _, off in parts[1:]] + [len(real)]
    pieces = [real[m.start():ends[0]]] + [real[off:end] for (_, off), end in zip(parts[1:], ends[1:])]
    pieces = [' '.join(x.split()) for x in pieces]
    st = [x for x, d in zip(pieces, decl) if d in names]
    rest = [x for x, d in zip(pieces, decl) if d not in names]
    return 'static %s %s; %s %s' % (typ, ', '.join(st), typ, ', '.join(rest))
done = set()
for src, names in sorted(todo.items()):
    p = os.path.join(repo, src)
    t = rd(p)
    b = blank(t)
    edits = []
    for s, e in statements(t, b):
        while s < e and b[s] in ' \t\r\n':
            s += 1
        stmt = b[s:e - 1]
        lead = stmt.lstrip()
        if re.match(r'(typedef|extern|using|template|return|static)\b', lead):
            continue
        parts = split_top(stmt)
        decl = [declared_name(pc) for pc, _ in parts]
        hit = [n for n in decl if n in names]
        if not hit:
            continue
        if not at_file_scope(b, s):
            for n in hit:
                print('skip (not at file scope)', src, n)
                stats['scope'] += 1
            continue
        if re.search(r'\b(const|constexpr)\b', re.split(r'\b%s\b' % hit[0], stmt, 1)[0]):
            # namespace-scope const already has internal linkage in C++
            for n in hit:
                print('skip (const)', src, n)
                stats['const'] += 1
            continue
        if len(hit) != len(decl):
            new = split_statement(t[s:e - 1], parts, decl, names)
            if new is None:
                print('skip (shares a statement with %s)' % ','.join(n for n in decl if n not in names and n), src, ','.join(hit))
                stats['mixed'] += len(hit)
                continue
            edits.append((s, e - 1, new))
            for n in hit:
                done.add(n)
                stats['split'] += 1
            continue
        edits.append((s, s, 'static '))
        for n in hit:
            done.add(n)
            stats['static'] += 1
    for s, e, new in sorted(edits, reverse=True):
        t = t[:s] + new + t[e:]
    if edits:
        wr(p, t)
    for n in sorted(names):
        if n not in done and not re.search(r'\b%s\b' % re.escape(n), b):
            print('not found', src, n)
            stats['notfound'] += 1

# extern declarations of the converted names
for p in scan:
    t = rd(p)
    changed = False
    while True:
        b = blank(t)
        hit = None
        for s, e in statements(t, b):
            while s < e and b[s] in ' \t\r\n':
                s += 1
            stmt = b[s:e - 1]
            if not re.match(r'extern\b', stmt.lstrip()) or re.match(r'extern\s*"', t[s:e]):
                continue
            parts = split_top(stmt)
            decl = [declared_name(pc) for pc, _ in parts]
            ks = [k for k, n in enumerate(decl) if n in done]
            if ks:
                hit = (s, e, parts, decl, ks)
                break
        if not hit:
            break
        s, e, parts, decl, ks = hit
        if len(ks) == len(parts):
            ls = t.rfind('\n', 0, s) + 1
            le = t.find('\n', e)
            le = len(t) if le < 0 else le
            a, z = s, e
            if not b[ls:s].strip():
                a = ls
                if not b[e:le].strip():
                    z = le + 1 if le < len(t) else le
            t = t[:a] + t[z:]
        else:
            k = ks[-1]
            pc, off = parts[k]
            if k == 0:
                m = re.search(r'[\s*&]*\b%s\b' % re.escape(decl[0]), pc)
                typ = pc[:m.start()]
                t = t[:s] + typ.rstrip() + ' ' + t[s + parts[1][1]:e - 1].lstrip() + ';' + t[e:]
            else:
                t = t[:s + off - 1] + t[s + off + len(pc):]
        stats['extern'] += 1
        changed = True
    if changed:
        wr(p, t)

print(dict(stats))
