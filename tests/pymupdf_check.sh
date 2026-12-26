#!/bin/sh
# The PyMuPDF decoder (--pdf-decoder pymupdf / auto) against Cuneiform's own
# PDF reader: the scanned test PDFs must give the same text; the page of
# xrefstream.pdf that has only text, which the reader skips, is read; an
# encrypted file without a user password opens with auto. Skipped when
# PyMuPDF is missing ($CF_PYTHON, else python3).
#   tests/pymupdf_check.sh <build-dir> <out-dir>
set -u
src=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "$1" && pwd); out=$2
mkdir -p "$out"
export CF_DATADIR="$src/datafiles"
py=${CF_PYTHON:-python3}
if ! "$py" -c "import pymupdf" 2>/dev/null && ! "$py" -c "import fitz" 2>/dev/null; then
  echo "pymupdf skipped (no PyMuPDF for $py)"
  exit 0
fi
fail=0
check() {	# name, condition result
  if [ "$2" = 0 ]; then echo "pymupdf $1 ok"; else echo "pymupdf $1 DIFF"; fail=1; fi
}
for f in g3 jbig2 jpx rebuild scan; do
  "$build/cuneiform" -o "$out/$f.builtin.txt" "$src/tests/data/inputs/$f.pdf" >/dev/null 2>&1
  "$build/cuneiform" --pdf-decoder pymupdf -o "$out/$f.pymupdf.txt" "$src/tests/data/inputs/$f.pdf" \
    > "$out/$f.pymupdf.log" 2>&1
  cmp -s "$out/$f.builtin.txt" "$out/$f.pymupdf.txt"; check "$f" $?
done
# xrefstream.pdf: a scan turned by /Rotate, then a page of text only
"$build/cuneiform" --pdf-decoder auto -o "$out/xref.auto.txt" "$src/tests/data/inputs/xrefstream.pdf" \
  > "$out/xref.auto.log" 2>&1
grep -q "A page of text only" "$out/xref.auto.txt"; check "text-page" $?
"$build/cuneiform" -p 1 -o "$out/xref.builtin.txt" "$src/tests/data/inputs/xrefstream.pdf" >/dev/null 2>&1
"$build/cuneiform" -p 1 --pdf-decoder pymupdf -o "$out/xref.pymupdf.txt" "$src/tests/data/inputs/xrefstream.pdf" \
  >/dev/null 2>&1
cmp -s "$out/xref.builtin.txt" "$out/xref.pymupdf.txt"; check "rotated" $?
# encrypted with an owner password only
"$py" -c "
import sys
try:
    import pymupdf
except ImportError:
    import fitz as pymupdf
d = pymupdf.open(sys.argv[1])
d.save(sys.argv[2], encryption=pymupdf.PDF_ENCRYPT_AES_256, owner_pw='owner', user_pw='')
d.save(sys.argv[3], encryption=pymupdf.PDF_ENCRYPT_AES_256, owner_pw='owner', user_pw='user')
" "$src/tests/data/inputs/scan.pdf" "$out/encrypted.pdf" "$out/password.pdf"
"$build/cuneiform" --pdf-decoder auto -o "$out/encrypted.txt" "$out/encrypted.pdf" >/dev/null 2>&1
cmp -s "$out/scan.builtin.txt" "$out/encrypted.txt"; check "encrypted" $?
"$build/cuneiform" --pdf-decoder pymupdf -o "$out/password.txt" "$out/password.pdf" > "$out/password.log" 2>&1
[ $? -ne 0 ] && grep -q "encrypted with a password" "$out/password.log"; check "password" $?
exit $fail
