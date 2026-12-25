"""Retype Handle declarations of CPAGE pages/blocks/types outside cpage,
by variable name."""
import re, glob, sys

PAGE = r'(?:hCPAGE|hCPage|hCpage|hcpage|HCPAGE|hPAGE|hPage|h_Page|pPage|myPage|g_hPage|hCurPage|hPageMatrix)'
BLOCK = r'(?:hBlock\w*|pBlock\w*|h_Pict|hVH|myHor|myVer|myBlock|hBlockZher|VerifyN|hPict\w*|hTable)'
TYPE = r'(?:HorType|VerType|BlockType|HoriType|VertType|Key)'
total = 0
for p in glob.glob('**/*.cpp', recursive=True) + glob.glob('**/*.h', recursive=True):
    if p.startswith('cpage/') or p == 'hhh/cpage.h':
        continue
    s = open(p, 'rb').read().decode('latin-1')
    o = s
    for names, t in ((PAGE, 'CPAGE_page'), (BLOCK, 'CPAGE_block'), (TYPE, 'CPAGE_type')):
        # a declaration: Handle NAME followed by = ; , ) [
        s, n = re.subn(r'\b(?:Handle|HANDLE)(\s*\*?\s*)(%s)(\s*[=;,)\[])' % names, t + r'\1\2\3', s)
        total += n
    if s != o:
        open(p, 'wb').write(s.encode('latin-1'))
        print(p)
print(total, file=sys.stderr)
