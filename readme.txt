Cuneiform for Linux


Cuneiform is an multi-language OCR system originally developed
and open sourced by Cognitive Technologies. Cuneiform was
originally a Windows program, which was ported to Linux
by Jussi Pakkanen. 

This version of Cuneiform has been tested to work on the following
platforms.

Linux
FreeBSD
OS X
Windows (MinGW-w64: llvm-mingw, MSYS2)

The following people have sent patches or have otherwise helped the
project. If someone is missing, please let me know, so I can add them.

Keith Beaumont
Vincent Wagelaar
zanin
Alexander Schlegel
Alex Samorukov
yaleks
Serj Poltavskiy
René Rebe
Aleks Kuzemko
Tonal
Mike Ladwig
Dmitri Polevoy
Steven Van Ingelgem
Sven Eckelmann
Benjamin Kluck
raff
Julien
John A
Frik
Jakub Wilk
monday2000
Dmitry Katsubo


Changes in version 1.2.0

- 64-bit: Cuneiform builds and runs on amd64 (and x86); the code is C++17
- input: PNG, JPEG, TIFF (several pages), PNM, JBIG2 and PDF besides BMP;
  PDF with CCITT, JBIG2, JPEG and JPEG 2000 images, or rendered by PyMuPDF
  (--pdf-decoder); several input files a run; -p chooses pages
- output: searchable PDF, DOCX, LaTeX and Tesseract's TSV (word boxes)
- tables: ruled grids and columns set apart by white space; -f cells
  writes their cells, --table reads an image as one table (for programs
  that let the user mark a table on the page)
- pages are turned upright (90, 180, 270 degrees) and straightened when
  skewed by 6 degrees or more (--orientation, --deskew, --rotate); the
  UNLV test measures turned and skewed pages too (--distort)
- Unicode output in every language; character literals of the recognizer
  that an earlier conversion to UTF-8 had garbled are restored (Russian
  text, among others, is read better)
- memory errors fixed (AddressSanitizer and valgrind run clean on the
  test pages)
- all sources are UTF-8
- tests: regression pages in all formats, an API test, the UNLV accuracy
  test (see Testing)
- --version; the libraries' ABI version is 1
- the language is found by reading when -l is not given (-l auto)
- a page in several languages: -l ukr+eng, ukr+rus, pol+ukr, ger+fra+eng, ...
- word lists of every language from LibreOffice's Hunspell dictionaries
  (datafiles/words): words the old dictionaries do not know, and words
  read with letters mistaken for others (1 for і, l for ł, rn for m) mended
- Android: an app (android/) that reads pictures, photos and PDF files;
  Cuneiform builds with the NDK (arm64, x86_64, ...); temporary files go to
  $TMPDIR when it is set

How Cuneiform is built inside (the path of a page, what each module and
class does; in Ukrainian): docs/architecture.md

Caveats

There are known limitations in this port. Among these are the following:

- it only works on x86 and amd64 processors
- tables are recognized when they are ruled, or when their columns are
  set apart by white space; the cells must be plain text
- Cuneiform's own PDF reader reads scanned pages: a page without an image
  (text only) is skipped, and encrypted files are not read; with PyMuPDF
  installed, --pdf-decoder pymupdf or auto reads them (see below)

Patches to fix any of these issues are gladly accepted.


Compiling on unix

Extract the source and go to the root folder (the one this file is in).
Then type the following commands:

mkdir builddir
cd builddir
cmake -DCMAKE_BUILD_TYPE=debug ..
make
make install

By default Cuneiform installs to /usr/local. You can specify a different prefix
by giving a command line switch "-DCMAKE_INSTALL_PREFIX=/what/ever/you/want"
to CMake. You may need to set LD_LIBRARY_PATH if you install no a non-standard
location. If you install to a system dir, the last command must be run as root
or with sudo.

Note that this does not use any optimizations. To enable them, replace
-DCMAKE_BUILD_TYPE=debug with -DCMAKE_BUILD_TYPE=release or with
-DCMAKE_BUILD_TYPE=relwithdebinfo. The latter builds with both optimization
and debug flags.


