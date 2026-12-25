#!/usr/bin/env python3
"""Move a set of globals into members of one object.

group_globals.py --root DIR --object OBJ --header HDR --map old=new,... files...

In live code (comments and strings untouched) every bare use of an old
name becomes OBJ.new; member accesses (a.old, p->old) are left alone.
Declarations of the old names (extern declarations and the definitions)
are removed from the statements that hold them; a statement left with no
declarator goes away whole.  Each .cpp that ends up using OBJ gets
#include "HDR" after its last top-level include.  Prints what it did.
"""
import argparse, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ctext import blank, split_top, strip_comments

def rd(p): return open(p, 'rb').read().decode('latin-1')
def wr(p, t):
    open(p + '.n', 'wb').write(t.encode('latin-1')); os.replace(p + '.n', p)

TYPE = r'(?:extern\s+)?(?:static\s+)?(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:(?:struct|union|enum)\s+)?[A-Za-z_]\w*\s*'

def brace_depth(b, pos):
    return b.count('{', 0, pos) - b.count('}', 0, pos)


def block_end(b, pos):
    """End of the innermost {...} block open at pos (len(b) if none)."""
    d = 0
    for i in range(pos, len(b)):
        c = b[i]
        if c == '{': d += 1
        elif c == '}':
            if d == 0: return i
            d -= 1
    return len(b)


def in_parens(b, pos):
    """Position of the '(' left open at pos within the statement, or None."""
    d = 0
    for i in range(pos - 1, -1, -1):
        c = b[i]
        if c == ')': d += 1
        elif c == '(':
            if d == 0: return i
            d -= 1
        elif c in ';{}' and d == 0:
            return None
    return None


def decl_scope(b, pos):
    """Span where a name declared at pos hides the global: the rest of the
    enclosing block for a local, the function body for a parameter, and
    None for a declaration at file scope."""
    if brace_depth(b, pos) > 0:
        if in_parens(b, pos) is not None:
            # parameter of a lambda or a for-init declaration: be safe and
            # cover the enclosing block
            pass
        return pos, block_end(b, pos)
    op = in_parens(b, pos)
    if op is None:
        return None
    # parameter: up to the end of the body after the parameter list
    m = re.compile(r'[;{]').search(b, pos)
    if not m or m.group() == ';':
        return pos, m.end() if m else len(b)
    return pos, block_end(b, m.end())


def drop_decls(t, names, log, path):
    b = blank(t)
    # statements that start with a type and whose declarators include a name
    pat = re.compile(r'(?m)^([ \t]*)(' + TYPE + r')((?:[^;{}()]|\{[^{}]*\})*?);[ \t]*(//[^\n]*)?\n?')
    out = []; pos = 0
    for m in pat.finditer(b):
        decls = m.group(3)
        parts = [p for p, _ in split_top(decls)]
        parts = [d.strip() for d in parts]
        keep = []; hit = False
        for d in parts:
            nm = re.match(r'\**\s*([A-Za-z_]\w*)', d)
            if nm and nm.group(1) in names:
                hit = True
            else:
                keep.append(d)
        if not hit:
            continue
        typ = m.group(2).strip()
        if re.fullmatch(r'(return|goto|case|else|delete|throw)\b.*', typ):
            continue
        if brace_depth(b, m.start()) > 0 and not typ.startswith('extern'):
            log.append('%s:%d: local declaration left alone' % (path, t.count('\n', 0, m.start()) + 1))
            continue
        # take real text for kept declarators (positions in t equal those in b)
        real = t[m.start(3):m.end(3)]
        rparts = [d.strip() for d, _ in split_top(real)]
        rkeep = [rp for rp, d in zip(rparts, parts) if d in keep]
        out.append(t[pos:m.start()])
        if rkeep:
            comment = t[m.start(4):m.end(4)] if m.group(4) else ''
            out.append('%s%s %s;%s\n' % (m.group(1), t[m.start(2):m.end(2)].rstrip(),
                                         ', '.join(rkeep), (' ' + comment) if comment else ''))
        log.append('%s:%d: %s' % (path, t.count('\n', 0, m.start()) + 1,
                                  'trimmed' if rkeep else 'removed'))
        pos = m.end()
    out.append(t[pos:])
    return ''.join(out)

