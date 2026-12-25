#!/usr/bin/env python3
"""Rename C identifiers that are reserved words in C++ (new, class, or, ...).

Only code tokens are touched: comments, string and character literals and
#include lines are left alone. Each keyword KW becomes KW_ .

Usage: rename_cxx_keywords.py [--dry-run] file...
Files are read/written as latin-1 so CP1251 comments survive byte for byte.
"""
import re, sys

KEYWORDS = {'new', 'delete', 'class', 'template', 'typename', 'this', 'try', 'catch', 'throw',
            'operator', 'private', 'protected', 'public', 'friend', 'virtual', 'namespace',
            'using', 'explicit', 'mutable', 'export', 'bool',
            'and', 'and_eq', 'bitand', 'bitor', 'compl', 'not', 'not_eq', 'or', 'or_eq',
            'xor', 'xor_eq', 'nullptr', 'constexpr', 'decltype', 'noexcept', 'thread_local',
            'static_assert', 'alignof', 'alignas', 'char16_t', 'char32_t', 'concept', 'requires'}

TOKEN = re.compile(r'''
    (?P<comment>/\*.*?\*/|//[^\n]*)
  | (?P<string>"(?:\\.|[^"\\\n])*")
  | (?P<char>'(?:\\.|[^'\\\n])*')
  | (?P<include>^[ \t]*\#[ \t]*include[^\n]*)
  | (?P<ident>[A-Za-z_]\w*)
''', re.S | re.X | re.M)


def rename(text, found):
    def sub(m):
        w = m.group('ident')
        if w and w in KEYWORDS:
            found[w] = found.get(w, 0) + 1
            return w + '_'
        return m.group(0)
    return TOKEN.sub(sub, text)


if __name__ == '__main__':
    dry = '--dry-run' in sys.argv
    for f in [a for a in sys.argv[1:] if a != '--dry-run']:
        s = open(f, encoding='latin-1').read()
        found = {}
        out = rename(s, found)
        if found:
            print(f, found)
            if not dry:
                open(f, 'w', encoding='latin-1').write(out)