Compiling on OSX

Follow the instructions for unix above. You can also try the Xcode project
generator. It works but is not maintained.


Compiling for Android

android/ is an Android app with Cuneiform in it: see android/README.md.
To build only the program and libraries, use the NDK's CMake toolchain:

cmake -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
      -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 ..

and run cuneiform with LD_LIBRARY_PATH set to the folder of the libraries,
CF_DATADIR to that of the data files and TMPDIR to a writable folder.


Compiling on Windows

The console program runs on 64-bit Windows 10 and 11. The simplest is the
zip that tools/build_windows.sh makes (cross-compiled on Linux):

  cuneiform\cuneiform.exe     the program
  cuneiform\*.dll             the recognizer and the libraries it uses
  cuneiform\datafiles\        the recognizer's data and the word lists

Unpack it anywhere and run cuneiform.exe from a command prompt:

  cuneiform\cuneiform.exe -l ukr -o page.txt page.tif

The data files are looked for in the "datafiles" folder beside
cuneiform.exe (CF_DATADIR, if set, comes first); temporary files go to
%TMPDIR%, else %TEMP%. File names may be in any language: the program
works in UTF-8 (its manifest asks Windows for it, which Windows 10 1903
and later do), and so does its console output.

To make the zip on Linux (nothing is installed in the system):

  1. llvm-mingw, the UCRT build for Linux, unpacked anywhere:
     https://github.com/mstorsjo/llvm-mingw/releases
     (llvm-mingw-*-ucrt-ubuntu-*-x86_64.tar.xz)
  2. the image libraries from MSYS2 (pip install zstandard first):
     curl -LO https://repo.msys2.org/mingw/ucrt64/ucrt64.db
     tools/msys2_fetch.py ucrt64.db ~/win-sysroot \
         mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-libpng \
         mingw-w64-ucrt-x86_64-libjpeg-turbo mingw-w64-ucrt-x86_64-libtiff \
         mingw-w64-ucrt-x86_64-openjpeg2
  3. MINGW_ROOT=/path/to/llvm-mingw WIN_SYSROOT=~/win-sysroot/ucrt64 \
         tools/build_windows.sh build-win
     which leaves build-win/cuneiform-windows-x64.zip.

To check it on Linux, with Wine: unpack the zip, copy apitest.exe there
(cmake --build build-win --target apitest) and run the regression test on
that folder; it must give what the Linux program gives, byte for byte:

  WINE=/path/to/wine tests/regress.sh cuneiform out-win tests/expected

On Windows itself, in an MSYS2 UCRT64 shell (https://www.msys2.org):

  pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,zlib,libpng,libjpeg-turbo,libtiff,openjpeg2}
  cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
  cmake --build build

and then copy the datafiles folder beside build\cuneiform.exe (or set
CF_DATADIR).

On Windows there is no fork(): the second pass over the lines of a page
runs in one process there. Trial readings (orientation, language) run in
threads, as elsewhere. Visual Studio (MSVC) builds are not maintained.


Further info on configuration and running

Cuneiform reads BMP, PNM (PBM, PGM, PPM) and JBIG2 images and scanned PDF
files itself, and PNG, JPEG and TIFF images when libpng, libjpeg and libtiff
are found at build time (zlib is required). In PDF files it decodes CCITT
fax (G4 always, G3 with libtiff), JBIG2 (with its own decoder: generic,
refinement, symbol and text, halftone regions, arithmetic or Huffman coded,
and MMR) and, when openjpeg is found, JPEG 2000 images. TIFF, PNM, JBIG2
and PDF files of several pages are recognized page by page. If you have ImageMagick++ on your system,
Cuneiform autodetects and builds against it, and then also reads any other
image that ImageMagick knows how to open.

If you want to run Cuneiform without installing it on your system, you
have to point the CF_DATADIR environment variable to a directory
containing the .dat files. These can be found in the "datafiles"
directory of the source package.

