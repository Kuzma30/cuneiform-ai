#!/usr/bin/env python3
"""Give a malloc'd buffer an owning std::vector.

For a pointer variable V of type T* (file-scope or local, declared in the
given file), adds 'std::vector<T> V_storage' next to its declaration
(static at file scope) and rewrites, in that file:

  V = (T*) malloc (N * sizeof (T));      V = vb_resize (V_storage, N);
  V = (T*) realloc (V, N * sizeof (T));  V = vb_resize (V_storage, N);
  free (V);                              std::vector<T> ().swap (V_storage);

(also without the cast, and with the byte count for char-sized T). The
statement right after an allocation that only tests V for NULL (and
reports out of memory) is removed: an empty vector's data() may be NULL
where malloc(0) was not. vb_resize keeps the contents, like realloc, and
value-initializes new elements. Anything about V the tool cannot rewrite
(another free path, V passed to free through an alias, memcpy into a
NULL V...) is listed; the result must build and be checked by hand.

usage: vectorize_buffer.py <file> <var>[,<var>...]
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ctext import blank

HELPER = '''
#include <vector>

// Resize an owning vector and return its data, like realloc.
template <class T> static inline T *vb_resize (std::vector<T> &v, size_t n)
{
    v.resize (n);
    return v.data ();
}
'''

path = sys.argv[1]
names = sys.argv[2].split(',')
t = open(path, 'rb').read().decode('latin-1')
problems = []


def decl_of(t, b, v):
    """(statement end, type, at file scope) of the declaration of v."""
    for m in re.finditer(r'\b([A-Za-z_][\w ]*?)\s*\*\s*%s\b\s*(=\s*NULL\s*|=\s*0\s*)?[;,)]' % re.escape(v), b):
        typ = m.group(1).split()[-1]
        if typ in ('return', 'sizeof', 'delete') or m.group(1).strip().startswith(('(', 'return')):
            continue
        s = m.start()
        # declaration statement: its start is after ; { } and it ends with ;
        e = b.find(';', m.end() - 1)
        j = s - 1
        while j >= 0 and b[j] in ' \t\r\n':
            j -= 1
        if j >= 0 and b[j] in '(,':
            continue                     # a parameter (or a later declarator)
        depth = b[:s].count('{') - b[:s].count('}')
        qual = m.group(1).strip()
        qual = re.sub(r'\b(static|extern|register|volatile)\b', '', qual).strip()
        return e + 1, qual, depth == 0
    return None


def strip_parens(e):
    """Drop casts to size_t and redundant outer parentheses."""
    while True:
        e = e.strip()
        m = re.match(r'\(\s*size_t\s*\)\s*', e)
        if m:
            e = e[m.end():]
            continue
        if e.startswith('(') and e.endswith(')'):
            d = 0
            for i, c in enumerate(e):
                d += c == '('
                d -= c == ')'
                if d == 0 and i < len(e) - 1:
                    break
            else:
                e = e[1:-1]
                continue
        return e


def element_count(arg, elem):
    """N from 'N * sizeof (elem)' (any parenthesization), the byte count
    itself for byte-sized elements, else None."""
    e = strip_parens(arg)
    m = re.search(r'\*\s*sizeof\s*\(\s*%s\s*\)$' % re.escape(elem), e)
    if m:
        n = e[:m.start()]
        d = 0
        for c in n:
            d += c == '('
            d -= c == ')'
            if d < 0:
                return None
        return strip_parens(n) if d == 0 else None
    if elem in ('char', 'uchar', 'uint8_t', 'BYTE') and 'sizeof' not in e:
        return e
    return None


for v in names:
    b = blank(t)
    d = decl_of(t, b, v)
    if d is None:
        problems.append('%s: declaration not found' % v)
        continue
    end, typ, filescope = d
    store = v + '_storage'
    elem = typ
    sz = r'sizeof\s*\(\s*%s\s*\)' % re.escape(elem)
    count_rx = r'\(?\s*(?:\(\s*size_t\s*\)\s*)?(.+?)\s*\)?\s*\*\s*%s' % sz
    cast = r'(?:\(\s*%s\s*\*\s*\)|\(\s*P\w+\s*\))?\s*' % re.escape(elem)
    n_alloc = 0

    def alloc_sub(m):
        arg = m.group('arg').strip()
        n = element_count(arg, elem)
        if n is None:
            problems.append('%s: size not "N * sizeof (%s)": %s' % (v, elem, ' '.join(arg.split())))
            return m.group(0)
        return '%s = vb_resize (%s, %s);' % (v, store, n)

    # malloc / realloc assignments (possibly over several lines)
    rx = re.compile(r'\b%s\s*=\s*%s(?:malloc|realloc)\s*\(\s*(?:%s\s*,\s*)?(?P<arg>(?:[^;()]|\((?:[^;()]|\([^;()]*\))*\))*)\)\s*;'
                    % (re.escape(v), cast, re.escape(v)), re.S)
    def live_sub(rx, fn, t):
        """rx.sub limited to matches that start in live code."""
        b = blank(t)
        out, last, k = [], 0, 0
        for m in rx.finditer(t):
            if not b[m.start()].strip():
                continue
            r = fn(m)
            out.append(t[last:m.start()])
            out.append(r)
            last = m.end()
            k += r != m.group(0)
        out.append(t[last:])
        return ''.join(out), k

    t, k = live_sub(rx, alloc_sub, t)
    # remove the NULL test that follows an allocation
    t = re.sub(r'(vb_resize \(%s, [^;]*\);\n)(\s*\n)*[ \t]*if\s*\(\s*(?:%s\s*==\s*NULL|!\s*%s|NULL\s*==\s*%s)\s*\)\s*\n?\s*(?:\{[^{}]*\}|[^;{}]*;)[ \t]*\n'
               % (re.escape(store), re.escape(v), re.escape(v), re.escape(v)), r'\1', t)
    t, f = live_sub(re.compile(r'\bfree\s*\(\s*%s\s*\)\s*;' % re.escape(v)),
                    lambda m: 'std::vector<%s> ().swap (%s);' % (elem, store), t)
    b = blank(t)
    for m in re.finditer(r'\b(malloc|realloc|free)\s*\([^;]*\b%s\b' % re.escape(v), b):
        problems.append('%s: left: %s' % (v, t[m.start():b.find(';', m.start()) + 1].strip()[:80]))
    # storage declaration right after the pointer's declaration
    d = decl_of(t, blank(t), v)
    end = d[0]
    le = t.find('\n', end)
    if le >= 0 and not blank(t)[end:le].strip():
        end = le                         # after a trailing comment
    decl = '\n%sstd::vector<%s> %s;' % ('static ' if filescope else '', elem, store)
    if not filescope:
        ls = t.rfind('\n', 0, end) + 1
        indent = re.match(r'[ \t]*', t[ls:]).group(0)
        decl = '\n' + indent + decl.lstrip('\n')
    t = t[:end] + decl + t[end:]
    print('%s: %d allocations, %d frees, %s' % (v, k, f, 'file scope' if filescope else 'local'))

if 'vb_resize (' in t and 'static inline T *vb_resize' not in t:
    # after the last #include outside any #if block
    depth, pos, e = 0, 0, None
    for line in t.splitlines(True):
        m = re.match(r'[ \t]*#[ \t]*(\w+)', line)
        if m:
            d = m.group(1)
            if d.startswith('if'):
                depth += 1
            elif d == 'endif':
                depth -= 1
            elif d == 'include' and depth == 0:
                e = pos + len(line)
        pos += len(line)
    t = t[:e] + HELPER + t[e:]

open(path + '.new', 'wb').write(t.encode('latin-1'))
os.replace(path + '.new', path)
for p in problems:
    print('CHECK', p)
