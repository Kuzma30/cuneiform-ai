#!/usr/bin/env python3
"""Delete C/C++ function definitions and prototypes whose name matches a
regex, across a tree. A definition is removed from the start of its
declaration line to the matching closing brace (strings, chars and
comments are skipped while counting braces), together with a directly
preceding block of '//' separator lines. Prototypes ('...name(...);') and
DEC_FUNC-style one-line declarations are removed too.
Files are handled as latin-1 bytes, newlines kept.

usage: drop_functions.py <root> <name-regex>
"""
import re, sys, os

def skip_ws_comments(s, i):
    return i

def match_brace(s, i):
    # s[i] == '{'
    depth = 0; n = len(s)
    while i < n:
        c = s[i]
        if c == '/' and s.startswith('//', i):
            i = s.find('\n', i); i = n if i < 0 else i
            continue
        if c == '/' and s.startswith('/*', i):
            j = s.find('*/', i + 2); i = n if j < 0 else j + 2
            continue
        if c in '"\'':
            q = c; i += 1
            while i < n and s[i] != q:
                i += 2 if s[i] == '\\' else 1
            i += 1; continue
        if c == '{': depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0: return i
        i += 1
    raise ValueError('unbalanced')

def process(path, name_re):
    s = open(path, 'rb').read().decode('latin-1')
    orig = s
    hdr = re.compile(r'^[^\n;{}#]*?\b(' + name_re + r')\s*\(', re.M)
    pos = 0; removed = []
    while True:
        m = hdr.search(s, pos)
        if not m: break
        start = m.start()
        # find end of parameter list
        depth = 0; i = m.end() - 1
        while i < len(s):
            if s[i] == '(': depth += 1
            elif s[i] == ')':
                depth -= 1
                if depth == 0: break
            i += 1
        j = i + 1
        while j < len(s) and s[j] in ' \t\r\n': j += 1
        if j < len(s) and s[j] == '{':
            end = match_brace(s, j) + 1
        elif j < len(s) and s[j] == ';':
            end = j + 1
        else:
            pos = m.end(); continue
        # also swallow ')' of DEC_FUNC(...) style: '...name,(args));'
        if end < len(s) and s[end] == '\n': end += 1
        # preceding '//' separator lines
        k = start
        while True:
            pl = s.rfind('\n', 0, k - 1) + 1 if k > 0 else 0
            line = s[pl:k]
            if k > 0 and re.fullmatch(r'[ \t]*//[/\s-]*\n', line):
                k = pl
            else:
                break
        removed.append(m.group(1))
        s = s[:k] + s[end:]
        pos = k
    # DEC_FUNC(ret, NAME, (args)); style
    s, n = re.subn(r'^[ \t]*\w*DEC_FUNC\s*\([^,]*,\s*(' + name_re + r')\s*,[^\n]*\n', '', s, flags=re.M)
    if s != orig:
        open(path, 'wb').write(s.encode('latin-1'))
        print(path, removed, n)

root, name_re = sys.argv[1], sys.argv[2]
for d, _, fs in os.walk(root):
    for f in fs:
        if f.endswith(('.cpp', '.h', '.c')):
            process(os.path.join(d, f), name_re)
