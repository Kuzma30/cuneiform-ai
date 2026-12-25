#!/bin/sh
# Regression test: OCR every sample image in several output formats and
# compare with reference outputs. Images under tests/data/synth are made by
# tests/make_images.py and stored gzipped.
#   tests/regress.sh <build-dir> <out-dir> [ref-dir]
# Without ref-dir it only produces outputs (use this to create references).
# Reference outputs of the current tree are kept in tests/expected; to refresh
# them, copy every output file except the *.log and *.bmp files, but do copy
# api.log (the API test's result log).
# Exit status is 1 if any case differs or fails.
set -u
src=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "$1" && pwd); out=$2; ref=${3:-}
mkdir -p "$out"
out=$(cd "$out" && pwd)
export CF_DATADIR="$src/datafiles"
fail=0
# image|lang|extra args
cases="images/test.bmp|rus|
images/clip.bmp|eng|
images/clipb.bmp|eng|
tests/data/phototest.bmp|eng|--singlecolumn
tests/data/book_1.bmp|rus|
tests/data/phototest_neg.bmp|eng|
tests/data/synth/table.bmp.gz|eng|
tests/data/synth/columns.bmp.gz|eng|
tests/data/synth/styles.bmp.gz|eng|
tests/data/synth/form.bmp.gz|eng|
tests/data/synth/skew.bmp.gz|eng|
tests/data/synth/shear.bmp.gz|eng|
tests/data/synth/grey.bmp.gz|eng|
tests/data/synth/colour.bmp.gz|eng|
tests/data/synth/fax.bmp.gz|eng|--fax
tests/data/synth/dotmatrix.bmp.gz|eng|--dotmatrix
tests/data/synth/ukr.bmp.gz|ukr|
tests/data/synth/ger.bmp.gz|ger|
tests/data/synth/rus.bmp.gz|rus|
tests/data/synth/ruseng.bmp.gz|ruseng|
tests/data/synth/merged.bmp.gz|eng|
tests/data/synth/openside.bmp.gz|eng|
tests/data/synth/borderless.bmp.gz|eng|
tests/data/synth/hrules.bmp.gz|eng|"
while IFS='|' read img lang extra; do
  name=$(basename "$img" .gz); name=$(basename "$name" .bmp)
  # The image goes into the output directory and is named relative to it, so
  # the outputs that record the input path do not depend on where the tree is.
  input="$name.bmp"
  case "$img" in
    *.gz) gunzip -c "$src/$img" > "$out/$input" ;;
    *) cp "$src/$img" "$out/$input" ;;
  esac
  for fmt in text smarttext html hocr rtf native; do
    o="$out/$name.$lang.$fmt"
    if [ $fmt = text ]; then f=""; else f="-f $fmt"; fi
    (cd "$out" && timeout 300 "$build/cuneiform" -l $lang $f $extra -o "$o" "$input") > "$o.log" 2>&1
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

# API calls the CLI does not make (tests/apitest.cpp); it uses images the
# loop above unpacked.
(cd "$out" && timeout 300 "$build/apitest" . columns.bmp styles.bmp rus.bmp) \
  > "$out/apitest.log" 2>&1
rc=$?
for o in "$out"/api.log "$out"/api_*; do
  name=$(basename "$o")
  status="rc=$rc"
  if [ -n "$ref" ]; then
    if [ $rc -ne 0 ] || ! cmp -s "$o" "$ref/$name"; then status="$status DIFF"; fail=1; else status="$status ok"; fi
  fi
  echo "apitest $name $status"
done
exit $fail
