"""Retype the CPAGE API (hhh/cpage.h) and its definitions: Handle ->
CPAGE_page / CPAGE_block / CPAGE_type / CPAGE_backup, by parameter name
and, for return values, by function name."""
import re, sys

PARAM = {
    'page': 'CPAGE_page', 'hpage': 'CPAGE_page',
    'block': 'CPAGE_block', 'hpicture': 'CPAGE_block',
    'type': 'CPAGE_type', 'typein': 'CPAGE_type', 'typeout': 'CPAGE_type',
    'backup': 'CPAGE_backup', 'num': 'CPAGE_backup',
}
RET = [('BuckUpHandle', 'CPAGE_backup'), ('BackUp', 'CPAGE_backup'),
       ('Type', 'CPAGE_type'), ('Picture', 'CPAGE_block'),
       ('Block', 'CPAGE_block'), ('Page', 'CPAGE_page')]

def ret_type(fn):
    for k, t in RET:
        if k in fn:
            return t
    sys.exit('no return type for ' + fn)

def fix_args(args, fn):
    def one(m):
        t = PARAM.get(m.group(2).lower())
        if not t:
            sys.exit('unknown param %s in %s' % (m.group(2), fn))
        return t + m.group(1) + m.group(2)
    return re.sub(r'\bHandle(\s+)(\w+)', one, args)

def fix_ret(ret, fn):
    return ret.replace('Handle', ret_type(fn)) if ret.strip() == 'Handle' else ret

def rewrite(p, s):
    open(p, 'wb').write(s.encode('latin-1'))

hdr = sys.argv[1]
s = open(hdr, 'rb').read().decode('latin-1')
s = re.sub(r'DEC_FUN\(([^,]+),(\s*)(CPAGE_\w+),(\s*)\((.*)\)\)',
           lambda m: 'DEC_FUN(%s,%s%s,%s(%s))' % (fix_ret(m[1], m[3]), m[2], m[3], m[4], fix_args(m[5], m[3])), s)
s = re.sub(r'typedef uint32_t \(\*CPAGE_ExtConvert\)\([^;]*;',
           lambda m: fix_args(m[0], 'ExtConvert'), s)
rewrite(hdr, s)

for p in sys.argv[2:]:
    s = open(p, 'rb').read().decode('latin-1')
    s2 = re.sub(r'CPAGE_FUNC\((\w[\w\s\*]*?)\)(\s*)(CPAGE_\w+)(\s*)\(([^)]*)\)',
                lambda m: 'CPAGE_FUNC(%s)%s%s%s(%s)' % (fix_ret(m[1], m[3]), m[2], m[3], m[4], fix_args(m[5], m[3])), s)
    if s2 != s:
        rewrite(p, s2)
        print(p)
