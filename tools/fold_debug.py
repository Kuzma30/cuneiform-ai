#!/usr/bin/env python3
"""Remove calls of an inactive debug API and fold the code they guarded.

The DPUMA debug layer (LDPUMA_*, and the Snp* layer built on it) only
does something when a DPUMA.DLL can be loaded, which never exists on
this platform: LDPUMA_Skip() is always TRUE, windows are NULL, drawing
does nothing. This tool rewrites the sources accordingly:

* a call used as a statement is deleted ('if (x) call();' keeps an
  empty ';' that the folding below removes);
* a call used for its value becomes the constant the inactive layer
  returns (placeholders __DPT__/__DPF__/__DPZ__/__DPN__ while folding);
* 'if'/'while' conditions containing such a constant are simplified
  with short-circuit rules ('a && FALSE' is folded only when 'a' has no
  side effects), and decided statements are replaced by the branch that
  runs; empty statements and empty blocks left behind are removed.

Statements spanning preprocessor lines are not folded and are reported,
as are calls whose dropped arguments contain other calls.

usage: fold_debug.py [--consts name=T|F|Z|N|VOID,...] file...
"""
import re, sys

T, F, Z, N, VOID = '__DPT__', '__DPF__', '__DPZ__', '__DPN__', 'VOID'
Q, M = '__DPQ__', '__DPM__'      # "" and -1
PH = {T: True, F: False, Z: False, N: False, Q: True, M: True}
FINAL = {T: 'TRUE', F: 'FALSE', Z: '0', N: 'NULL', Q: '""', M: '-1'}

CONSTS = {}
for n in 'Skip SkipEx ProgressStep SetConsoleProperty'.split():
    CONSTS['LDPUMA_' + n] = T
for n in 'IsActive GetUserPoint RegVariable SetFileName Init Done'.split():
    CONSTS['LDPUMA_' + n] = F
for n in 'WaitUserInput CSTR_Monitor CSTR_GetPosition CSTR_GetLength ConsoleN FPuts Console'.split():
    CONSTS['LDPUMA_' + n] = Z
for n in 'CreateWindow GetWindowHandle GetDIBptr FOpen HandLayout GetPrevSkipOwner'.split():
    CONSTS['LDPUMA_' + n] = N
CONSTS['LDPUMA_GetFileName'] = Q
CONSTS['LDPUMA_ConsoleGetCurLine'] = M
for n in ('Stop DeleteRects DeleteLines DrawRect DrawLine MessageBoxOk Registry '
          'StartLoop LoopNext DrawRaster RasterText ZoomToRect UnregVariable '
          'DrawString DeleteStrings DestroyWindow CSTR_SetPosition DestroyRasterWnd '
          'ShowCutPoint CSTR_Update RegistryHelp ProgressStart ProgressFinish '
          'ConsoleClear FClose RasterHeader DrawFocusRect UpdateView DrawLineTip '
          'DrawRectTip StatusLine').split():
    CONSTS['LDPUMA_' + n] = VOID
CONSTS.update({'SnpSkip': T, 'SnpIsActive': F, 'SnpGetUserPoint': F,
               'SnpGetUserRect': F, 'SnpMessBoxYesNo': F, 'SnpGetUserString': F,
               'SnpGetUserLong': F, 'SnpWaitUserInput': Z, 'SnpLog': Z,
               'SnpSetZoneOn': Z})
for n in ('SnpSetTools SnpStatusLine SnpDrawRect SnpHideRects SnpDrawLine '
          'SnpHideLines SnpDrawFocusRect SnpSetZoneOff SnpUpdateViews SnpMessBoxOk '
          'SnpNotifyAppl SnpRasterText SnpDrawRaster SnpAddNode SnpStartLoop '
          'SnpLoopNext SnpZoomToRect SnpRasterHeader SnpFreezeChilds').split():
    CONSTS[n] = VOID

log = []
logged = set()

