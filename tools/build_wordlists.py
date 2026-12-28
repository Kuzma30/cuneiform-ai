#!/usr/bin/env python3
"""Build cuneiform's word lists (datafiles/words/*.dawg) from Hunspell dictionaries.

The recognizer's own dictionaries (rec7*.dat) are small and no tool to build
them is left. A word list adds the words of a Hunspell dictionary: every form
of every word (the affixes expanded), in the recognizer's codes for the
language, folded to lower case, stored as a minimal automaton (DAWG) that
rling searches next to the old dictionary (rling/sources/c/spelxdic.cpp).

    tools/build_wordlists.py DICTIONARIES_DIR OUT_DIR [lang ...]

DICTIONARIES_DIR is a checkout of https://github.com/LibreOffice/dictionaries.

File format (little endian):
    "CFWORDS1"           8 bytes
    uint32 edge count    edges[0] is unused, a list index 0 means "no list"
    uint32 root          index of the root's first edge: the words
    uint32 names         the same for the names (roots with a capital letter:
                         a word read with one capital and small letters only)
    uchar  fold[256]     a code to its lower case code, 0 for no letter
    uchar  base[256]     a letter to the letter it is with no diacritic (ł: l,
                         й: и, é: e), 0 for none
    uint32 edges[]       bits 0-7 letter, bit 8 a word ends here,
                         bit 9 last edge of its list, bits 10-31 the list
                         of the next letters (0: none)
Each list is sorted by letter.
"""

import codecs
import itertools
import os
import re
import struct
import sys
import time
import unicodedata
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
CODETABLES = os.path.join(HERE, '..', 'cuneiform_src', 'Kern', 'rout', 'src', 'codetables.cpp')

# cuneiform suffix (rling's lang_suff, "eng" for English), Hunspell
# dictionaries, recognizer code table, Windows code page, license files.
LANGUAGES = {
    'eng': (['en/en_US', 'en/en_GB'], 'ansi_euro', 'cp1252', ['en/README_en_US.txt', 'en/README_en_GB.txt']),
    'grm': (['de/de_DE_frami'], 'ansi_euro', 'cp1252', ['de/README_de_DE_frami.txt']),
    'frn': (['fr_FR/dictionaries/fr'], 'ansi_euro', 'cp1252', ['fr_FR/dictionaries/README_dict_fr.txt']),
    'rus': (['ru_RU/ru_RU'], 'ansi_cyr', 'cp1251', ['ru_RU/README_ru_RU.txt']),
    'swe': (['sv_SE/dictionaries/sv_SE'], 'ansi_euro', 'cp1252', ['sv_SE/LICENSE_sv_SE.txt']),
    'spa': (['es/es_ES'], 'ansi_euro', 'cp1252', ['es/README_hunspell_es.txt', 'es/LICENSE.md']),
    'ita': (['it_IT/it_IT'], 'ansi_euro', 'cp1252', ['it_IT/README_it_IT.txt']),
    'ukr': (['uk_UA/uk_UA'], 'ansi_cyr', 'cp1251', ['uk_UA/README_uk_UA.txt']),
    'ser': (['sr/sr'], 'ansi_cyr', 'cp1251', ['sr/README.txt']),
    'cro': (['hr_HR/hr_HR'], 'ansi_cen', 'cp1250', ['hr_HR/README_hr_HR.txt']),
    'pol': (['pl_PL/pl_PL'], 'ansi_cen', 'cp1250', ['pl_PL/README_en.txt']),
    'dan': (['da_DK/da_DK'], 'ansi_euro', 'cp1252', ['da_DK/README_da_DK.txt']),
    'por': (['pt_PT/pt_PT', 'pt_BR/pt_BR'], 'ansi_euro', 'cp1252', ['pt_PT/README_pt_PT.txt', 'pt_BR/README_en.txt']),
    'dut': (['nl_NL/nl_NL'], 'ansi_euro', 'cp1252', ['nl_NL/README.md', 'nl_NL/LICENSE.txt']),
    'cze': (['cs_CZ/cs_CZ'], 'ansi_cen', 'cp1250', ['cs_CZ/README_en.txt']),
    'rom': (['ro/ro_RO'], 'ansi_cen', 'cp1250', ['ro/README_EN.txt']),
    'hun': (['hu_HU/hu_HU'], 'ansi_cen', 'cp1250', ['hu_HU/README_hu_HU.txt']),
    'bul': (['bg_BG/bg_BG'], 'ansi_cyr', 'cp1251', ['bg_BG/COPYING']),
    'slo': (['sl_SI/sl_SI'], 'ansi_cen', 'cp1250', ['sl_SI/README_sl_SI.txt']),
    'lat': (['lv_LV/lv_LV'], 'ansi_baltic', 'cp1257', ['lv_LV/README_lv_LV.txt', 'lv_LV/license.txt']),
    'lit': (['lt_LT/lt'], 'ansi_baltic', 'cp1257', ['lt_LT/README', 'lt_LT/COPYING']),
    'est': (['et_EE/et_EE'], 'ansi_baltic', 'cp1257', ['et_EE/README_et_EE.txt']),
    'tur': (['tr_TR/tr_TR'], 'ansi_turkish', 'cp1254', ['tr_TR/README.txt', 'tr_TR/LICENSE']),
}

