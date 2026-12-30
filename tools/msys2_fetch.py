#!/usr/bin/env python3
"""Fetches Windows builds of libraries from MSYS2's ucrt64 repository.

    msys2_fetch.py ucrt64.db SYSROOT PACKAGE...

ucrt64.db is the repository's database (https://repo.msys2.org/mingw/ucrt64/ucrt64.db);
the packages named and those they depend on are downloaded beside it and
unpacked into SYSROOT (which then holds ucrt64/{bin,include,lib}). The GCC
runtime packages are left out: llvm-mingw has its own. Needs the zstandard
module (pip install zstandard).
"""
import sys,io,tarfile,os,re,urllib.request,zstandard
db,out=sys.argv[1],sys.argv[2]; want=sys.argv[3:]
base='https://repo.msys2.org/mingw/ucrt64/'
def zread(b):
    r=zstandard.ZstdDecompressor().stream_reader(io.BytesIO(b)); chunks=[]
    while True:
        c=r.read(1<<20)
        if not c: break
        chunks.append(c)
    return b''.join(chunks)
t=tarfile.open(fileobj=io.BytesIO(zread(open(db,'rb').read())))
pk={}; prov={}
for m in t.getmembers():
    if not m.name.endswith('/desc'): continue
    d=t.extractfile(m).read().decode(); f={}
    for blk in d.strip().split('\n\n'):
        ls=blk.split('\n'); f[ls[0].strip('%')]=ls[1:]
    n=f['NAME'][0]; pk[n]=f
    for p in f.get('PROVIDES',[]): prov[re.split('[<>=]',p)[0]]=n
def name(dep):
    d=re.split('[<>=]',dep)[0]
    return d if d in pk else prov.get(d)
todo=list(want); seen=[]
skip={'mingw-w64-ucrt-x86_64-gcc-libs','mingw-w64-ucrt-x86_64-libwinpthread','mingw-w64-ucrt-x86_64-libwinpthread-git','mingw-w64-ucrt-x86_64-crt-git'}
while todo:
    n=name(todo.pop(0))
    if not n or n in seen or n in skip: continue
    seen.append(n); todo+=pk[n].get('DEPENDS',[])
os.makedirs(out,exist_ok=True)
for n in seen:
    fn=pk[n]['FILENAME'][0]; local=os.path.join(os.path.dirname(db),fn)
    if not os.path.exists(local): urllib.request.urlretrieve(base+fn,local)
    tf=tarfile.open(fileobj=io.BytesIO(zread(open(local,'rb').read())))
    for m in tf.getmembers():
        if m.name.startswith('ucrt64/') and (m.isfile() or m.isdir()) and '..' not in m.name:
            tf.extract(m,out)
    print(n,pk[n]['VERSION'][0])