# ---------------------------------------------------------------- lexing
def blank(t):
    """Comments, string/char literals and preprocessor lines -> spaces."""
    out = list(t)
    i, n = 0, len(t)
    bol = True
    while i < n:
        c = t[i]
        if bol and c in ' \t':
            i += 1
            continue
        if bol and c == '#':
            j = i
            while j < n and t[j] != '\n':
                if t[j] == '\\' and j + 1 < n and t[j + 1] == '\n':
                    j += 2
                    continue
                j += 1
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
            continue
        bol = False
        if c == '\n':
            bol = True
            i += 1
        elif t.startswith('//', i):
            j = t.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif t.startswith('/*', i):
            j = t.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and t[j] != c and t[j] != '\n':
                j += 2 if t[j] == '\\' else 1
            j = min(j + 1, n)
            for k in range(i + 1, j - 1):
                if out[k] != '\n':     # a backslash-newline inside a literal
                    out[k] = ' '
            i = j
        else:
            i += 1
    return ''.join(out)

def match(b, i):
    """Index after the bracket matching the one at b[i]."""
    o = b[i]
    c = {'(': ')', '[': ']', '{': '}'}[o]
    d = 0
    for j in range(i, len(b)):
        if b[j] == o:
            d += 1
        elif b[j] == c:
            d -= 1
            if d == 0:
                return j + 1
    raise ValueError('unbalanced')

def skip_ws(b, i):
    while i < len(b) and b[i] in ' \t\r\n':
        i += 1
    return i

def skip_ws_back(b, i):
    """Index of the last non-space char before i, or -1."""
    i -= 1
    while i >= 0 and b[i] in ' \t\r\n':
        i -= 1
    return i

def word_at(b, i):
    m = re.match(r'[A-Za-z_]\w*', b[i:])
    return m.group(0) if m else ''

def word_before(b, i):
    """The identifier ending at i (exclusive), skipping spaces."""
    j = skip_ws_back(b, i)
    k = j
    while k >= 0 and (b[k].isalnum() or b[k] == '_'):
        k -= 1
    return b[k + 1:j + 1]

def statement_end(b, i):
    """End of the statement starting at i (after skipping spaces)."""
    i = skip_ws(b, i)
    if i >= len(b):
        raise ValueError('eof')
    if b[i] == '{':
        return match(b, i)
    if b[i] == ';':
        return i + 1
    w = word_at(b, i)
    if w == 'if':
        p = skip_ws(b, i + 2)
        e = statement_end(b, match(b, p))
        j = skip_ws(b, e)
        if word_at(b, j) == 'else':
            e = statement_end(b, j + 4)
        return e
    if w in ('for', 'while', 'switch'):
        p = skip_ws(b, i + len(w))
        return statement_end(b, match(b, p))
    if w == 'do':
        e = statement_end(b, i + 2)
        j = skip_ws(b, e)
        assert word_at(b, j) == 'while'
        p = skip_ws(b, j + 5)
        q = skip_ws(b, match(b, p))
        assert b[q] == ';'
        return q + 1
    if w in ('case', 'default'):
        raise ValueError('label')
    j = i
    while j < len(b):
        c = b[j]
        if c in '([{':
            j = match(b, j)
            continue
        if c == ';':
            return j + 1
        if c == '}':
            raise ValueError('no ;')
        j += 1
    raise ValueError('eof')

def is_body_position(b, i):
    """True when a statement starting at i is the body of if/else/for/while/do
    (so it may not simply vanish)."""
    j = skip_ws_back(b, i)
    if j < 0:
        return False
    if b[j] == ')':
        # find the matching '(' and the keyword before it
        d = 0
        k = j
        while k >= 0:
            if b[k] == ')':
                d += 1
            elif b[k] == '(':
                d -= 1
                if d == 0:
                    break
            k -= 1
        return word_before(b, k) in ('if', 'for', 'while', 'switch')
    w = word_before(b, j + 1)
    return w in ('else', 'do')

