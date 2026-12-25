#!/usr/bin/env python3
"""Propagate constants left behind by tools/fold_debug.py, to a fixed point.

* Variables: a name whose every occurrence in the tree is a declaration
  (file-scope or initialised with a constant), an assignment of the same
  constant, or a plain read (no address taken, no increment, not a member
  or qualified name) holds that constant forever: reads become the
  constant, the assignments and (single-declarator) declarations go.
* Functions: a free function all of whose definitions are '{ return C; }'
  (or empty and void) is replaced at its direct call sites (when the
  arguments have no side effects; void calls are deleted as statements).

After each round the conditions are folded again (fold_debug.fold_once).
Constants: TRUE FALSE NULL 0 "" -1.

usage: fold_constants.py <root> [--skip name,...]
"""
import os, re, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fold_debug as fd

LIT = {'TRUE': fd.T, 'FALSE': fd.F, 'NULL': fd.N, '0': fd.Z, '""': fd.Q, '-1': fd.M}
LITRE = r'(?:TRUE|FALSE|NULL|0|""|-1|\(\s*(?:Bool|Bool32|Handle|int|void\s*\*)\s*\)\s*(?:NULL|0|TRUE|FALSE))'
KEYWORDS = set('if else while for do switch case return sizeof goto break continue default new delete typedef struct class union enum public private protected operator template typename this const static extern volatile inline virtual unsigned signed void int char long short float double bool true false TRUE FALSE NULL'.split())

def lit_kind(s):
    s = s.strip()
    m = re.fullmatch(r'\(\s*(?:Bool|Bool32|Handle|int|void\s*\*)\s*\)\s*(\S+)', s)
    if m:
        s = m.group(1)
    return LIT.get(s)

def load(root, skipdirs=('hdebug',)):
    files = {}
    for d, ds, fs in os.walk(root):
        ds[:] = [x for x in ds if x not in skipdirs]
        for f in fs:
            if f.endswith(('.cpp', '.h', '.c')):
                p = os.path.join(d, f)
                files[p] = open(p, 'rb').read().decode('latin-1')
    return files

def stmt_start(b, i):
    """Start of the statement containing position i (after ; { } at depth)."""
    d = 0
    j = i - 1
    while j >= 0:
        c = b[j]
        if c in ')]':
            d += 1
        elif c in '([':
            if d == 0:
                return None          # inside parentheses: parameter / argument
            d -= 1
        elif d == 0 and c in ';{}':
            return j + 1
        j -= 1
    return 0

def depth_at(b, i):
    return b.count('{', 0, i) - b.count('}', 0, i)

EXPR_WORDS = {'return', 'case', 'else', 'sizeof', 'delete', 'throw', 'do'}
DECL_HEAD = r'(?:(?:static|extern|const|unsigned|signed|volatile|struct)\s+)*[A-Za-z_]\w*[\s\*]*'

def call_argument(b, s, e):
    """The occurrence [s,e) is a whole argument of a function call."""
    j = fd.skip_ws_back(b, s)
    k = fd.skip_ws(b, e)
    if j < 0 or b[j] not in '(,' or b[k:k + 1] not in ',)':
        return False
    d = 0
    i = j if b[j] == ',' else j + 1
    while i > 0:
        i -= 1
        c = b[i]
        if c in ')]':
            d += 1
        elif c in '([':
            if d == 0:
                if c != '(':
                    return False
                w = fd.word_before(b, i)
                return bool(w) and w not in ('if', 'while', 'for', 'switch', 'return', 'sizeof')
            d -= 1
        elif c in ';{}' and d == 0:
            return False
    return False

