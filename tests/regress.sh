#!/bin/sh
# Regression test: OCR every sample image in several output formats and
# compare with reference outputs. Images under tests/data/synth are made by
# tests/make_images.py and stored gzipped; files of other formats (TIFF,
# PDF with CCITT, JBIG2 and JPEG 2000 images, JBIG2, PNG, JPEG, several
# pages) under tests/data/inputs by tests/make_inputs.py.
#   tests/regress.sh <build-dir> <out-dir> [ref-dir]
# Without ref-dir it only produces outputs (use this to create references).
# Reference outputs of the current tree are kept in tests/expected; to refresh
# them, copy the outputs, name.lang.format and name.lang-N.format (multi.eng.*
# too), and the
# API test's api.log and api_* files: not the other *.log files, not the
# copies of the inputs (name.bmp, name_pdf.pdf, ...) and not the
# directories of pictures.
# The Windows program (build-dir has cuneiform.exe) is run by Wine on another
# system: build-dir is then the folder of the unpacked zip, with apitest.exe of
# the same build copied there, and $WINE the command (wine).
# Exit status is 1 if any case differs or fails.
set -u
src=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "$1" && pwd); out=$2; ref=${3:-}
mkdir -p "$out"
out=$(cd "$out" && pwd)
export CF_DATADIR="$src/datafiles"
fail=0
windows=
if [ -e "$build/cuneiform.exe" ]; then
  windows=1
  case $(uname -s) in
    MINGW*|MSYS*|CYGWIN*) ;;
    *)
      mkdir -p "$out/wine"
      for p in cuneiform apitest; do
        printf '#!/bin/sh\nexec "%s" "%s" "$@"\n' "${WINE:-wine}" "$build/$p.exe" > "$out/wine/$p"
        chmod +x "$out/wine/$p"
      done
      build=$out/wine
      export CF_PYTHON=none	# (no Python in Wine: tests/pymupdf_check.sh is skipped)
      ;;
  esac
fi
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
tests/data/synth/ukreng.bmp.gz|ukr+eng|
tests/data/synth/polukr.bmp.gz|pol+ukr|
tests/data/synth/ukrbad.bmp.gz|ukr|
tests/data/synth/gerbad.bmp.gz|ger|
tests/data/synth/ger.bmp.gz|ger|
tests/data/synth/rus.bmp.gz|rus|
tests/data/synth/ruseng.bmp.gz|ruseng|
tests/data/synth/spa.bmp.gz|spa|
tests/data/synth/rum.bmp.gz|rum|
tests/data/synth/tur.bmp.gz|tur|
tests/data/synth/lav.bmp.gz|lav|
tests/data/synth/merged.bmp.gz|eng|
tests/data/synth/openside.bmp.gz|eng|
tests/data/synth/borderless.bmp.gz|eng|
tests/data/synth/hrules.bmp.gz|eng|
tests/data/synth/typewriter.bmp.gz|eng|
tests/data/inputs/g4.tif|eng|
tests/data/inputs/scan.pdf|eng|
tests/data/inputs/colour.png|eng|
tests/data/inputs/colour.jpg|eng|
tests/data/inputs/xrefstream.pdf|eng|
tests/data/inputs/rebuild.pdf|eng|
tests/data/inputs/g3.pdf|eng|
tests/data/inputs/jbig2.pdf|eng|
tests/data/inputs/pages.jb2|eng|
tests/data/inputs/jpx.pdf|eng|
tests/data/inputs/upside.png|eng|
tests/data/inputs/sideways.png|eng|
tests/data/inputs/tilted.png|eng|
tests/data/inputs/large.png|eng|
tests/data/inputs/campage.jpg|eng|
tests/data/inputs/wavy.png|eng|--photo on"
while IFS='|' read img lang extra; do
  base=$(basename "$img" .gz); ext=${base##*.}; name=${base%.*}
  # colour.png is colour_png: the names of the outputs stay apart
  [ "$ext" = bmp ] || name="${name}_$ext"
  # The image goes into the output directory and is named relative to it, so
  # the outputs that record the input path do not depend on where the tree is.
  input="$name.$ext"
  case "$img" in
    *.gz) gunzip -c "$src/$img" > "$out/$input" ;;
    *) cp "$src/$img" "$out/$input" ;;
  esac
  for fmt in text smarttext html hocr rtf native pdf docx latex tsv; do
    o="$out/$name.$lang.$fmt"
    if [ $fmt = text ]; then f=""; else f="-f $fmt"; fi
    (cd "$out" && timeout 300 "$build/cuneiform" -l $lang $f $extra -o "$o" "$input") > "$o.log" 2>&1
    rc=$?
    status="rc=$rc"
    if [ -n "$ref" ]; then
      differ=0
      [ $rc -eq 0 ] && cmp -s "$o" "$ref/$name.$lang.$fmt" || differ=1
      # the native format writes one file a page: name.lang-2.native, ...
      for p in "$out/$name.$lang"-*."$fmt" "$ref/$name.$lang"-*."$fmt"; do
        [ -e "$p" ] || continue
        p=$(basename "$p")
        cmp -s "$out/$p" "$ref/$p" || differ=1
      done
      if [ $differ -ne 0 ]; then status="$status DIFF"; fail=1; else status="$status ok"; fi
    fi
    echo "$name $lang $fmt $status"
  done