def macro_decl_before(b, s):
    """True when s follows 'MACRO(type)' (a declaration such as
    CSTR_FUNC(Bool32) name(...))."""
    j = skip_ws_back(b, s)
    if j < 0 or b[j] != ')':
        return False
    d = 0
    k = j
    while k >= 0:
        if b[k] == ')':
            d += 1
        elif b[k] == '(':
            d -= 1
            if d == 0:
                break
        k -= 1
    w = word_before(b, k)
    return bool(w) and w not in ('if', 'for', 'while', 'switch', 'return', 'sizeof') and re.fullmatch(r'[A-Z][A-Z0-9_]*', w) is not None

def side_effects(s):
    s = re.sub(r'__DP[TFZNQM]__', '', s)
    if re.search(r'[\w\]\)]\s*\(', s):
        return True
    if re.search(r'\+\+|--|(?<![=!<>])=(?!=)|\+=|-=|\*=|/=|\|=|&=|\^=|<<=|>>=', s):
        return True
    return False

# ------------------------------------------------------- condition folding
class Node:
    def __init__(self, val, text, se, changed, prec):
        self.val, self.text, self.se, self.changed, self.prec = val, text, se, changed, prec

def split_top(s, b, op):
    """Split s at top-level occurrences of op ('||' or '&&')."""
    parts, d, last, i = [], 0, 0, 0
    while i < len(b):
        c = b[i]
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
        elif d == 0 and b.startswith(op, i):
            parts.append((s[last:i], b[last:i]))
            last = i + 2
            i += 2
            continue
        elif d == 0 and c in '?':
            return None          # ternary at top level: leave alone
        i += 1
    parts.append((s[last:], b[last:]))
    return parts

def fold_expr(s, b):
    """Fold a boolean expression. s: text, b: blanked text (same length)."""
    st = s.strip()
    if not st:
        return Node(None, s, False, False, 9)
    lead = len(s) - len(s.lstrip())
    s1, b1 = s.strip(), b[lead:lead + len(s.strip())]
    for op, prec in (('||', 1), ('&&', 2)):
        parts = split_top(s1, b1, op)
        if parts is None:
            return Node(None, s1, side_effects(b1), False, 0)
        if len(parts) > 1:
            nodes = [fold_expr(p, q) for p, q in parts]
            absorb = op == '||'          # value that decides the result
            out = []
            changed = any(n.changed for n in nodes)
            for n in nodes:
                if n.val is absorb:
                    if all(not m.se for m in out):
                        return Node(absorb, FINAL[T if absorb else F], False, True, 9)
                    out.append(n)
                    changed = True
                    break                # rest is never evaluated
                if n.val is (not absorb):
                    changed = True
                    continue             # neutral element
                out.append(n)
            if not out:
                return Node(not absorb, FINAL[F if absorb else T], False, True, 9)
            # a trailing absorbing constant after side-effect operands
            if out[-1].val is absorb:
                if len(out) == 1:
                    return out[0]
            if len(out) == 1 and changed:
                n = out[0]
                return Node(n.val, n.text, n.se, True, n.prec)
            if not changed:
                return Node(None, s1, any(n.se for n in nodes), False, prec)
            txt = (' %s ' % op).join(n.text if n.prec >= prec else '(%s)' % n.text for n in out)
            return Node(None, txt, any(n.se for n in out), True, prec)
    if b1.startswith('!') and not b1.startswith('!='):
        n = fold_expr(s1[1:], b1[1:])
        if n.val is not None:
            return Node(not n.val, FINAL[T if not n.val else F], n.se, True, 9)
        if n.changed:
            return Node(None, '!' + (n.text if n.prec >= 8 else '(%s)' % n.text), n.se, True, 8)
        return Node(None, s1, n.se, False, 8)
    if b1.startswith('(') and match(b1, 0) == len(b1):
        n = fold_expr(s1[1:-1], b1[1:-1])
        if n.val is not None or n.changed:
            return n
        return Node(None, s1, n.se, False, 9)
    if s1 in PH:
        return Node(PH[s1], s1, False, True, 9)
    m = re.fullmatch(r'\(\s*(?:Bool|Bool32|Bool16|int|BOOL)\s*\)\s*(__DP[TFZNQM]__)', s1)
    if m:
        return Node(PH[m.group(1)], s1, False, True, 9)
    m = re.fullmatch(r'(__DP[TFZNQM]__)\s*(==|!=)\s*(TRUE|FALSE|0|NULL)|(TRUE|FALSE|0|NULL)\s*(==|!=)\s*(__DP[TFZNQM]__)', s1)
    if m:
        ph = m.group(1) or m.group(6)
        lit = m.group(3) or m.group(4)
        op = m.group(2) or m.group(5)
        v = PH[ph] == (lit == 'TRUE')
        v = v if op == '==' else not v
        return Node(v, s1, False, True, 9)
    return Node(None, s1, side_effects(b1), False, 3)

