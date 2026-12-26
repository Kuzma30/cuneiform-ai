#!/usr/bin/env python3
"""Every source file (C, C++, CMake, shell, Python) is UTF-8 without a
byte order mark and with LF line ends. Bytes the recognizer depends on are
written as \\xNN escapes in literals, never as raw bytes.
  tests/check_encoding.py [repository-dir]"""
import os, subprocess, sys

SOURCES = ('.c', '.cpp', '.cc', '.h', '.hpp', '.inl', '.sh', '.py', '.cmake', '.in')

def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..')
    files = subprocess.run(['git', '-C', root, 'ls-files'], capture_output=True, text=True,
                           check=True).stdout.split('\n')
    bad = 0
    for name in files:
        if not (name.lower().endswith(SOURCES) or os.path.basename(name) == 'CMakeLists.txt'):
            continue
        path = os.path.join(root, name)
        if not os.path.isfile(path):
            continue
        data = open(path, 'rb').read()
        problem = None
        if data.startswith(b'\xef\xbb\xbf'):
            problem = 'byte order mark'
        elif b'\r\n' in data:
            problem = 'CR LF line ends'
        else:
            try:
                data.decode('utf-8')
            except UnicodeDecodeError as e:
                line = data.count(b'\n', 0, e.start) + 1
                problem = 'not UTF-8 (line %d)' % line
        if problem:
            print('%s: %s' % (name, problem))
            bad += 1
    print('encoding: %s' % ('ok' if not bad else '%d files differ' % bad))
    return 1 if bad else 0

sys.exit(main())