done <<EOF
$cases
EOF

# Several input files make one result: pages one after another (the copies
# of the inputs made above).
for fmt in text tsv pdf; do
  o="$out/multi.eng.$fmt"
  (cd "$out" && timeout 300 "$build/cuneiform" -f $fmt -o "$o" phototest.bmp columns.bmp scan_pdf.pdf) > "$o.log" 2>&1
  rc=$?
  status="rc=$rc"
  if [ -n "$ref" ]; then
    if [ $rc -eq 0 ] && cmp -s "$o" "$ref/multi.eng.$fmt"; then status="$status ok"; else status="$status DIFF"; fail=1; fi
  fi
  echo "multi eng $fmt $status"
done

# --jobs: pages read side by side give what they give one after another, in
# every format, the messages too. Upside down and sideways pages start trial
# readings beside the others.
mkdir -p "$out/jobs1" "$out/jobs4"
for fmt in text smarttext html hocr rtf native pdf docx latex tsv cells; do
  for j in 1 4; do
    # (the name of the output is in some of the formats: the same in both)
    (cd "$out/jobs$j" && timeout 300 "$build/cuneiform" -l eng -f $fmt --jobs $j -o "all.$fmt" ../phototest.bmp \
      ../upside_png.png ../columns.bmp ../sideways_png.png ../table.bmp ../scan_pdf.pdf ../pages_jb2.jb2) > "$out/jobs$j/all.$fmt.log" 2>&1
    echo "rc=$?" >> "$out/jobs$j/all.$fmt.log"
  done
  if grep -q '^rc=0$' "$out/jobs4/all.$fmt.log" && [ -s "$out/jobs4/all.$fmt" ]; then echo "jobs $fmt read ok"
  else echo "jobs $fmt read DIFF"; fail=1; fi
done
if diff -r "$out/jobs1" "$out/jobs4" > "$out/jobs.diff" 2>&1; then echo "jobs 4 as 1 ok"; else echo "jobs 4 as 1 DIFF"; fail=1; fi