def classify(b, s, name):
    """Kind of the occurrence of name at s: ('assign', lit, a, z) |
    ('decl', lit|None, a, z, whole) | ('read',) | ('bad',)."""
    e = s + len(name)
    if s > 0 and (b[s - 1] in '.' or b[s - 2:s] in ('->', '::')):
        return ('bad',)
    j = fd.skip_ws_back(b, s)
    k = fd.skip_ws(b, e)
    nxt = b[k:k + 2]
    prevc = b[j] if j >= 0 else ''
    if b[j - 1:j + 1] in ('++', '--') or nxt in ('++', '--'):
        return ('bad',)
    if re.match(r'(\+|-|\*|/|%|\||&|\^|<<|>>)=', b[k:k + 3]):
        return ('bad',)
    if b[k:k + 1] in '[(':
        return ('bad',)
    decl_ctx = False
    if prevc and (prevc.isalnum() or prevc == '_'):
        decl_ctx = fd.word_before(b, j + 1) not in EXPR_WORDS
    elif prevc in ('*', '&') and b[j - 1:j + 1] != '&&':
        return ('bad',)      # declarator, address-of or an ambiguous operator
    st = stmt_start(b, s)
    if st is not None:
        st = fd.skip_ws(b, st)
    if decl_ctx:
        if st is None:
            return ('bad',)  # parameter
        head = b[st:s].strip()
        if not re.fullmatch(DECL_HEAD, head) or head.split()[0] in EXPR_WORDS:
            return ('bad',)
        m = re.match(r'=\s*(%s)\s*([;,])' % LITRE, b[k:])
        if b[k:k + 1] == '=' and b[k:k + 2] != '==':
            if not m:
                return ('bad',)
            return ('decl', lit_kind(m.group(1)), st, k + m.end(), m.group(2) == ';')
        if b[k:k + 1] in ';,':
            if depth_at(b, s) != 0 and not head.startswith(('static', 'extern')):
                return ('bad',)
            return ('decl', None, st, k + 1, b[k:k + 1] == ';')
        return ('bad',)
    if b[k:k + 1] == '=' and b[k:k + 2] != '==':
        m = re.match(r'=\s*(%s)\s*;' % LITRE, b[k:])
        if not m or st is None or st != s:
            return ('bad',)
        return ('assign', lit_kind(m.group(1)), st, k + m.end())
    if call_argument(b, s, e):
        return ('bad',)
    if prevc == ',' and st is not None and re.match(r'(?:(?:static|extern|const|unsigned|signed|volatile|struct|EXTLIN|EXTERN)\s+)*[A-Za-z_]\w*[\s\*]+\**[A-Za-z_]', b[st:s]) \
            and not re.match(r'(return|case|else|delete|throw)\b', b[st:s]):
        return ('bad',)      # a later declarator of a list
    return ('read',)

def find_vars(files, blanks, skip):
    cands = collections.defaultdict(set)
    pat = re.compile(r'(?<![\w.>:])([A-Za-z_]\w*)\s*=\s*(%s)\s*;' % LITRE)
    for p, b in blanks.items():
        for m in pat.finditer(b):
            if m.group(1) not in KEYWORDS and m.group(1) not in skip:
                cands[m.group(1)].add(lit_kind(m.group(2)))
    single = {n: k.pop() for n, k in cands.items() if len(k) == 1}
    if not single:
        return {}
    rx = re.compile(r'\b(%s)\b' % '|'.join(map(re.escape, sorted(single, key=len, reverse=True))))
    occ = collections.defaultdict(list)
    bad = set()
    for p, b in blanks.items():
        for m in rx.finditer(b):
            name = m.group(1)
            if name in bad:
                continue
            c = classify(b, m.start(), name)
            if c[0] == 'bad' or (c[0] in ('assign', 'decl') and c[1] not in (None, single[name])):
                bad.add(name)
                continue
            occ[name].append((p, m.start(), c))
    out = {}
    for name, lit in single.items():
        if name not in bad and occ[name]:
            out[name] = (lit, occ[name])
    return out

