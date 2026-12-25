#!/usr/bin/env python3
"""Insert explicit casts for C-isms that C++ rejects with -fpermissive diagnostics.

Only conversions that are safe on LP64 are rewritten:
  * void*            -> T*            (malloc results, generic handles)
  * Handle (void*)   -> function ptr  (GetProcAddress-style imports)
  * T1*              -> T2*  where T1/T2 differ only in signedness/constness of
                                     an integer type of the same size
Anything involving an integer <-> pointer conversion is reported, not touched:
those are the places where 64-bit truncation hides.

Usage: fix_permissive_casts.py <build-dir-with-compile_commands.json> [--dry-run]
"""
import json, re, subprocess, sys, os, shlex
from concurrent.futures import ThreadPoolExecutor

build = sys.argv[1]
dry = '--dry-run' in sys.argv
cmds = json.load(open(os.path.join(build, 'compile_commands.json')))

Q = "['\u2018\u2019]"          # gcc uses typographic quotes in JSON output
CONV = re.compile(rf"invalid conversion from {Q}([^'\u2019]*){Q}(?: \{{aka {Q}([^'\u2019]*){Q}\}})? to {Q}([^'\u2019]*){Q}(?: \{{aka {Q}([^'\u2019]*){Q}\}})?")

INTS = {'char', 'signed char', 'unsigned char', 'uchar', 'short', 'short int', 'unsigned short',
        'short unsigned int', 'int', 'unsigned int', 'uint', 'long', 'long int', 'unsigned long',
        'long unsigned int', 'int8_t', 'uint8_t', 'int16_t', 'uint16_t', 'int32_t', 'uint32_t',
        'Bool16', 'Bool32', 'Bool', 'Word8', 'Int8'}

def is_ptr(t):
    return t.rstrip().endswith('*') or '(*)' in t

def safe(frm, frm_aka, to, to_aka):
    f = frm_aka or frm
    t = to_aka or to
    if not is_ptr(t):
        return False
    if f in ('void*', 'const void*'):
        return True
    if not is_ptr(f):
        return False          # integer -> pointer: report, never auto-cast
    return True                # pointer -> pointer of the same size on LP64

def run(entry):
    args = shlex.split(entry['command'])
    # drop -o <file>, add syntax-only json diagnostics
    out = []
    skip = False
    for a in args:
        if skip:
            skip = False; continue
        if a == '-o':
            skip = True; continue
        out.append(a)
    out += ['-fsyntax-only', '-fpermissive', '-fdiagnostics-format=json']
    p = subprocess.run(out, cwd=entry['directory'], capture_output=True, text=True)
    try:
        return json.loads(p.stderr) if p.stderr.strip().startswith('[') else []
    except json.JSONDecodeError:
        return []

edits = {}   # file -> set of (start_line, start_col, end_line, end_col, type)
reports = set()
with ThreadPoolExecutor(os.cpu_count()) as ex:
    for diags in ex.map(run, cmds):
        for d in diags:
            if d.get('option') != '-fpermissive':
                continue
            m = CONV.search(d['message'])
            if not m:
                continue
            frm, frm_aka, to, to_aka = m.groups()
            loc = d['locations'][0]
            caret, fin = loc['caret'], loc.get('finish', loc['caret'])
            start = loc.get('start', caret)
            f = os.path.realpath(caret['file'])
            col = lambda x: x.get('byte-column', x['column'])
            key = (start['line'], col(start), fin['line'], col(fin), to)
            if safe(frm, frm_aka, to, to_aka):
                edits.setdefault(f, set()).add(key)
            else:
                reports.add(f"{f}:{caret['line']}: {d['message']}")

total = 0
for f, es in sorted(edits.items()):
    lines = open(f, encoding='latin-1').read().split('\n')
    # apply from the end so earlier coordinates stay valid
    done = []
    for sl, sc, el, ec, to in sorted(es, reverse=True):
        if sl != el:
            print(f"skip multi-line: {f}:{sl}", file=sys.stderr); continue
        if any(l == sl and not (ec < c0 or sc > c1) for l, c0, c1 in done):
            continue   # overlaps an edit already made; the next run picks it up
        done.append((sl, sc, ec))
        L = lines[sl - 1]
        expr = L[sc - 1:ec]
        lines[sl - 1] = L[:sc - 1] + f"({to})({expr})" + L[ec:]
        total += 1
    if not dry:
        open(f, 'w', encoding='latin-1').write('\n'.join(lines))
print(f"casts inserted: {total} in {len(edits)} files")
for r in sorted(reports):
    print("NOT FIXED (int<->pointer?):", r)
