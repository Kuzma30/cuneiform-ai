#!/usr/bin/env python3
"""Remove extern "C" linkage specifications so every symbol gets C++ linkage.

Handles
  #ifdef __cplusplus / extern "C" { / #endif   ...   #ifdef __cplusplus / } / #endif
  extern "C" { ... }        (brace matched, braces in comments/strings ignored)
  extern "C" declaration;   -> declaration;
Mangled names carry parameter types, so after this the linker rejects calls
whose declaration disagrees with the definition (e.g. int vs long on LP64).

Usage: drop_extern_c.py file...
"""
import re, sys

OPEN_GUARD = re.compile(r'^[ \t]*#[ \t]*if(?:def[ \t]+__cplusplus|[ \t]+defined[ \t]*\(?[ \t]*__cplusplus[ \t]*\)?)[ \t]*(?://[^\n]*|/\*.*?\*/)?[ \t]*\n'
                        r'[ \t]*extern[ \t]+"C"[ \t]*\{?[ \t]*(?://[^\n]*)?\n'
                        r'(?:[ \t]*\{[ \t]*\n)?'
                        r'[ \t]*#[ \t]*endif[^\n]*\n', re.M)
CLOSE_GUARD = re.compile(r'^[ \t]*#[ \t]*if(?:def[ \t]+__cplusplus|[ \t]+defined[ \t]*\(?[ \t]*__cplusplus[ \t]*\)?)[^\n]*\n'
                         r'[ \t]*\}[ \t]*;?[ \t]*(?://[^\n]*|/\*.*?\*/)?[ \t]*\n'
                         r'[ \t]*#[ \t]*endif[^\n]*\n', re.M)
SKIP = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def code_mask(s):
    """Return s with comments/strings blanked (same length) for brace matching."""
    return SKIP.sub(lambda m: ''.join(c if c == '\n' else ' ' for c in m.group(0)), s)


def drop_blocks(s):
    while True:
        mask = code_mask(s)
        m = re.search(re.escape(MARK) + r'\s*\{', mask)
        if not m:
            return s
        depth, i = 1, m.end()
        while depth and i < len(mask):
            if mask[i] == '{':
                depth += 1
            elif mask[i] == '}':
                depth -= 1
            i += 1
        if depth:
            raise ValueError('unbalanced extern "C" block')
        close = i - 1
        s = s[:m.start()] + s[m.end():close] + s[close + 1:]


MARK = '@EXTERN_C@'


GUARD_IF = re.compile(r'^\s*#\s*if(?:def\s+__cplusplus|\s+defined\s*\(?\s*__cplusplus)')
PP_IF = re.compile(r'^\s*#\s*if')
PP_ELSE = re.compile(r'^\s*#\s*(else|elif)')
PP_ENDIF = re.compile(r'^\s*#\s*endif')
EXTC_OPEN = re.compile(r'^\s*extern\s+"C"\s*\{?\s*(//.*|/\*.*\*/)?\s*$')
LONE_BRACE = re.compile(r'^\s*\{\s*$')
LONE_CLOSE = re.compile(r'^\s*\}\s*;?\s*(//.*|/\*.*\*/)?\s*$')


BLANK = re.compile(r'^\s*((//.*)|(/\*.*\*/))?\s*$')


def drop_guarded(s):
    """Inside '#ifdef __cplusplus' regions drop 'extern "C" {' lines, and a lone
    '}' only when it is the only code line of its region (the matching closer)."""
    lines = s.split('\n')
    stack = []          # [is_cplusplus_region, [line indexes of code lines]]
    drop = set()
    pending_close = 0   # extern "C" openers removed and not yet closed
    for i, l in enumerate(lines):
        if PP_IF.match(l):
            stack.append([bool(GUARD_IF.match(l)), []])
            continue
        if PP_ELSE.match(l) or PP_ENDIF.match(l):
            if stack:
                region, code = stack[-1]
                if region and pending_close and len(code) == 1 and LONE_CLOSE.match(lines[code[0]]):
                    drop.add(code[0]); pending_close -= 1
                if PP_ENDIF.match(l):
                    stack.pop()
                else:
                    stack[-1] = [False, []]
            continue
        if stack and stack[-1][0]:
            if EXTC_OPEN.match(l):
                drop.add(i)
                if '{' not in l and i + 1 < len(lines) and LONE_BRACE.match(lines[i + 1]):
                    drop.add(i + 1)
                pending_close += 1
                continue
            if not BLANK.match(l) and (i - 1) not in drop:
                stack[-1][1].append(i)
    if pending_close:
        raise ValueError('extern "C" opener without a recognised closer')
    s = '\n'.join(l for i, l in enumerate(lines) if i not in drop)
    # now-empty guards
    return re.sub(r'^[ \t]*#[ \t]*if(?:def[ \t]+__cplusplus|[ \t]+defined[ \t]*\(?[ \t]*__cplusplus[ \t]*\)?)[^\n]*\n[ \t]*#[ \t]*endif[^\n]*\n', '', s, flags=re.M)


def convert(s):
    s = OPEN_GUARD.sub('', s)
    s = CLOSE_GUARD.sub('', s)
    s = drop_guarded(s)
    # protect the "C" literal from the comment/string mask
    s = re.sub(r'extern[ \t]+"C"(?!\+)', MARK, s)
    s = drop_blocks(s)
    # remaining single declarations in code -> plain extern
    mask = code_mask(s)
    out, last = [], 0
    for m in re.finditer(re.escape(MARK) + r'[ \t]*\n?[ \t]*', mask):
        out.append(s[last:m.start()]); out.append('extern ')
        last = m.end()
    out.append(s[last:])
    return ''.join(out).replace(MARK, 'extern "C"')   # those left are in comments


if __name__ == '__main__':
    for f in sys.argv[1:]:
        s = open(f, encoding='latin-1').read()
        try:
            n = convert(s)
        except ValueError as e:
            print('ERROR', f, e); continue
        if n != s:
            open(f, 'w', encoding='latin-1').write(n)
            print('changed', f)