NOT_TYPES = {'return', 'case', 'else', 'sizeof', 'goto', 'throw', 'delete', 'new', 'do'}


def rename(t, mp, obj, path, log):
    b = strip_comments(t)   # macro bodies count, comments and strings do not
    b = re.sub(r'(?m)^([ \t]*#[ \t]*include\b)[^\n]*', lambda m: m.group(1) + ' ' * (len(m.group(0)) - len(m.group(1))), b)
    rx = re.compile(r'(?<![\w.$])(' + '|'.join(map(re.escape, mp)) + r')\b')   # calls through a pointer member too
    out = []; pos = 0; n = 0
    hidden = member_scopes(b, mp)   # (name, start, end): a member, local or parameter hides the global
    for m in rx.finditer(b):
        pre = b[max(0, m.start() - 80):m.start()].rstrip()   # 'p -> x' too
        if pre.endswith('->') or pre.endswith('.') or pre.endswith('::'):
            continue
        if re.search(r'\bgoto$', pre) or (re.match(r'\s*:(?!:)', b[m.end():m.end() + 4]) and pre[-1:] in ';{}'):
            continue    # a label of the same name
        if any(nm == m.group(1) and s <= m.start() < e for nm, s, e in hidden):
            continue
        if is_declarator(b, m.start()):
            sc = decl_scope(b, m.start())
            if sc:
                hidden.append((m.group(1),) + sc)
            log.append('%s:%d: own declaration of %s left alone%s' % (path, t.count('\n', 0, m.start()) + 1, m.group(1),
                       ' (hides it up to line %d)' % (t.count('\n', 0, sc[1]) + 1) if sc else ''))
            continue
        out.append(t[pos:m.start()]); out.append('%s.%s' % (obj, mp[m.group(1)])); pos = m.end(); n += 1
    out.append(t[pos:])
    return ''.join(out), n

BUILTIN = {'void', 'char', 'short', 'int', 'long', 'float', 'double', 'bool', 'signed', 'unsigned', 'const', 'auto'}
_typedefs = None


def known_types():
    """Typedef and struct names of the project headers (cached)."""
    global _typedefs
    if _typedefs is None:
        import glob
        _typedefs = set(BUILTIN)
        root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cuneiform_src')
        for h in glob.glob(os.path.join(root, '**', '*.h'), recursive=True):
            s = blank(open(h, 'rb').read().decode('latin-1'))
            _typedefs.update(re.findall(r'\btypedef\b[^;]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;', s))
            _typedefs.update(re.findall(r'\b(?:struct|class|union|enum)\s+(\w+)', s))
            _typedefs.update(re.findall(r'\}\s*(\w+)\s*(?:,[^;{}]*)?;', s))   # typedef struct {...} T;
    return _typedefs


_members = None


def _block_end(s, i):
    d = 0
    for j in range(i, len(s)):
        if s[j] == '{':
            d += 1
        elif s[j] == '}':
            d -= 1
            if d == 0:
                return j
    return len(s)


def class_members():
    """Data member names of the project's classes and structs (cached)."""
    global _members
    if _members is None:
        import glob
        _members = {}
        root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cuneiform_src')
        for h in glob.glob(os.path.join(root, '**', '*.h'), recursive=True) + \
                 glob.glob(os.path.join(root, '**', '*.cpp'), recursive=True):
            s = blank(open(h, 'rb').read().decode('latin-1'))
            for m in re.finditer(r'\b(?:class|struct)\s+(\w+)\s*(?::[^{;]*)?\{', s):
                body = s[m.end():_block_end(s, m.end() - 1)]
                _members.setdefault(m.group(1), set()).update(
                    re.findall(r'\b(\w+)\s*(?:\[[^\]]*\])?\s*(?:=[^;,]*)?[;,]', body))
    return _members