def find_funcs(files, blanks, skip):
    defs = collections.defaultdict(list)
    rx = re.compile(r'(?m)^[ \t]*(?:(?:static|inline|extern)\s+)*(?:const\s+)?[A-Za-z_][\w]*(?:\s*\(\s*[A-Za-z_]\w*\s*\))?[\s\*&]+([A-Za-z_]\w*)\s*\(')
    for p, b in blanks.items():
        for m in rx.finditer(b):
            name = m.group(1)
            if name in KEYWORDS or name in skip:
                continue
            po = b.index('(', m.end(1))
            try:
                pc = fd.match(b, po)
            except ValueError:
                continue
            k = fd.skip_ws(b, pc)
            if b[k:k + 1] != '{' or fd.depth_at(b, m.start()) if False else b[k:k + 1] != '{':
                continue
            if depth_at(b, m.start()) != 0:
                defs[name].append(None)
                continue
            try:
                e = fd.match(b, k)
            except ValueError:
                continue
            body = b[k + 1:e - 1].strip()
            ret = re.match(r'[ \t]*(?:(?:static|inline|extern)\s+)*(?:const\s+)?(\w+)', b[m.start():]).group(1)
            void = ret == 'void' and '*' not in b[m.start():m.end(1)]
            mm = re.fullmatch(r'return\s*\(?\s*(%s)\s*\)?\s*;' % LITRE, body)
            if mm:
                defs[name].append(lit_kind(mm.group(1)))
            elif body == '' and void:
                defs[name].append(fd.VOID)
            elif body == 'return;' and void:
                defs[name].append(fd.VOID)
            else:
                defs[name].append(None)
    out = {}
    for name, ks in defs.items():
        if None in ks or len(set(ks)) != 1:
            continue
        # no member / qualified use, no other definition
        bad = False
        for b in blanks.values():
            if re.search(r'(\.|->|::)\s*%s\b' % re.escape(name), b):
                bad = True
                break
        if not bad:
            out[name] = ks[0]
    return out

def apply_vars(files, vs):
    edits = collections.defaultdict(list)
    for name, (lit, occ) in vs.items():
        for p, s, c in occ:
            if c[0] == 'read':
                edits[p].append((s, s + len(name), lit, 'read'))
            elif c[0] == 'assign':
                edits[p].append((c[2], c[3], '', 'stmt'))
            elif c[0] == 'decl' and c[4]:
                edits[p].append((c[2], c[3], '', 'decl'))
    changed = set()
    for p, es in edits.items():
        t = files[p]
        b = fd.blank(t)
        for a, z, new, kind in sorted(es, reverse=True):
            if kind == 'read':
                t = t[:a] + new + t[z:]
                b = b[:a] + new + b[z:]
            else:
                body = fd.is_body_position(b, a)
                t = fd.replace_statement(t, b, a, z, '', body)
                b = fd.blank(t)
        files[p] = t
        changed.add(p)
    return changed

def apply_funcs(files, fs):
    changed = set()
    if not fs:
        return changed
    rx = re.compile(r'\b(%s)\s*\(' % '|'.join(sorted(map(re.escape, fs), key=len, reverse=True)))
    for p in list(files):
        t = files[p]
        b = fd.blank(t)
        ms = list(rx.finditer(b))
        if not ms:
            continue
        t0 = t
        for m in reversed(ms):
            s = m.start()
            if s > 0 and (b[s - 1] in '.:>' or b[s - 1].isalnum() or b[s - 1] == '_'):
                continue
            prev = fd.word_before(b, s)
            jb = fd.skip_ws_back(b, s)
            if prev and prev not in ('return', 'else', 'do', 'case') and jb >= 0 and (b[jb].isalnum() or b[jb] in '_*&'):
                continue          # declaration / definition
            if fd.macro_decl_before(b, s):
                continue
            st = stmt_start(b, s)
            if st is not None:
                head = b[st:s].strip()
                if head and re.fullmatch(DECL_HEAD, head) and head.split()[0] not in EXPR_WORDS:
                    continue      # 'Type *name(' : a declaration
            po = b.index('(', m.end() - 1)
            try:
                e = fd.match(b, po)
            except ValueError:
                continue
            k = fd.skip_ws(b, e)
            if b[k:k + 1] == '{':
                continue          # a definition with an odd head
            args = b[po + 1:e - 1]
            if fd.side_effects(args):
                continue
            kind = fs[m.group(1)]
            stmt = b[k:k + 1] == ';' and (jb < 0 or b[jb] in ';{}' or fd.is_body_position(b, s) or (b[jb] == ':' and b[jb - 1:jb + 1] != '::'))
            if stmt:
                t = fd.replace_statement(t, b, s, k + 1, '', fd.is_body_position(b, s))
                b = fd.blank(t)
            elif kind != fd.VOID:
                t = t[:s] + kind + t[e:]
                b = b[:s] + kind + b[e:]
        if t != t0:
            files[p] = t
            changed.add(p)
    return changed

