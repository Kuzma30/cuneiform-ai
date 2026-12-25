"""Shared text helpers for the C/C++ source rewriting tools: offsets are
kept stable by blanking comments, literals and preprocessor lines."""
import re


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
    """Split on commas outside brackets; returns (piece, offset) pairs.
    Angle brackets count only in the declarator part (templates), not in
    an initializer, where they are comparisons or '->'."""
    out, depth, angle, last, init = [], 0, 0, 0, False
    i = 0
    while i < len(s):
        c = s[i]
        if c == '-' and s[i + 1:i + 2] == '>':
            i += 2
            continue
        if c in '({[':
            depth += 1
        elif c in ')}]':
            depth -= 1
        elif c == '<' and not init:
            angle += 1
        elif c == '>' and not init and angle:
            angle -= 1
        elif c == '=' and depth == 0 and angle == 0:
            init = True
        elif c == ',' and depth == 0 and angle == 0:
            out.append((s[last:i], last))
            last = i + 1
            init = False
        i += 1
    out.append((s[last:], last))
    return out

def declared_name(piece):
    """Name declared by a declarator (text before '=' / '[' / ':')."""
    head = re.split(r'[=\[:]', piece, 1)[0]
    if '(' in head:
        return None
    ids = re.findall(r'[A-Za-z_]\w*', head)
    return ids[-1] if ids else None