WINDOWS NOTE: Cuneiform looks for its data files in the "datafiles"
folder beside the program (cuneiform.exe, or the program that uses the
Cuneiform library), unless CF_DATADIR is set.


Running

After install you simply run.

cuneiform [options] [-o result_file] <image_file>...

for instance

cuneiform -l rus -o book.tex book.tif

"cuneiform --help" (or cuneiform alone) lists the options, the formats and
the languages.

Optional arguments are the following.

--dotmatrix uses a recognition mode optimised for text printed with a
dot matrix printer.

--fax uses a recognition mode optimised for text that has been faxed.

--singlecolumn disables page layout analysis and assumes that your
image consists of only one column of text.

--table reads each page as one table, for an image known to hold one
(a part of a page a user marked as a table): the largest table found
keeps its cells and the text outside it becomes rows across the table,
above or below; with no table found, one is made from the words, a row
for lines side by side and a column where runs of words set apart by
more than a letter's height line up. It needs a format with tables:
cells, tsv, docx, latex or pdf.

--keep-lines keeps the lines of the page in text and html results: a
line of the page is a line of the result and a word broken at a line's
end stays broken. Without it a paragraph is one line and broken words
are joined.

--zones FILE reads only the parts of the pages that FILE lists, a line
each: PAGE KIND LEFT TOP WIDTH HEIGHT (the page from 1, of the pages read;
KIND text, table or picture; the rest in pixels of the page as loaded).
Each part is read by itself, the rest of the page white, in the order
given: a text part as text, a table part as one table (as --table), a
picture part is kept as a picture in docx, pdf, latex and html. A page
with zones is not straightened or turned (the zones were marked on it as
it is). It needs the format text, html, docx, pdf, latex, tsv or cells.