# Table cells (-f cells): tables as Cuneiform finds them, and each page read
# as one table (--table), with a table found, with rules only under the
# header and with none (the form and the page of two columns)
for c in "merged|" "table|--table" "borderless|--table" "form|--table" "columns|--table" "typewriter|"; do
  name=${c%%|*}; extra=${c#*|}
  o="$out/$name.eng${extra:+.table}.cells"
  (cd "$out" && timeout 300 "$build/cuneiform" -f cells $extra -o "$o" "$name.bmp") > "$o.log" 2>&1
  rc=$?
  status="rc=$rc"
  if [ -n "$ref" ]; then
    if [ $rc -eq 0 ] && cmp -s "$o" "$ref/$(basename "$o")"; then status="$status ok"; else status="$status DIFF"; fail=1; fi
  fi
  echo "$name eng ${extra:+table.}cells $status"
done
# --keep-lines: the lines as on the page, broken words left broken
for fmt in text html; do
  o="$out/typewriter.eng.lines.$fmt"
  if [ $fmt = text ]; then f=""; else f="-f $fmt"; fi
  (cd "$out" && timeout 300 "$build/cuneiform" -l eng $f --keep-lines -o "$o" typewriter.bmp) > "$o.log" 2>&1
  rc=$?
  status="rc=$rc"
  if [ -n "$ref" ]; then
    if [ $rc -eq 0 ] && cmp -s "$o" "$ref/$(basename "$o")"; then status="$status ok"; else status="$status DIFF"; fail=1; fi
  fi
  echo "typewriter eng lines.$fmt $status"
done
# --table with a format that has no tables is refused
if (cd "$out" && "$build/cuneiform" --table -o "$out/refused.txt" table.bmp) > "$out/refused.log" 2>&1; then
  echo "table text refused rc=0 DIFF"; fail=1
else
  echo "table text refused ok"
fi

# Zones (--zones): the paragraph, then the table read as one, then the
# title kept as a picture; --save-pages writes what is read
printf '1 text 100 850 1800 400\n1 table 100 200 1800 600\n1 picture 100 80 1800 80\n' > "$out/zones.txt"
for fmt in text html cells; do
  o="$out/table.eng.zones.$fmt"
  extra=; [ $fmt = text ] && extra="--save-pages saved/table"
  mkdir -p "$out/saved"
  (cd "$out" && timeout 300 "$build/cuneiform" -l eng -f $fmt --zones zones.txt $extra -o "$o" table.bmp) > "$o.log" 2>&1
  rc=$?
  status="rc=$rc"
  if [ -n "$ref" ]; then
    if [ $rc -eq 0 ] && cmp -s "$o" "$ref/$(basename "$o")"; then status="$status ok"; else status="$status DIFF"; fail=1; fi
  fi
  echo "table eng zones.$fmt $status"
done
saved=$(cd "$out/saved" && ls table-001-z1.png table-001-z1-bw.png table-001-z2.png table-001-z2-bw.png table-001-z3.png 2>/dev/null | wc -l)
if [ "$saved" = 5 ]; then echo "table save-pages ok"; else echo "table save-pages $saved of 5 DIFF"; fail=1; fi
# --prepare-only without orientation reads nothing: it looks for no language
if (cd "$out" && timeout 60 "$build/cuneiform" --orientation off --save-pages prepared --prepare-only phototest.bmp > prepared.log 2>&1) \
   && [ -s "$out/prepared-001.png" ] && ! grep -q '^Language' "$out/prepared.log"; then
  echo "prepare-only no language ok"
else echo "prepare-only no language DIFF"; fail=1; fi
# The second pass in several processes gives what it gives in one (Windows has
# no fork: there it is read in one)
if (cd "$out" && CF_GEOMETRY_NOFORK=1 timeout 300 "$build/cuneiform" -l rus --orientation off --deskew off -f tsv -o pass2_one.tsv book_1.bmp > pass2_one.log 2>&1 \
    && timeout 300 "$build/cuneiform" -l rus --orientation off --deskew off -f tsv -o pass2_several.tsv book_1.bmp > pass2_several.log 2>&1 \
    && CF_DEBUG_PASS2=check timeout 300 "$build/cuneiform" -l rus --orientation off --deskew off -f tsv -o pass2_check.tsv book_1.bmp > pass2_check.log 2>&1) \
   && cmp -s "$out/pass2_one.tsv" "$out/pass2_several.tsv" && cmp -s "$out/pass2_one.tsv" "$out/pass2_check.tsv" \
   && { [ -n "$windows" ] || grep -q '^pass 2: .*taken from them' "$out/pass2_check.log"; } && ! grep -q '^pass 2: line' "$out/pass2_check.log"; then
  echo "pass 2 in several processes ok"
else echo "pass 2 in several processes DIFF"; fail=1; fi
# A page turned upright is begun as it lies and that reading ended: it and the
# pages after it read as each does by itself
if (cd "$out" && set -- upside_png.png sideways_png.png phototest.bmp \
    && for p; do timeout 60 "$build/cuneiform" -l eng -f text -o "ended_$p.txt" "$p" || exit 1; done \
    && timeout 100 "$build/cuneiform" -l eng -f text -o ended_all.txt "$@" \
    && { cat "ended_$1.txt"; printf '\f'; cat "ended_$2.txt"; printf '\f'; cat "ended_$3.txt"; } > ended_each.txt) > "$out/ended.log" 2>&1 \
   && grep -q '^upside_png.png: turned 180' "$out/ended.log" && cmp -s "$out/ended_all.txt" "$out/ended_each.txt"; then
  echo "pages after a reading ended ok"
else echo "pages after a reading ended DIFF"; fail=1; fi

# The language found by reading (no -l), of pages the loop above unpacked,
# upright and turned
for case in ukr.bmp:ukr rus.bmp:rus book_1.bmp:rus ger.bmp:ger spa.bmp:spa rum.bmp:rum \
            tur.bmp:tur lav.bmp:lav phototest.bmp:eng upside_png.png:eng sideways_png.png:eng; do
  page=${case%:*}; want=${case#*:}
  got=$(cd "$out" && timeout 300 "$build/cuneiform" -o "$out/auto_$page.txt" "$page" 2>"$out/auto_$page.log" \
        | sed -n 's/^Language \([a-z]*\) .*/\1/p')
  if [ "$got" = "$want" ]; then
    echo "$page language $want ok"
  else
    echo "$page language $want: got ${got:-none} DIFF"; fail=1
  fi
done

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

# The PyMuPDF decoder, where PyMuPDF is installed (tests/pymupdf_check.sh)
"$src/tests/pymupdf_check.sh" "$build" "$out/pymupdf" || fail=1

# Sources stay UTF-8 (tests/check_encoding.py)
if command -v python3 >/dev/null 2>&1; then
  python3 "$src/tests/check_encoding.py" "$src" || fail=1
fi
exit $fail