MAX_WORD = 31           # rling's MAX_WORD_SIZE is 32
MAX_FORMS = 20000000    # words of one language at most
PER_ROOT = 2000         # forms of one root at most
PER_ROOT_LANG = {'hun': 200}   # Hungarian: thousands for each root


# --- the recognizer's codes ---------------------------------------------

def code_tables():
    src = open(CODETABLES, encoding='latin-1').read()
    tables = {}
    for name in ('ansi_euro', 'ansi_cyr', 'ansi_cen', 'ansi_baltic', 'ansi_turkish'):
        m = re.search(r'static uchar ' + name + r'\[257\]=\{(.*?)\};', src, re.S)
        body = re.sub(r'/\*.*?\*/', '', m.group(1))
        tables[name] = [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', body)][:256]
    return tables


def encoder(table, codepage, lang):
    """A character to the recognizer's code, and the fold table."""
    to_code = {}
    for code in range(32, 256):
        try:
            ch = bytes([table[code]]).decode(codepage)
        except UnicodeDecodeError:
            continue
        if ch not in to_code or code == table[code]:
            to_code[ch] = code
    if lang == 'rom':   # the recognizer's s and t with cedilla stand for the comma below
        for comma, cedilla in (('ș', 'ş'), ('ț', 'ţ'), ('Ș', 'Ş'), ('Ț', 'Ţ')):
            if cedilla in to_code:
                to_code[comma] = to_code[cedilla]
    for ch in '’ʼ‘':
        to_code[ch] = ord("'")
    fold = [0] * 256
    for ch, code in to_code.items():
        if ch.isalpha():
            low = lower(ch, lang)
            fold[code] = to_code.get(low, code)
    fold[ord("'")] = ord("'")
    base = [0] * 256
    for ch, code in to_code.items():
        if not ch.isalpha():
            continue
        b = BASE.get(ch) or unicodedata.normalize('NFD', ch)[0]
        if b != ch and b in to_code:
            base[code] = to_code[b]
    return to_code, bytes(fold), bytes(base)


# letters with no decomposition that are read for another
BASE = {'ł': 'l', 'Ł': 'L', 'đ': 'd', 'Đ': 'D', 'ø': 'o', 'Ø': 'O', 'ı': 'i',
        'є': 'е', 'Є': 'Е', 'ґ': 'г', 'Ґ': 'Г', 'ђ': 'ћ', 'Ђ': 'Ћ'}


def lower(word, lang):
    if lang == 'tur':
        word = word.replace('I', 'ı').replace('İ', 'i')
    return word.lower()


# --- Hunspell --------------------------------------------------------------

class Affix:
    __slots__ = ('strip', 'add', 'cond', 'cont', 'cross', 'prefix')


def parse_condition(cond):
    """A Hunspell condition to a list of (negated, letters or None for any)."""
    out = []
    i = 0
    while i < len(cond):
        c = cond[i]
        if c == '[':
            j = cond.index(']', i)
            body = cond[i + 1:j]
            neg = body.startswith('^')
            out.append((neg, frozenset(body[1:] if neg else body)))
            i = j + 1
        elif c == '.':
            out.append((False, None))
            i += 1
        else:
            out.append((False, frozenset(c)))
            i += 1
    return out


def element_matches(el, ch):
    neg, chars = el
    if chars is None:
        return True
    return (ch in chars) != neg


class Hunspell:
    def __init__(self, base):
        aff = base + '.aff'
        enc = 'ISO8859-1'
        with open(aff, 'rb') as f:
            for line in f:
                if line.startswith(b'SET '):
                    enc = line.split()[1].decode()
                    break
        self.enc = codecs.lookup(enc.replace('microsoft-', '')).name
        self.flagtype = 'char'
        self.af = []
        self.needaffix = self.onlyincompound = self.forbidden = self.circumfix = None
        self.affixes = {}       # flag -> list of Affix
        self.parse_aff(aff)
        self.base = base

    def text(self, s):
        """A field read as Latin-1 to the dictionary's encoding."""
        return s if self.enc == 'iso8859-1' else s.encode('latin-1').decode(self.enc, 'replace')

    def flags(self, s):
        if not s:
            return ()
        if self.af and s.isdigit():
            return self.af[int(s) - 1]
        return self.split_flags(s)

    def split_flags(self, s):
        if self.flagtype == 'long':
            return tuple(s[i:i + 2] for i in range(0, len(s) - 1, 2))
        if self.flagtype == 'num':
            return tuple(x for x in s.split(',') if x)
        if self.flagtype == 'utf8':
            return tuple(self.text(s))
        return tuple(s)

    def parse_aff(self, aff):
        # Flags are bytes unless FLAG UTF-8 (Hungarian's are not UTF-8 in a
        # UTF-8 file), so the file is read as Latin-1 and the text fields
        # decoded; lines end at \n only (not at Latin-1 NEL).
        lines = open(aff, encoding='latin-1').read().split('\n')
        af_header = False
        for line in lines:
            parts = re.split(r'[ \t\r]+', line.strip(' \t\r'))
            if not parts or parts[0].startswith('#'):
                continue
            key = parts[0]
            if key == 'FLAG' and len(parts) > 1:
                self.flagtype = {'long': 'long', 'num': 'num', 'UTF-8': 'utf8'}.get(parts[1], 'char')
            elif key == 'AF':
                if not af_header:
                    af_header = True        # AF n, then n lines AF flags
                else:
                    self.af.append(self.split_flags(parts[1] if len(parts) > 1 else ''))
            elif key == 'NEEDAFFIX' and len(parts) > 1:
                self.needaffix = parts[1]
            elif key == 'ONLYINCOMPOUND' and len(parts) > 1:
                self.onlyincompound = parts[1]
            elif key == 'FORBIDDENWORD' and len(parts) > 1:
                self.forbidden = parts[1]
            elif key == 'CIRCUMFIX' and len(parts) > 1:
                self.circumfix = parts[1]
            elif key in ('PFX', 'SFX') and len(parts) >= 4:
                flag = parts[1]
                if parts[2] in ('Y', 'N') and parts[3].isdigit() and flag not in self.affixes:
                    self.affixes.setdefault(flag, [])
                    self._cross = parts[2] == 'Y'
                    continue
                a = Affix()
                a.prefix = key == 'PFX'
                a.strip = '' if parts[2] == '0' else self.text(parts[2])
                add = parts[3]
                if '/' in add:
                    add, cont = add.split('/', 1)
                    a.cont = frozenset(self.flags(cont))
                else:
                    a.cont = frozenset()
                a.add = '' if add == '0' else self.text(add)
                cond = self.text(parts[4]) if len(parts) > 4 else '.'
                a.cond = parse_condition(cond)
                a.cross = self._cross
                self.affixes.setdefault(flag, []).append(a)
        # suffixes by the last letter their condition needs, prefixes by the first
        self.index = {}
        for flag, entries in self.affixes.items():
            byend = {}
            anyend = []
            for a in entries:
                el = (a.cond[-1] if not a.prefix else a.cond[0]) if a.cond else (False, None)
                if el[1] is None or el[0]:
                    anyend.append(a)
                else:
                    for ch in el[1]:
                        byend.setdefault(ch, []).append(a)
            self.index[flag] = (byend, anyend)

    def candidates(self, flag, word, prefix):
        idx = self.index.get(flag)
        if not idx or not word:
            return ()
        byend, anyend = idx
        ch = word[0] if prefix else word[-1]
        return byend.get(ch, ()) + anyend if ch in byend else anyend

    @staticmethod
    def applies(a, word):
        n = len(a.cond)
        if a.prefix:
            if not word.startswith(a.strip) or len(word) < n:
                return False
            return all(element_matches(a.cond[i], word[i]) for i in range(n))
        if not word.endswith(a.strip) or len(word) < n:
            return False
        off = len(word) - n
        return all(element_matches(a.cond[i], word[off + i]) for i in range(n))

    @staticmethod
    def apply(a, word):
        if a.prefix:
            return a.add + word[len(a.strip):]
        return (word[:len(word) - len(a.strip)] if a.strip else word) + a.add

    def roots(self):
        with open(self.base + '.dic', encoding='latin-1', newline='\n') as f:
            first = True
            for line in f:
                line = line.rstrip('\n\r')
                if first:
                    first = False
                    if line.strip().isdigit():
                        continue
                if not line or line[0] in '#\t':
                    continue
                entry = re.split(r'[\t ]', line, 1)[0]
                # a slash escaped with a backslash is part of the word
                m = re.match(r'((?:[^/\\]|\\.)+)(?:/(.*))?$', entry)
                if not m:
                    continue
                word = self.text(m.group(1).replace('\\/', '/'))
                yield word, frozenset(self.flags(m.group(2) or ''))

    def forms(self, word, flags):
        """Every form of a root, the simple ones first: the root, one affix,
        a prefix and a suffix, two suffixes."""
        bad = {self.forbidden, self.onlyincompound}
        if flags & bad:
            return
        need = self.needaffix
        circ = self.circumfix

        def circumfix(a):
            return circ is not None and circ in a.cont

        if need not in flags:
            yield word
        suffixed = []   # (form, continuation flags, cross, circumfix)
        for flag in flags:
            for a in self.candidates(flag, word, False):
                if a.prefix or a.cont & bad or not self.applies(a, word):
                    continue
                form = self.apply(a, word)
                c = circumfix(a)
                if need not in a.cont and not c:
                    yield form
                suffixed.append((form, a.cont, a.cross, c))
        prefixes = []
        for flag in flags:
            for a in self.candidates(flag, word, True):
                if not a.prefix or a.cont & bad or not self.applies(a, word):
                    continue
                prefixes.append(a)
                if need not in a.cont and not circumfix(a):
                    yield self.apply(a, word)
        for a in prefixes:
            if a.cross:
                for form, cont, cross, c in suffixed:
                    if cross and circumfix(a) == c and self.applies(a, form):
                        yield self.apply(a, form)
        for form, cont, cross, c in suffixed:
            for flag in cont:
                for b in self.candidates(flag, form, False):
                    if b.prefix or b.cont & bad or not self.applies(b, form):
                        continue
                    c2 = c or circumfix(b)
                    if need not in b.cont and not c2:
                        yield self.apply(b, form)
                for b in self.candidates(flag, form, True):
                    if b.prefix and not (b.cont & bad) and circumfix(b) == c and self.applies(b, form):
                        yield self.apply(b, form)


# --- automaton --------------------------------------------------------------

class Dawg:
    """Daciuk's incremental construction of a minimal automaton from sorted
    words; finish() ends one and gives its root, the next shares its nodes."""

    def __init__(self):
        self.register = {}
        self.nodes = [None]     # node id -> (final, edges tuple)
        self.stack = [[False, []]]   # the unfinished nodes of the last word
        self.prev = b''
        self.roots = []

    def freeze(self, node):
        key = (node[0], tuple(node[1]))
        nid = self.register.get(key)
        if nid is None:
            nid = len(self.nodes)
            self.nodes.append(key)
            self.register[key] = nid
        return nid

    def add(self, word):
        common = 0
        while common < len(word) and common < len(self.prev) and word[common] == self.prev[common]:
            common += 1
        self.shrink(common)
        for ch in word[common:]:
            self.stack.append([False, []])
            self.stack[-2][1].append([ch, None])
        self.stack[-1][0] = True
        self.prev = word

    def shrink(self, depth):
        while len(self.stack) - 1 > depth:
            node = self.stack.pop()
            nid = self.freeze((node[0], [tuple(e) for e in node[1]]))
            self.stack[-1][1][-1][1] = nid

    def finish(self):
        self.shrink(0)
        root = self.stack[0]
        self.roots.append(self.freeze((root[0], [tuple(e) for e in root[1]])))
        self.stack = [[False, []]]
        self.prev = b''

    def serialize(self, fold):
        # lay out each node's edge list; edge flag "final" belongs to the target node
        first = {0: 0}
        edges = [0]
        order = []
        seen = set()
        todo = list(reversed(self.roots))
        while todo:
            nid = todo.pop()
            if nid in seen or not self.nodes[nid][1]:
                continue
            seen.add(nid)
            order.append(nid)
            for ch, child in self.nodes[nid][1]:
                if self.nodes[child][1]:
                    todo.append(child)
        for nid in order:
            first[nid] = len(edges)
            edges.extend([0] * len(self.nodes[nid][1]))
        if len(edges) >= 1 << 22:
            raise SystemExit('word list too large: %d edges' % len(edges))
        for nid in order:
            lst = self.nodes[nid][1]
            for i, (ch, child) in enumerate(lst):
                final, kids = self.nodes[child]
                v = ch | (0x100 if final else 0) | (0x200 if i == len(lst) - 1 else 0)
                if kids:
                    v |= first[child] << 10
                edges[first[nid] + i] = v
        out = b'CFWORDS1' + struct.pack('<III', len(edges), *(first.get(r, 0) for r in self.roots)) + fold
        out += struct.pack('<%dI' % len(edges), *edges)
        return out


# --- one language -----------------------------------------------------------

def build(job):
    lang, src, out = job
    bases, table, codepage, licenses = LANGUAGES[lang]
    t0 = time.time()
    to_code, fold, plain = encoder(code_tables()[table], codepage, lang)
    words, names = set(), set()
    roots = 0
    per_root = PER_ROOT_LANG.get(lang, PER_ROOT)
    for base in bases:
        h = Hunspell(os.path.join(src, base))
        for root, flags in h.roots():
            roots += 1
            name = root[:1] != lower(root[:1], lang)
            into = names if name else words
            for form in itertools.islice(h.forms(root, flags), per_root):
                w = encode(form, to_code, fold, lang)
                if w:
                    into.add(w)
    if lang == 'grm':   # German nouns have capitals: words, not names
        words |= names
        names = set()
    names -= words
    if len(words) > MAX_FORMS:      # keep the short ones
        words = set(sorted(words, key=lambda w: (len(w), w))[:MAX_FORMS])
    d = Dawg()
    for group in (words, names):
        for w in sorted(group):
            d.add(w)
        d.finish()
    data = d.serialize(fold + plain)
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, 'words%s.dawg' % lang), 'wb') as f:
        f.write(data)
    lic = os.path.join(out, 'licenses')
    os.makedirs(lic, exist_ok=True)
    with open(os.path.join(lic, lang + '.txt'), 'w', encoding='utf-8') as f:
        f.write('Word list words%s.dawg: built by tools/build_wordlists.py from the Hunspell\n'
                'dictionaries %s of https://github.com/LibreOffice/dictionaries.\n'
                'Their license and authors follow.\n' % (lang, ', '.join(b + '.dic/.aff' for b in bases)))
        for name in licenses:
            path = os.path.join(src, name)
            f.write('\n===== %s =====\n\n' % name)
            raw = open(path, 'rb').read()
            for e in ('utf-8', 'cp1252'):
                try:
                    f.write(raw.decode(e))
                    break
                except UnicodeDecodeError:
                    pass
    return '%s: %d roots, %d words, %d names, %d KiB, %.0f s' % (lang, roots, len(words), len(names), len(data) // 1024, time.time() - t0)


def encode(form, to_code, fold, lang):
    form = unicodedata.normalize('NFC', form)
    if len(form) < 2 or len(form) > MAX_WORD or not any(c.isalpha() for c in form):
        return None
    out = bytearray()
    for ch in form:
        code = to_code.get(ch)
        if code is None:
            return None
        f = fold[code]
        if not f and code != ord("'"):
            return None     # digits, dots, hyphens: not a word of letters
        out.append(f or code)
    if out[0] == ord("'") or out[-1] == ord("'"):
        return None
    return bytes(out)


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(2)
    src, out = sys.argv[1], sys.argv[2]
    langs = sys.argv[3:] or list(LANGUAGES)
    with Pool(min(len(langs), os.cpu_count() or 1)) as pool:
        for line in pool.imap_unordered(build, [(l, src, out) for l in langs]):
            print(line, flush=True)


if __name__ == '__main__':
    main()
