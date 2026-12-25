#!/usr/bin/env python3
"""After mechanical deletions, report unchanged lines whose status
(code / comment-or-preprocessor) differs between HEAD and the working
tree: a deleted '/*' or '*/' turns live code into a comment or back.

usage: check_comment_shift.py file...   (paths relative to the repo)
"""
import difflib, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fold_debug as fd

bad = 0
for p in sys.argv[1:]:
    try:
        old = subprocess.run(['git', 'show', 'HEAD:' + p], capture_output=True, check=True).stdout.decode('latin-1')
    except subprocess.CalledProcessError:
        continue
    new = open(p, 'rb').read().decode('latin-1')
    ol, nl = old.split('\n'), new.split('\n')
    ob, nb = fd.blank(old).split('\n'), fd.blank(new).split('\n')
    if len(ob) != len(ol) or len(nb) != len(nl):
        print('%s: cannot map lines (blank() changed the line count)' % p)
        continue
    sm = difflib.SequenceMatcher(None, ol, nl, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            continue
        for k in range(i2 - i1):
            a, b = ob[i1 + k].strip(), nb[j1 + k].strip()
            if bool(a) != bool(b):
                bad += 1
                print('%s:%d: %s: %s' % (p, j1 + k + 1, 'code->comment' if a else 'comment->code', nl[j1 + k].strip()[:90]))
print('shifted lines:', bad, file=sys.stderr)