def member_scopes(b, names):
    """(name, start, end) for each class body and out-of-line method body
    where a data member of that class hides a global of the same name."""
    out = []
    mem = class_members()
    for m in re.finditer(r'\b(?:class|struct)\s+(\w+)\s*(?::[^{;]*)?\{', b):
        e = _block_end(b, m.end() - 1)
        out += [(n, m.end(), e) for n in names if n in mem.get(m.group(1), ())]
    for m in re.finditer(r'\b(\w+)::~?\w+\s*\([^;{]*\)\s*(?:const)?\s*(?::[^{;]*)?\{', b):
        e = _block_end(b, m.end() - 1)
        out += [(n, m.end(), e) for n in names if n in mem.get(m.group(1), ())]
    return out


def is_declarator(b, pos):
    """True when the name at pos is declared here: 'T x', or 'T *x' / 'T &x'
    with T a known type (a product or a bit-and looks the same otherwise)."""
    before = b[max(0, pos - 120):pos]
    line = before[before.rfind('\n') + 1:]
    if re.match(r'\s*#\s*define\s+\w+(\([^)]*\))?\s*$', line):
        return False    # first token of a macro body, not 'T x'
    if re.search(r',\s*[*&]*\s*$', before):
        # 'T a, b, *c;': a later declarator of a declaration statement
        st = max(b.rfind(';', 0, pos), b.rfind('{', 0, pos), b.rfind('}', 0, pos)) + 1
        stmt = b[st:pos]
        if '(' in stmt or '=' in stmt:
            return False
        d = re.match(r'\s*(?:(?:static|const|extern|register|unsigned|signed|struct|union)\s+)*([A-Za-z_]\w*)\s*[*&]*\s*[A-Za-z_]\w*', stmt)
        return bool(d) and (d.group(1) in BUILTIN or d.group(1) in known_types() or d.group(1).endswith('_t'))
    m = re.search(r'([A-Za-z_]\w*)(\s*[*&]+\s*|\s+)$', before)
    if not m or m.group(1) in NOT_TYPES:
        return False
    op = m.group(2).strip()
    if '&&' in op:
        return False
    # a declaration starts a statement, a parameter or a member: 'a[i*x]'
    # or 'y = i *x' are expressions however the names look
    tline = before[before.rfind('\n', 0, m.start(1)) + 1:m.start(1)]
    if tline.lstrip().startswith('#'):
        return False    # '#endif x', '#else x': a directive, not a type
    lead = before[:m.start(1)].rstrip()
    if lead and lead[-1] in '[=+-*/%<>&|!?^~.':   # 'a.left*x' is a member
        return False
    if op:
        return m.group(1) in known_types() or m.group(1).endswith('_t')
    return True


def add_include(t, hdr):
    if ('"%s"' % hdr) in t:
        return t
    # blank() wipes preprocessor lines, so scan the raw text; a directive
    # inside a comment is not expected at the top of these files
    depth = 0; last = None; off = 0
    b = blank(t)
    for line in t.split('\n'):
        s = line.strip()
        if b[off:off + len(line)].strip() and depth == 0:
            break           # first line of code: later #includes do not count
        if re.match(r'#\s*if', s): depth += 1
        elif re.match(r'#\s*endif', s): depth -= 1
        elif depth == 0 and re.match(r'#\s*include', s): last = off + len(line) + 1
        off += len(line) + 1
    if last is None:
        last = 0
    return t[:last] + '#include "%s"\n' % hdr + t[last:]

ap = argparse.ArgumentParser()
ap.add_argument('--object', required=True)
ap.add_argument('--header', required=True)
ap.add_argument('--map', required=True)
ap.add_argument('files', nargs='+')
a = ap.parse_args()
mp = dict(kv.split('=') for kv in a.map.split(','))
log = []
for p in a.files:
    t = rd(p); o = t
    t = drop_decls(t, set(mp), log, p)
    t, n = rename(t, mp, a.object, p, log)
    if n and p.endswith('.cpp'):
        t = add_include(t, a.header)
    if t != o:
        wr(p, t); log.append('%s: %d uses' % (p, n))
print('\n'.join(log))
