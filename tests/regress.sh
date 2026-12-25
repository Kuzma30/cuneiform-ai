#!/bin/sh
# Regression test: OCR every sample image in several output formats and
# compare with reference outputs.
#   tests/regress.sh <build-dir> <out-dir> [ref-dir]
# Without ref-dir it only produces outputs (use this to create references).
# Reference outputs of the current tree are kept in tests/expected.
# Exit status is 1 if any case differs or fails.
set -u
src=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "$1" && pwd); out=$2; ref=${3:-}
mkdir -p "$out"
export CF_DATADIR="$src/datafiles"
fail=0
# image|lang|extra args
cases="images/test.bmp|rus|
images/clip.bmp|eng|
images/clipb.bmp|eng|
tests/data/phototest.bmp|eng|--singlecolumn
tests/data/book_1.bmp|rus|
tests/data/phototest_neg.bmp|eng|"
while IFS='|' read img lang extra; do
  name=$(basename "$img" .bmp)
  for fmt in text html hocr rtf native; do
    o="$out/$name.$lang.$fmt"
    if [ $fmt = text ]; then f=""; else f="-f $fmt"; fi
    timeout 300 "$build/cuneiform" -l $lang $f $extra -o "$o" "$src/$img" > "$o.log" 2>&1
    rc=$?
    status="rc=$rc"
    if [ -n "$ref" ]; then
      if [ $rc -ne 0 ] || ! cmp -s "$o" "$ref/$name.$lang.$fmt"; then status="$status DIFF"; fail=1; else status="$status ok"; fi
    fi
    echo "$name $lang $fmt $status"
  done
done <<EOF
$cases
EOF
exit $fail
