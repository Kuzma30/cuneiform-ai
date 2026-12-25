"""Retype the CED API (hhh/ced.h) and its definitions: Handle ->
CED_page / CED_section / CED_para / CED_line / CED_char, by parameter
name and, for return values, by function name."""
import re, sys

PARA = 'CED_para'
PARAM = {'hedpage': 'CED_page', 'hedsection': 'CED_section',
         'hedparagraph': PARA, 'hedtable': PARA, 'hobject': PARA,
         'hedframe': PARA, 'hedrow': PARA, 'hedcell': PARA, 'hedcolumn': PARA,
         'hedline': 'CED_line', 'hedchar': 'CED_char'}
RET = [('Page', 'CED_page'), ('ReadFormattedEd', 'CED_page'),
       ('Section', 'CED_section'), ('Line', 'CED_line'), ('Char', 'CED_char'),
       ('Column', PARA), ('Paragraph', PARA), ('Frame', PARA), ('Table', PARA),
       ('Cell', PARA), ('Object', PARA)]

def ret_type(fn):
    for k, t in RET:
        if fn.endswith(k) or k + 'Row' in fn or ('Get' + k) in fn or ('Create' + k) in fn:
            return t
    sys.exit('no return type for ' + fn)

def fix_args(args, fn):
    def one(m):
        t = PARAM.get(m[2].lower())
        if not t:
            return m[0]
        return t + m[1] + m[2]
    return re.sub(r'\bHandle(\s+)(\w+)', one, args)

def fix_ret(ret, fn):
    return ret.replace('Handle', ret_type(fn)) if ret.strip() == 'Handle' else ret

hdr = sys.argv[1]
s = open(hdr, 'rb').read().decode('latin-1')
s = re.sub(r'DEC_FUN\(([^,]+),(\s*)(CED_\w+),(\s*)\((.*)\)\)',
           lambda m: 'DEC_FUN(%s,%s%s,%s(%s))' % (fix_ret(m[1], m[3]), m[2], m[3], m[4], fix_args(m[5], m[3])), s)
open(hdr, 'wb').write(s.encode('latin-1'))

for p in sys.argv[2:]:
    s = open(p, 'rb').read().decode('latin-1')
    s2 = re.sub(r'CED_FUNC\((\w[\w\s\*]*?)\)(\s*)(CED_\w+)(\s*)\(([^)]*)\)',
                lambda m: 'CED_FUNC(%s)%s%s%s(%s)' % (fix_ret(m[1], m[3]), m[2], m[3], m[4], fix_args(m[5], m[3])), s)
    if s2 != s:
        open(p, 'wb').write(s2.encode('latin-1'))
        print(p)