def fold(files, ps):
    for p in ps:
        t = files[p]
        t = re.sub(r'!\s*__DPT__', fd.F, t)
        t = re.sub(r'!\s*__DPF__', fd.T, t)
        t = re.sub(r'!\s*__DP[ZN]__', fd.T, t)
        t = re.sub(r'!\s*__DP[QM]__', fd.F, t)
        for _ in range(100000):
            t, ch = fd.fold_once(t, p)
            if not ch:
                break
        files[p] = fd.finalize(t)

def assumed_vars(files, blanks, assume):
    """Occurrences of variables the caller has proven constant by hand
    (--assume name=LIT).  Reads are replaced, assignments and whole
    declarations of that literal are deleted; anything else is reported
    and left alone for a manual fix."""
    out = {}
    for name, lit in assume.items():
        occ = []
        rx = re.compile(r'\b%s\b' % re.escape(name))
        for p, b in blanks.items():
            for m in rx.finditer(b):
                c = classify(b, m.start(), name)
                if c[0] == 'read' or (c[0] in ('assign', 'decl') and c[1] in (None, lit)):
                    occ.append((p, m.start(), c))
                else:
                    ln = b.count('\n', 0, m.start()) + 1
                    fd.log.append('%s:%d: assumed %s left: %s' % (p, ln, name,
                                  ' '.join(files[p].split('\n')[ln - 1].split())[:100]))
        out[name] = (lit, occ)
    return out

def main():
    root = sys.argv[1]
    skip = set()
    if '--skip' in sys.argv:
        skip = set(sys.argv[sys.argv.index('--skip') + 1].split(','))
    assume = {}
    if '--assume' in sys.argv:
        for kv in sys.argv[sys.argv.index('--assume') + 1].split(','):
            k, v = kv.split('=')
            assume[k] = lit_kind(v)
    files = load(root)
    orig = dict(files)
    if assume:
        blanks = {p: fd.blank(t) for p, t in files.items()}
        ch = apply_vars(files, assumed_vars(files, blanks, assume))
        fold(files, ch)
        skip |= set(assume)
    for rnd in range(30):
        blanks = {p: fd.blank(t) for p, t in files.items()}
        vs = find_vars(files, blanks, skip)
        fs = find_funcs(files, blanks, skip)
        if not vs and not fs:
            break
        print('round %d: %d variables, %d functions' % (rnd, len(vs), len(fs)), file=sys.stderr)
        print('  vars:', ' '.join(sorted(vs)), file=sys.stderr)
        print('  funcs:', ' '.join(sorted(fs)), file=sys.stderr)
        ch = apply_vars(files, vs) | apply_funcs(files, fs)
        if not ch:
            break
        fold(files, ch)
        skip |= set(vs) | set(fs)     # handled; their leftovers are declarations
    n = 0
    for p, t in files.items():
        if t != orig[p]:
            open(p, 'wb').write(t.encode('latin-1'))
            n += 1
    for l in fd.log:
        print(l)
    print('changed files:', n, file=sys.stderr)

if __name__ == '__main__':
    main()
