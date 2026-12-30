#!/usr/bin/env python3
"""Packs the Windows build of the console program into a zip that runs as it is.

    win_package.py BUILD_DIR OUT.zip --dll-dir DIR [--dll-dir DIR ...] [--objdump PATH]

BUILD_DIR is a cross build (cuneiform.exe and the recognizer's DLLs); each
--dll-dir is searched for the DLLs those need (the toolchain's, those of the
image libraries); the ones Windows has (KERNEL32.dll, the UCRT's api-ms-win-*)
are left out. The zip holds cuneiform/cuneiform.exe, the DLLs beside it,
cuneiform/datafiles (the recognizer's data and word lists) and readme.txt.
"""
import argparse, os, re, subprocess, sys, zipfile

SRC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def imports(objdump, path):
    out = subprocess.run([objdump, '-p', path], capture_output=True, text=True, check=True).stdout
    return re.findall(r'DLL Name:\s*(\S+)', out)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('build'); ap.add_argument('zip')
    ap.add_argument('--dll-dir', action='append', default=[])
    ap.add_argument('--objdump', default='llvm-objdump')
    a = ap.parse_args()
    dirs = [a.build] + a.dll_dir
    def find(name):
        for d in dirs:
            for f in os.listdir(d):
                if f.lower() == name.lower():
                    return os.path.join(d, f)
        return None
    exe = os.path.join(a.build, 'cuneiform.exe')
    need, todo, system = {}, [exe], set()
    while todo:
        for dll in imports(a.objdump, todo.pop()):
            key = dll.lower()
            if key in need or key in system:
                continue
            p = find(dll)
            if p is None:
                system.add(key)  # Windows' own
                continue
            need[key] = p
            todo.append(p)
    data = os.path.join(SRC, 'datafiles')
    with zipfile.ZipFile(a.zip, 'w', zipfile.ZIP_DEFLATED) as z:
        z.write(exe, 'cuneiform/cuneiform.exe')
        for p in sorted(need.values()):
            z.write(p, 'cuneiform/' + os.path.basename(p))
        for root, _, files in os.walk(data):
            for f in sorted(files):
                if f == 'CMakeLists.txt':
                    continue
                p = os.path.join(root, f)
                z.write(p, 'cuneiform/datafiles/' + os.path.relpath(p, data).replace(os.sep, '/'))
        z.write(os.path.join(SRC, 'readme.txt'), 'cuneiform/readme.txt')
    print(f'{a.zip}: cuneiform.exe, {len(need)} DLLs; from Windows: {", ".join(sorted(system))}')

if __name__ == '__main__':
    sys.exit(main())