# ------------------------------------------------------------ rewriting
def line_span(t, a, z):
    """Widen [a,z) to whole lines when only blanks (and a trailing comment)
    surround it."""
    ls = t.rfind('\n', 0, a) + 1
    le = t.find('\n', z)
    le = len(t) if le < 0 else le
    before = t[ls:a]
    after = t[z:le]
    if before.strip() == '' and (after.strip() == '' or after.strip().startswith('//')):
        return ls, min(le + 1, len(t))
    return a, z

def indent_of(t, i):
    ls = t.rfind('\n', 0, i) + 1
    m = re.match(r'[ \t]*', t[ls:])
    return m.group(0)

def unwrap_block(t, b, a, z, target_indent):
    """Text of block [a,z) ('{...}') without its braces, re-indented, when
    its top level declares nothing; otherwise the block itself."""
    inner = t[a + 1:z - 1]
    binner = b[a + 1:z - 1]
    # declarations at the top level of the block?
    d = 0
    top = []
    for c in binner:
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
        top.append(c if d == 0 or c in '([{' and d == 1 else ' ')
    top = ''.join(top)
    for st in re.split(r'[;{}]', top):
        st = st.strip()
        if re.match(r'(?:static\s+|const\s+|unsigned\s+|signed\s+|struct\s+)*[A-Za-z_][\w:]*(?:\s*<[^;]*>)?[\s\*&]+\**[A-Za-z_]\w*\s*(?:=|\[|,|$|\()', st) \
                and not re.match(r'(return|delete|goto|case|else|throw)\b', st):
            return t[a:z]
    lines = inner.split('\n')
    # drop the first line if empty (text after '{'), last if blank
    if lines and lines[0].strip() == '':
        lines = lines[1:]
    if lines and lines[-1].strip() == '':
        lines = lines[:-1]
    if not lines:
        return ''
    ind = [re.match(r'[ \t]*', l).group(0) for l in lines if l.strip()]
    common = ind[0] if ind else ''
    for x in ind:
        while not x.startswith(common):
            common = common[:-1]
    out = []
    for l in lines:
        if l.strip():
            out.append(target_indent + l[len(common):])
        else:
            out.append('')
    return '\n'.join(out).strip('\n')

def replace_statement(t, b, a, z, new, body):
    """Replace statement [a,z) by new (a statement text or '')."""
    if new == '':
        if body:
            return t[:a] + ';' + t[z:]
        a2, z2 = line_span(t, a, z)
        return t[:a2] + t[z2:]
    if '\n' in new:
        # new starts with indentation already for every line
        a2, z2 = line_span(t, a, z)
        if (a2, z2) != (a, z):
            return t[:a2] + new + '\n' + t[z2:]
        return t[:a] + new.lstrip() + t[z:]
    return t[:a] + new.strip() + t[z:]

def is_empty_stmt(t, b, a, z):
    s = b[a:z].strip()
    return s == ';' or re.fullmatch(r'\{[\s;]*\}', s) is not None