--photo auto|on|off prepares photos of pages as the Android app does: the
page is found against a darker table and drawn square on at its true
proportions, its uneven light is levelled to black text on white, its
curved lines (a book's spine, a label on a bottle, waves) are straightened
and letters pressed together at the sides widened. auto, the default,
does it for JPEG files a camera took (their EXIF names one); on for any
picture. The boxes of tsv and hocr are then in the pixels of the prepared
page (--save-pages shows it). A JPEG is also turned as its EXIF says.

--upscale auto|off|F enlarges grey and colour pages before they are made
black and white: the recognizer reads letters of about 20 pixels best
(10 point print at 300 dpi). auto, the default, enlarges pages whose
letters are under 18 pixels high (the median height of the parts of the
ink of a letter's proportions) so that they are 20, by at most 2; F
enlarges every grey or colour page by F. On 150 pages of OmniDocBench
(200 dpi) auto read 15% fewer characters and 28% fewer words wrong; scans
at 300 dpi came out worse enlarged, and auto leaves them alone. Boxes of
tsv and hocr stay in the pixels of the page as loaded.

--binarize auto|otsu|sauvola|paper|kronrod says how a grey or colour
page is made black and white before it is recognized. Cuneiform's own
threshold (kronrod, also called builtin; Kronrod's method) makes the
strokes of grey scans too bold, so that letters run together; on 20
pages of each of the sets below (zones) it read 39%, 69% and 81% of the
characters right, auto 90%, 86% and 97%. otsu is one threshold for the
page; sauvola one for each point, from the mean and spread of the grey
around it; paper divides the page by its paper (the brightest near each
point, smoothed) and then takes Otsu's threshold. auto, the default,
takes paper for blurred pages (old print, a typewriter: most of the ink
is in the paler half of its greys), where sauvola keeps only the middle
of the strokes and breaks letters, and sauvola for sharp ones (pages
rendered from a PDF), where one threshold makes small letters run
together. 1 bit pages are read as they are.

--save-pages PREFIX writes each page as it goes to the recognizer, after
it was shrunk, straightened, turned and made black and white (a zone: the
page white outside it), as PREFIX-001.png, PREFIX-002.png, ..., and the
black and white page the recognizer reads as PREFIX-001-bw.png (zones:
PREFIX-001-z1.png, PREFIX-001-z1-bw.png, ...); with --binarize builtin
the first is grey or colour and the second the recognizer's own
binarization of it. With --prepare-only the pages are only prepared and
saved, not read: a program can show them and read them then with
--deskew off --orientation off --photo off, its boxes fitting them (YAGF
does so, with the turn and the skew Cuneiform says on standard output).
Give -l when the language is known: which way up a page is is told by
reading it, and -l auto finds the language first, which takes longer than
the rest. With --orientation off nothing is read, and -l is not needed.

Each page is turned and straightened before it is recognized:

  --orientation auto|off  a page that lies on its side or upside down is
                          turned upright (auto, the default). The way the
                          text lines run tells whether the page lies on
                          its side; which way up it goes is the way that
                          gives more words the dictionary knows.
  --deskew auto|on|off    a page skewed by 6 degrees or more is turned
                          straight (auto, the default); the recognizer
                          copes as well with smaller skews by itself.
                          on: any skew seen (from 0.3 degrees), for a
                          page to be shown straight
  --rotate 90|180|270     turns every page clockwise by hand (no
                          orientation detection then)

Cuneiform says on standard output what it did ("skew of 7.30 degrees
straightened, turned 180 degrees"). The boxes of tsv and hocr results, and
the page images of pdf ones, are those of the page as turned. Programs
that turn pages themselves and want boxes on their own image give
--deskew off --orientation off.  CF_DEBUG_GEOMETRY=1 in the environment prints
the measures it goes by on standard error.

-p (--pages) chooses the pages of a file of several pages, for example
-p 1,3-5,8- (the 8th page and those after it), in each input file. By
default all pages are recognized.

-j N (--jobs N) reads N pages at once, each in a thread with a recognizer
of its own; auto takes one for each processor, 1 (one page after another)
is the default. The result and the messages are the same and come in the
order of the pages. 24 pages took 26 seconds with 1, 14 with 2, 9 with 4
and 7 with 8 on a processor of 4 cores (8 threads), and 71, 100, 148 and
232 MB of memory. Pages of rtf go into one document of the recognizer
and are read one after another. The PDF pages PyMuPDF draws are drawn one
at a time.

With several processors pages read one after another are read faster too:
a page is read while its skew and orientation are looked for, and part of
the work on its lines is shared among copies of the program (fork; not on
Windows). With --jobs other pages are read meanwhile, and only the
processors they leave free share the lines. The result is the same.

PDF files are decoded by Cuneiform's own reader, which takes the scanned
image of each page. --pdf-decoder chooses another way:

  --pdf-decoder builtin   the reader (the default)
  --pdf-decoder pymupdf   PyMuPDF (MuPDF) renders every page: pages of
                          text or drawings without an image, encrypted
                          files that open without a password, anything
                          MuPDF reads
  --pdf-decoder auto      the reader, and PyMuPDF for the files and pages
                          the reader cannot read

A page is rendered at the resolution of its largest image, so a scan keeps
its pixels; a page without an image at --pdf-dpi (300 by default). PyMuPDF
runs in python3, or in the interpreter $CF_PYTHON names
(pip install pymupdf). Without it, auto is the reader alone.

Several input files give one result, their pages one after another:
cuneiform -f pdf -o book.pdf page1.png page2.png scan.pdf

Without -f the extension of the -o file gives the format: .txt, .docx,
.pdf, .tex, .rtf, .html, .hocr, .tsv (another extension gives text). -f
gives the format whatever the name. If you do not define an output file
with the -o switch, Cuneiform writes the result to a file
"cuneiform-out.[extension]" of the format.

Without -l (or with -l auto) Cuneiform finds the language by reading: the
first pages with text are read in every language, side by side, and the
language that reads best is taken; Cuneiform says which ("Language ukr
(Ukrainian, found by reading)"). The alphabet is that of the language the
recognizer is surest of; the language of that alphabet is the one whose
dictionary knows most of the words, counting the letters only it has (і ї
є, ы э ъ, the accents) read with confidence. A page that is upside down or
on its side is read turned as well. This takes a few seconds; on a page with
little text (a cover, a page of figures) it may fall back on English. To
set the language use the switch -l followed by its code; "cuneiform -l"
lists them, the languages on its first line and the usual combinations of
them on the second ("Combined languages:"). CF_DEBUG_LANGUAGE=1 shows the
scores.

A page in several languages takes them all, joined by +: -l ukr+eng,
-l ukr+rus, -l pol+ukr, -l ger+fra+eng. A Cyrillic language with English
(ukr+eng, bul+eng, srp+eng; rus+eng is ruseng) is read as ruseng reads
Russian with English: each line in both alphabets, each word in the
alphabet its dictionary or its letters say; a word's letters are of one
alphabet (Latin o, e, i in a Ukrainian word are the Cyrillic ones). The
page is read in English on its own as well, for the English words the
dictionary has. Other languages are read again, each on its own, and each
word is taken from the reading the dictionary confirms, else the one the
recognizer is surer of; a word in another alphabet is taken when the
dictionary has it, or it looks like a word where the first reading is a
jumble of capitals and digits, or the words round it are in that alphabet.
The first language is the one the page is laid out in. Each language more
takes about the time of one reading. CF_DEBUG_WORDS=1 shows the choices.

Besides its own small dictionaries each language has a word list,
datafiles/words/words<lang>.dawg: every form of every word of the
language's Hunspell dictionary from LibreOffice, built by
tools/build_wordlists.py (the dictionaries' licenses are in
datafiles/words/licenses). The speller knows those words too, and a word no
dictionary knows is mended when one word of the list is what it reads with
the fewest letters changed for those the recognizer mistakes for them: a
letter with another diacritic (l for ł, и for й), a sign for a letter (1
for і or l, > for i), letters for letters (rn for m, cl for d).
CF_NO_WORDLISTS=1 leaves the lists out.

By default Cuneiform outputs plain text. There are several other output formats.
To get a list run the command "cuneiform -f". Among them:

pdf    a searchable PDF: the scanned page with the recognized text over it,
       invisible, to search, select and copy
docx   a Word document with the page's paragraphs, fonts, tables and pictures
latex  a LaTeX source (pictures go to <name>_files) for pdflatex,
       xelatex or lualatex
tsv    the words with their boxes, as Tesseract writes TSV (level, page,
       block, paragraph, line and word numbers, left, top, width, height,
       confidence, text), for programs that read Tesseract's word boxes.
       The confidence is the recognizer's for the word's least sure
       letter, 0 for words it did not confirm, -1 if unknown
       With --char-confs a 13th field, char_confs, follows: each
       character's own confidence, comma-separated, one for each Unicode
       character of the text (-1 unknown), so that an editor can mark the
       uncertain letters of a word rather than the whole word
cells  the cells of the tables, a tab-separated line each: page, table,
       row, column (from 0), rows and columns spanned, left, top, width,
       height (-1 for an empty cell) and text, where \\, \t and \n
       stand for a backslash, a tab and the new line between paragraphs

Text is written in Unicode in every language: text, smarttext, html,
hocr and latex in UTF-8, docx and pdf with Unicode text, rtf with \uN
escapes (and the language's Windows code page byte for older readers).
Romanian gets S and T with comma below. Pictures of html and latex
results go to the folder <name>_files; for latex, the characters TeX
treats specially in file names (% # & { } \ ~ ^ $) become _ there.

The pages of a file of several pages go into one result: text pages are
separated by form feeds; html and hocr are one document; rtf, pdf, docx,
latex and tsv get one page after another. The native format writes a file a page:
result.cf, result-2.cf, ...


Testing

tests/regress.sh compares the results of the sample images with
tests/expected (see the script). tests/unlv/unlv_accuracy.py measures
accuracy on the UNLV-ISRI test sets, 2128 pages of business letters,
reports, magazines, newspapers and legal documents (English) and Spanish
newspapers:

python3 tests/unlv/unlv_accuracy.py fetch ~/unlv
python3 tests/unlv/unlv_accuracy.py run --data ~/unlv --out unlv-out \
    --cuneiform builddir/cuneiform --baseline tests/unlv/baseline.json

It needs numpy and Pillow. The zones of each page are recognized as in
Tesseract's UNLV test, with --keep-lines (the ground truth keeps the
page's lines); the errors are counted as the ISRI tools count
them (see the script). A whole page read with Cuneiform's own layout
analysis (--whole-page) is measured fairly with --order-free: only the
words in the zones the ground truth transcribed are compared, its lines
in any order (flexible character accuracy) and its words as a bag:

python3 tests/unlv/unlv_accuracy.py run --data ~/unlv --out whole \
    --cuneiform builddir/cuneiform --whole-page --order-free \
    --baseline tests/unlv/baseline-whole.json

(unlv_accuracy.py selftest checks these measures). tests/unlv/more_sets.py
turns other corpora into sets of the same layout, measured the same way:
OmniDocBench (English pages of papers, books, magazines, newspapers,
slides; colour, research use only), and pages with PAGE XML ground truth
such as the KB's IMPACT ground truth (Dutch: typewritten radio bulletins
of 1937, parliamentary proceedings 1814-1945; grey, public domain):

python3 tests/unlv/more_sets.py omni OmniDocBench.json images ~/unlv
python3 tests/unlv/more_sets.py page kb_radio dut xml tif ~/unlv
python3 tests/unlv/unlv_accuracy.py run --data ~/unlv --sets omni,kb_radio,kb_parl \
    --out more --cuneiform builddir/cuneiform --order-free \
    --baseline tests/unlv/baseline-more.json

(baseline-more.json: kb_parl every fourth page of the proceedings, as
sgd/00530144.tif, 00530148.tif, ...; add --whole-page and
baseline-more-whole.json for whole pages).

--distort turns, skews or bends the pages first, to see how Cuneiform
copes, and --cuneiform-args passes options to it:

python3 tests/unlv/unlv_accuracy.py run --data ~/unlv --out distort \
    --cuneiform builddir/cuneiform --sets bus,news --limit 20 \
    --distort none,rot:5,rot:10,rot:30,turn:90,turn:180,persp:0.05 \
    [--cuneiform-args "--deskew off --orientation off"]

The test pages also run clean under AddressSanitizer and valgrind. A
build with -fsanitize=address from GCC 12 or an older Clang can die
before main ("AddressSanitizer:DEADLYSIGNAL" without end) on kernels
that randomize addresses with 32 bits (vm.mmap_rnd_bits=32): run it
under setarch $(uname -m) -R, set vm.mmap_rnd_bits to 28 or use a newer
compiler:

setarch $(uname -m) -R tests/regress.sh asan-builddir asan-out

Word accuracy on the first 20 pages of bus and news, whole pages, with
Cuneiform's own straightening and turning and without:

Distortion      none    rot:5   rot:7   rot:10  rot:30  turn:90 turn:180
auto           89.18%  86.83%  89.04%  87.85%  88.00%  89.18%  89.18%
off            89.18%  86.84%  79.71%  36.12%   1.96%   2.09%   2.51%
 Version 1.2.0 gives:

Testset  Pages        Chars   Errors      Acc    Words   Errors      Acc
bus.3B   200         320115    13536   95.77%    54408     2791   94.87%
doe3.3B  785        1486652   102108   93.13%   253608    23267   90.83%
mag.3B   200         669051    31114   95.35%   119014     8912   92.51%
news.3B  200         492873    18582   96.23%    85580     5962   93.03%
spn.3B   143         347382    16160   95.35%    58219     7627   86.90%
Total    1528       3316073   181500   94.53%   570829    48559   91.49%

Contact information

Project home page: https://launchpad.net/cuneiform-linux
Mailing list: https://launchpad.net/~cuneiform