def fold_once(t, path):
    b = blank(t)
    # 1. if / while statements with placeholder conditions or empty bodies
    for m in reversed(list(re.finditer(r'\b(if|while)\b', b))):
        kw = m.group(1)
        i = m.start()
        if i > 0 and (b[i - 1].isalnum() or b[i - 1] == '_'):
            continue
        p = skip_ws(b, m.end())
        if p >= len(b) or b[p] != '(':
            continue
        if kw == 'while':
            # skip the 'while' of a do-while
            j = skip_ws_back(b, i)
            if j >= 0 and b[j] == '}':
                continue
        try:
            q = match(b, p)
            e1 = statement_end(b, q)
            j = skip_ws(b, e1)
            has_else = kw == 'if' and word_at(b, j) == 'else'
            e2 = statement_end(b, j + 4) if has_else else e1
        except (ValueError, AssertionError, IndexError):
            continue
        cond, bcond = t[p + 1:q - 1], b[p + 1:q - 1]
        body = is_body_position(b, i)
        then_a, then_z = skip_ws(b, q), e1
        else_a = skip_ws(b, j + 4) if has_else else None
        span_txt = t[i:e2]
        has_pp = re.search(r'(?m)^[ \t]*#', span_txt) is not None
        n = fold_expr(cond, bcond) if '__DP' in cond else None
        ind = indent_of(t, i)
        def branch_text(a, z):
            s = b[a:z].strip()
            if s.startswith('{'):
                u = unwrap_block(t, b, a, z, ind)
                return ind + u if u.startswith('{') else u
            return ind + t[a:z].strip()
        if n is not None and n.val is not None and not n.se:
            if kw == 'while':
                if n.val is False and not has_pp:
                    return replace_statement(t, b, i, e2, '', body), True
                continue
            if n.val:
                keep = (then_a, then_z)
                drop = t[j:e2] if has_else else ''
            else:
                keep = (else_a, e2) if has_else else None
                drop = t[then_a:then_z]
            if not pp_balanced(drop) or (keep and not pp_balanced(t[keep[0]:keep[1]])) \
                    or not pp_balanced(t[i:then_a]) or (has_else and not pp_balanced(t[then_z:else_a])):
                log.append('%s:%d: preprocessor inside folded if' % (path, t.count('\n', 0, i) + 1))
                continue
            if keep is None:
                return replace_statement(t, b, i, e2, '', body), True
            if body:
                return t[:i] + t[keep[0]:keep[1]].strip() + t[e2:], True
            return replace_statement(t, b, i, e2, branch_text(*keep), body), True
        if n is not None and n.changed and n.val is None and n.text.strip() != cond.strip():
            return t[:p + 1] + n.text + t[q - 1:], True
        if n is not None and (n.se or n.val is None) and '__DP' in n.text:
            continue
        if kw == 'if' and not has_pp:
            se = side_effects(bcond)
            t_empty = is_empty_stmt(t, b, then_a, then_z)
            e_empty = has_else and is_empty_stmt(t, b, else_a, e2)
            if has_else and e_empty:
                # drop 'else ;'
                return t[:e1] + t[e2:], True
            if t_empty and not has_else and not se:
                return replace_statement(t, b, i, e2, '', body), True
            if t_empty and has_else:
                c = cond.strip()
                neg = '!' + c if re.fullmatch(r'[\w.>\[\]-]+(\([^()]*\))?', c) else '!(%s)' % c
                fe = fold_expr(neg, blank(neg))
                return t[:i] + 'if(%s) ' % fe.text + t[else_a:e2].strip() + t[e2:], True
    return t, False

def pp_balanced(s):
    """Preprocessor conditionals in s are complete (#if ... #endif)."""
    d = 0
    for m in re.finditer(r'(?m)^[ \t]*#[ \t]*(\w+)', s):
        w = m.group(1)
        if w.startswith('if'):
            d += 1
        elif w == 'endif':
            d -= 1
            if d < 0:
                return False
        elif w in ('else', 'elif') and d == 0:
            return False
    return d == 0

def finalize(t):
    for k, v in FINAL.items():
        t = t.replace(k, v)
    # a label left directly before '}' needs a statement
    t = re.sub(r'(\b(?:default|case\b[^;:\n]*)[ \t]*:)([ \t]*\n[ \t]*\})', r'\1 ;\2', t)
    t = re.sub(r'(?m)^([ \t]*(?!(?:public|private|protected|default)\b)[A-Za-z_]\w*[ \t]*:)(?!:)([ \t]*\n[ \t]*\})', r'\1 ;\2', t)
    return t

# ------------------------------------------------------------ calls
CALL = re.compile(r'\b(%s)\s*\(' % '|'.join(sorted(CONSTS, key=len, reverse=True)))

def replace_calls(t, path):
    b = blank(t)
    ms = [m for m in CALL.finditer(b)]
    changed = False
    for m in reversed(ms):
        s = m.start()
        # not a member/qualified name, not a declaration
        if s > 0 and (b[s - 1] in '.:>' or b[s - 1].isalnum() or b[s - 1] == '_'):
            continue
        prev = word_before(b, s)
        jb = skip_ws_back(b, s)
        if prev and prev not in ('return', 'else', 'do', 'case') and jb >= 0 and (b[jb].isalnum() or b[jb] in '_*&'):
            continue        # 'Type name(' : a declaration
        if macro_decl_before(b, s):
            continue
        p = b.index('(', m.end() - 1)
        try:
            e = match(b, p)
        except ValueError:
            continue
        name = m.group(1)
        args = b[p + 1:e - 1]
        k = skip_ws(b, e)
        jb = skip_ws_back(b, s)
        stmt = k < len(b) and b[k] == ';' and (jb < 0 or b[jb] in ';{}:' and not b[jb - 1:jb + 1] == '::' or b[jb] == ')' or prev in ('else', 'do'))
        if stmt and jb >= 0 and b[jb] == ')' and not is_body_position(b, s):
            stmt = False     # e.g. a cast '(void)call();'
        if stmt:
            if re.search(r'[\w\]\)]\s*\(', args) and '__DP' not in args:
                log.append('%s:%d: dropped call with call arguments: %s' % (path, t.count('\n', 0, s) + 1, ' '.join(t[s:e].split())[:100]))
            body = is_body_position(b, s)
            t = replace_statement(t, b, s, k + 1, '', body)
            b = blank(t)
            changed = True
            continue
        c = CONSTS[name]
        if c == VOID:
            log.append('%s:%d: void call not a statement: %s' % (path, t.count('\n', 0, s) + 1, t[s:e][:80]))
            continue
        if re.search(r'[\w\]\)]\s*\(', args):
            log.append('%s:%d: dropped call with call arguments: %s' % (path, t.count('\n', 0, s) + 1, ' '.join(t[s:e].split())[:100]))
        t = t[:s] + c + t[e:]
        b = b[:s] + c + b[e:]
        changed = True
    return t, changed

def process(path):
    raw = open(path, 'rb').read()
    t = raw.decode('latin-1')
    t0 = t
    t, _ = replace_calls(t, path)
    t = re.sub(r'!\s*__DPT__', F, t)
    t = re.sub(r'!\s*__DPF__', T, t)
    t = re.sub(r'!\s*__DP[ZN]__', T, t)
    t = re.sub(r'!\s*__DP[QM]__', F, t)
    for _ in range(100000):
        t, ch = fold_once(t, path)
        if not ch:
            break
    for k, line in enumerate(t.split('\n')):
        if '__DP' in line:
            log.append('%s:%d: constant left: %s' % (path, k + 1, ' '.join(finalize(line).split())[:110]))
    t = finalize(t)
    if t != t0:
        open(path, 'wb').write(t.encode('latin-1'))
        return True
    return False

if __name__ == '__main__':
    args = sys.argv[1:]
    if args and args[0] == '--consts':
        for kv in args[1].split(','):
            k, v = kv.split('=')
            CONSTS[k] = {'T': T, 'F': F, 'Z': Z, 'N': N, 'Q': Q, 'M': M, 'VOID': VOID}[v]
        CALL = re.compile(r'\b(%s)\s*\(' % '|'.join(sorted(CONSTS, key=len, reverse=True)))
        args = args[2:]
    n = sum(process(f) for f in args)
    for l in log:
        print(l)
    print('changed files:', n, file=sys.stderr)
