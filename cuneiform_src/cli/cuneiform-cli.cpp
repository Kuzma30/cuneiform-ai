/*
Copyright (c) 2008, 2009 Jussi Pakkanen

Разрешается повторное распространение и использование как в виде исходного кода,
так и в двоичной форме, с изменениями или без, при соблюдении следующих условий:

      * При повторном распространении исходного кода должны оставаться указанное
        выше уведомление об авторском праве, этот список условий и последующий
        отказ от гарантий.
      * При повторном распространении двоичного кода в документации и/или в
        других материалах, поставляемых при распространении, должны сохраняться
        указанная выше информация об авторском праве, этот список условий и
        последующий отказ от гарантий.
      * Ни название Cognitive Technologies, ни имена ее сотрудников не могут
        быть использованы в качестве средства поддержки и/или продвижения
        продуктов, основанных на этом ПО, без предварительного письменного
        разрешения.

ЭТА ПРОГРАММА ПРЕДОСТАВЛЕНА ВЛАДЕЛЬЦАМИ АВТОРСКИХ ПРАВ И/ИЛИ ДРУГИМИ ЛИЦАМИ "КАК
ОНА ЕСТЬ" БЕЗ КАКОГО-ЛИБО ВИДА ГАРАНТИЙ, ВЫРАЖЕННЫХ ЯВНО ИЛИ ПОДРАЗУМЕВАЕМЫХ,
ВКЛЮЧАЯ ГАРАНТИИ КОММЕРЧЕСКОЙ ЦЕННОСТИ И ПРИГОДНОСТИ ДЛЯ КОНКРЕТНОЙ ЦЕЛИ, НО НЕ
ОГРАНИЧИВАЯСЬ ИМИ. НИ ВЛАДЕЛЕЦ АВТОРСКИХ ПРАВ И НИ ОДНО ДРУГОЕ ЛИЦО, КОТОРОЕ
МОЖЕТ ИЗМЕНЯТЬ И/ИЛИ ПОВТОРНО РАСПРОСТРАНЯТЬ ПРОГРАММУ, НИ В КОЕМ СЛУЧАЕ НЕ
НЕСЁТ ОТВЕТСТВЕННОСТИ, ВКЛЮЧАЯ ЛЮБЫЕ ОБЩИЕ, СЛУЧАЙНЫЕ, СПЕЦИАЛЬНЫЕ ИЛИ
ПОСЛЕДОВАВШИЕ УБЫТКИ, СВЯЗАННЫЕ С ИСПОЛЬЗОВАНИЕМ ИЛИ ПОНЕСЕННЫЕ ВСЛЕДСТВИЕ
НЕВОЗМОЖНОСТИ ИСПОЛЬЗОВАНИЯ ПРОГРАММЫ (ВКЛЮЧАЯ ПОТЕРИ ДАННЫХ, ИЛИ ДАННЫЕ,
СТАВШИЕ НЕГОДНЫМИ, ИЛИ УБЫТКИ И/ИЛИ ПОТЕРИ ДОХОДОВ, ПОНЕСЕННЫЕ ИЗ-ЗА ДЕЙСТВИЙ
ТРЕТЬИХ ЛИЦ И/ИЛИ ОТКАЗА ПРОГРАММЫ РАБОТАТЬ СОВМЕСТНО С ДРУГИМИ ПРОГРАММАМИ,
НО НЕ ОГРАНИЧИВАЯСЬ ЭТИМИ СЛУЧАЯМИ), НО НЕ ОГРАНИЧИВАЯСЬ ИМИ, ДАЖЕ ЕСЛИ ТАКОЙ
ВЛАДЕЛЕЦ ИЛИ ДРУГОЕ ЛИЦО БЫЛИ ИЗВЕЩЕНЫ О ВОЗМОЖНОСТИ ТАКИХ УБЫТКОВ И ПОТЕРЬ.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice,
      this list of conditions and the following disclaimer in the documentation
      and/or other materials provided with the distribution.
    * Neither the name of the Cognitive Technologies nor the names of its
      contributors may be used to endorse or promote products derived from this
      software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/* This is a simple command line program for the Puma library. */

#include"ctiimage.h" // Must be first, or else you get compile errors.

#include<iostream>
#include <memory>
#include<sstream>
#include<iomanip>
#include<stdio.h>
#include<stdlib.h>
#include<cstring>

#include"cttypes.h"
#include"puma.h"
#include "lang_def.h"
#include"config.h"
#include "rdoc.h"

#include <fstream>
#include <vector>
#include <cmath>
#include <functional>
#include <cctype>
#include <algorithm>
#include <set>
#include <map>
#include <atomic>
#include <mutex>
#include <thread>
#ifndef _WIN32
#include <cerrno>
#include <fcntl.h>
#include <csignal>
#include <sys/wait.h>
#ifdef __linux__
#include <sys/prctl.h>
#endif
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

using namespace std;

struct langlist {
    int puma_number;
    const char *name;
    const char *descr;
};

/* Language codes according to ISO 639-2.
 */
static const langlist langs[] = {
        {PUMA_LANG_ENGLISH,   "eng",      "English"},
        {PUMA_LANG_GERMAN,    "ger",      "German"},
        {PUMA_LANG_FRENCH,    "fra",      "French"},
        {PUMA_LANG_RUSSIAN,   "rus",      "Russian"},
        {PUMA_LANG_SWEDISH,   "swe",      "Swedish"},
        {PUMA_LANG_SPANISH,   "spa",      "Spanish"},
        {PUMA_LANG_ITALIAN,   "ita",      "Italian"},
        {PUMA_LANG_RUSENG,    "ruseng",   "Russian+English"},
        {PUMA_LANG_UKRAINIAN, "ukr",      "Ukrainian"},
        {PUMA_LANG_SERBIAN,   "srp",      "Serbian"},
        {PUMA_LANG_CROATIAN,  "hrv",      "Croatian"},
        {PUMA_LANG_POLISH,    "pol",      "Polish"},
        {PUMA_LANG_DANISH,    "dan",      "Danish"},
        {PUMA_LANG_PORTUGUESE,"por",      "Portuguese"},
        {PUMA_LANG_DUTCH,     "dut",      "Dutch"},
//        {LANG_DIG,       "dig"}, // This probably means "recognize digits only".
//        {LANG_UZBEK,     "uzb"}, // These don't seem to have data files. Thus they are disabled.
//        {LANG_KAZ,       "kaz"},
//        {LANG_KAZ_ENG,   "kazeng"},
        {PUMA_LANG_CZECH,     "cze",      "Czech"},
        {PUMA_LANG_ROMAN,     "rum",      "Romanian"},
        {PUMA_LANG_HUNGAR,    "hun",      "Hungarian"},
        {PUMA_LANG_BULGAR,    "bul",      "Bulgarian"},
        {PUMA_LANG_SLOVENIAN, "slv",      "Slovenian"},
        {PUMA_LANG_LATVIAN,   "lav",      "Latvian"},
        {PUMA_LANG_LITHUANIAN,"lit",      "Lithuanian"},
        {PUMA_LANG_ESTONIAN,  "est",      "Estonian"},
        {PUMA_LANG_TURKISH,   "tur",      "Turkish"},
        {-1, NULL}
};

struct formatlist {
    int puma_number;
    const char * name;
    const char * ext;	// of the default result file
    const char * descr;
};

static const formatlist formats[] = {
// Does not work.    {PUMA_TOTABLEDBF,   "dbf",       "DBF format"},
    {PUMA_TOTEXT,       "text",      "txt",  "plain text (the default)"},
    {PUMA_TOSMARTTEXT,  "smarttext", "txt",  "plain text, paragraphs kept as in TeX"},
    {PUMA_TODOCX,       "docx",      "docx", "Word document"},
    {PUMA_TOPDF,        "pdf",       "pdf",  "searchable PDF: the page images with the text over them"},
    {PUMA_TOLATEX,      "latex",     "tex",  "LaTeX document (pictures go to <name>_files/)"},
    {PUMA_TORTF,        "rtf",       "rtf",  "RTF document"},
    {PUMA_TOHTML,       "html",      "html", "HTML page"},
    {PUMA_TOHOCR,       "hocr",      "hocr", "hOCR: HTML with the box of each word"},
    {PUMA_TOTSV,        "tsv",       "tsv",  "words with boxes and confidence, as Tesseract's TSV"},
    {PUMA_TOCELLS,      "cells",     "tsv",  "table cells, a line each (with --table: the page as one table)"},
    {PUMA_TOEDNATIVE,   "native",    "cf",   "Cuneiform 2000 format"},
// Table code is missing. {PUMA_TOTABLETXT,   "tabletxt",  ""},
    {-1, NULL}
};


// The languages, three a line, indented.
static string language_table(const char *indent) {
    ostringstream os;
    int n = 0;
    for(const langlist *l = langs; l->puma_number >= 0; l++, n++) {
        bool last = (n + 1) % 3 == 0 || l[1].puma_number < 0;
        os << (n % 3 ? "" : indent) << left << setw(7) << l->name;
        if(last)
            os << l->descr << "\n";
        else
            os << setw(17) << l->descr;
    }
    return os.str();
}

// Languages often found together on a page; any others join with + as well.
static const struct { const char *spec, *descr; } combined[] = {
    {"ukr+eng",     "Ukrainian+English"},
    {"ukr+rus",     "Ukrainian+Russian"},
    {"ukr+rus+eng", "Ukrainian+Russian+English"},
    {"rus+eng",     "Russian+English (as ruseng)"},
    {"pol+ukr",     "Polish+Ukrainian"},
    {"bul+eng",     "Bulgarian+English"},
    {"srp+eng",     "Serbian+English"},
    {"srp+hrv",     "Serbian+Croatian"},
    {"ger+eng",     "German+English"},
    {"fra+eng",     "French+English"},
    {"spa+eng",     "Spanish+English"},
    {"ger+fra+eng", "German+French+English"},
    {NULL, NULL}
};

// The combinations, two a line, indented.
static string combined_table(const char *indent) {
    ostringstream os;
    for(int n = 0; combined[n].spec; n++) {
        bool last = n % 2 == 1 || !combined[n + 1].spec;
        os << (n % 2 ? "" : indent) << left << setw(12) << combined[n].spec;
        if(last)
            os << combined[n].descr << "\n";
        else
            os << setw(29) << combined[n].descr;
    }
    return os.str();
}

// The first two lines are read by programs (YAGF): keep them.
static string supported_languages() {
    ostringstream os;
    os << "Supported languages:";
    for(const langlist *l = langs; l->puma_number >= 0; l++)
        os << " " << l->name;
    os << ".\nCombined languages:";
    for(int n = 0; combined[n].spec; n++)
        os << " " << combined[n].spec;
    os << " (any languages join with +).\n" << language_table("  ")
       << "  auto   found by reading the first pages (the default)\n"
       << "  A+B    a page in several languages, for example:\n"
       << combined_table("    ");
    return os.str();
}

// The languages of -l A+B+...: the one the page is read in (with English,
// as Russian is in ruseng, for a Cyrillic language given with eng), and
// those it is read in again for the words they are surer of. False if a
// language is not known.
struct Languages {
    int main = -1;
    int second = -1;			// PUMA_LANG_ENGLISH, read together with main
    std::vector<int> others;	// read on their own
};

static bool parse_languages(const std::string &spec, Languages &out)
{
    std::vector<int> list;
    auto add = [&](int lang) {
        if(std::find(list.begin(), list.end(), lang) == list.end())
            list.push_back(lang);
    };
    size_t start = 0;
    while(start <= spec.size()) {
        size_t plus = spec.find('+', start);
        std::string name = spec.substr(start, plus == std::string::npos ? std::string::npos : plus - start);
        int found = -1;
        for(int j = 0; langs[j].puma_number >= 0; j++)
            if(name == langs[j].name)
                found = langs[j].puma_number;
        if(found < 0)
            return false;
        if(found == PUMA_LANG_RUSENG) {
            add(PUMA_LANG_RUSSIAN);
            add(PUMA_LANG_ENGLISH);
        } else
            add(found);
        if(plus == std::string::npos)
            break;
        start = plus + 1;
    }
    out = Languages();
    auto english = std::find(list.begin(), list.end(), (int)PUMA_LANG_ENGLISH);
    auto cyrillic = std::find_if(list.begin(), list.end(), [](int l) {
        return l == PUMA_LANG_RUSSIAN || l == PUMA_LANG_UKRAINIAN || l == PUMA_LANG_SERBIAN || l == PUMA_LANG_BULGAR;
    });
    if(list.size() > 1 && english != list.end() && cyrillic != list.end()) {
        // the recognizer reads a Cyrillic language with English word by word
        int c = *cyrillic;
        if(c == PUMA_LANG_RUSSIAN)
            out.main = PUMA_LANG_RUSENG;
        else {
            out.main = c;
            out.second = PUMA_LANG_ENGLISH;
        }
        for(int l : list)
            if(l != c && l != PUMA_LANG_ENGLISH)
                out.others.push_back(l);
        // and in English on its own, for the English words its dictionary has
        // and the reading with the other language not (Russian: not needed)
        if(out.second == PUMA_LANG_ENGLISH)
            out.others.push_back(PUMA_LANG_ENGLISH);
    } else {
        out.main = list[0];
        out.others.assign(list.begin() + 1, list.end());
    }
    return true;
}

static const char *language_code(int puma) {
    for(const langlist *l = langs; l->puma_number >= 0; l++)
        if(l->puma_number == puma)
            return l->name;
    return "?";
}

static const char *language_name(int puma) {
    for(const langlist *l = langs; l->puma_number >= 0; l++)
        if(l->puma_number == puma)
            return l->descr;
    return "?";
}

// A line a format: its name first ("cuneiform -f" is read by programs).
static string format_table(const char *indent) {
    ostringstream os;
    for(const formatlist * f = formats; f->puma_number >= 0; f++)
        os << indent << left << setw(11) << f->name << "." << setw(6) << f->ext << f->descr << "\n";
    return os.str();
}

static string supported_formats() {
    return "Formats (-f):\n" + format_table("  ");
}

// The format a result file name asks for by its extension, or -1.
static int32_t format_of_file_name(const string &name) {
    static const struct { const char *ext; int32_t format; } exts[] = {
        {"txt", PUMA_TOTEXT}, {"text", PUMA_TOTEXT}, {"docx", PUMA_TODOCX}, {"pdf", PUMA_TOPDF},
        {"tex", PUMA_TOLATEX}, {"latex", PUMA_TOLATEX}, {"rtf", PUMA_TORTF}, {"html", PUMA_TOHTML},
        {"htm", PUMA_TOHTML}, {"xhtml", PUMA_TOHTML}, {"hocr", PUMA_TOHOCR}, {"tsv", PUMA_TOTSV},
        {"cells", PUMA_TOCELLS}, {"smarttext", PUMA_TOSMARTTEXT}, {"cf", PUMA_TOEDNATIVE},
        {"native", PUMA_TOEDNATIVE},
    };
    size_t dot = name.find_last_of('.'), slash = name.find_last_of('/');
    if(dot == string::npos || (slash != string::npos && dot < slash))
        return -1;
    string ext = name.substr(dot + 1);
    for(char &c : ext)
        c = (char)tolower((unsigned char)c);
    for(const auto &e : exts)
        if(ext == e.ext)
            return e.format;
    return -1;
}

static const char *format_name(int32_t format) {
    for(const formatlist *f = formats; f->puma_number >= 0; f++)
        if(f->puma_number == format)
            return f->name;
    return "?";
}

static void print_usage(const char *program) {
    const char *slash = strrchr(program, '/');
    const char *me = slash ? slash + 1 : program;
    cout << "Reads the text of scanned pages: pictures and PDF files.\n"
         << "\n"
         << "Usage: " << me << " [options] [-o result] file...\n"
         << "\n"
         << "Examples:\n"
         << "  " << me << " page.png                      the text, to cuneiform-out.txt\n"
         << "  " << me << " -l ukr -o book.docx book.pdf  Ukrainian, a Word document\n"
         << "  " << me << " -l rus -o book.tex scan.tif   Russian, a LaTeX document\n"
         << "  " << me << " -p 2-5 -o part.pdf book.pdf   pages 2 to 5, a searchable PDF\n"
         << "  " << me << " --table -o prices.docx t.png  the page as one table, in Word\n"
         << "\n"
         << "Result:\n"
         << "  -o FILE                the result file; its extension (.txt .docx .pdf .tex .rtf\n"
         << "                         .html .hocr .tsv) gives the format when there is no -f\n"
         << "                         (default: cuneiform-out.txt, or the format's extension)\n"
         << "  -f FORMAT              the format of the result:\n"
         << format_table("      ")
         << "\n"
         << "Recognition:\n"
         << "  -l LANG                the language of the text:\n"
         << language_table("      ")
         << "      auto   found by reading the first pages (the default; it takes a few\n"
         << "             seconds: -l is faster, and surer on pages of little text)\n"
         << "      A+B    a page in several languages (each language more takes about\n"
         << "             the time of one reading), for example:\n"
         << combined_table("        ")
         << "  --table                read each page as one table (formats docx, pdf, latex,\n"
         << "                         tsv, cells)\n"
         << "  --zones FILE           read only the parts of the pages FILE lists, a line each:\n"
         << "                           PAGE KIND LEFT TOP WIDTH HEIGHT\n"
         << "                         PAGE from 1 (of the pages read), KIND text, table (read as\n"
         << "                         one table) or picture (kept as a picture), the rest in\n"
         << "                         pixels; the parts in the order given, as they are (a page\n"
         << "                         with zones is not straightened or turned); formats text,\n"
         << "                         html, docx, pdf, latex, tsv, cells\n"
         << "  --singlecolumn         the page has one column of text\n"
         << "  --keep-lines           text, html: the lines as on the page, words broken at\n"
         << "                         line ends left so (default: a paragraph a line)\n"
         << "  --dotmatrix            printed on a dot-matrix printer\n"
         << "  --fax                  a fax (low resolution)\n"
         << "\n"
         << "Pages:\n"
         << "  -p, --pages LIST       the pages to read in each file, from 1: 1,3-5,8- (default: all)\n"
         << "  -j, --jobs N|auto      read N pages at once, each in a thread of its own; auto: one\n"
         << "                         for each processor (default: 1; the result is the same;\n"
         << "                         rtf pages are read one after another)\n"
         << "  --deskew auto|on|off   straighten skewed pages; auto (default): by 6 degrees or\n"
         << "                         more (the recognizer reads smaller skews as well), on:\n"
         << "                         any skew seen (a page to be shown straight)\n"
         << "  --orientation auto|off turn pages that are sideways or upside down (default: auto)\n"
         << "  --rotate 90|180|270    turn every page by hand, in degrees clockwise\n"
         << "  --char-confs           tsv: a 13th field, char_confs, with each character's own\n"
         << "                         confidence (comma-separated; -1 unknown)\n"
         << "  --photo auto|on|off    prepare photos of pages as the Android app does: find the\n"
         << "                         page and square it, level the light, straighten curved\n"
         << "                         lines (a book's spine, a bottle, waves); auto (default):\n"
         << "                         JPEG files a camera took (by their EXIF); boxes are then\n"
         << "                         in the pixels of the prepared page\n"
         << "  --upscale auto|off|F   enlarge grey and colour pages by F before they are made\n"
         << "                         black and white; auto (default): pages with letters\n"
         << "                         under 18 pixels high, to 20 (boxes stay in the pixels\n"
         << "                         as loaded)\n"
         << "  --binarize METHOD      how grey and colour pages are made black and white:\n"
         << "                         auto (default: paper for blurred pages, sauvola for\n"
         << "                         sharp ones), otsu (one threshold), sauvola (by the\n"
         << "                         grey around each point), paper (the page divided by\n"
         << "                         its paper, then otsu) or kronrod (also builtin:\n"
         << "                         the recognizer's own)\n"
         << "  --save-pages PREFIX    write each page as it goes to the recognizer (shrunk,\n"
         << "                         straightened, turned; a zone with the rest white) as\n"
         << "                         PREFIX-001.png, and the black and white page the\n"
         << "                         recognizer reads as PREFIX-001-bw.png (zones: -z1 ...)\n"
         << "  --prepare-only         with --save-pages: the pages prepared and saved, not\n"
         << "                         read (to show them, then read them with --deskew off\n"
         << "                         --orientation off --photo off: the boxes fit them)\n"
         << "\n"
         << "Input files: " << rdoc::InputFormats()
#ifdef USE_MAGICK
         << ", and what ImageMagick reads"
#endif
         << ".\n"
         << "Files of several pages, and several files, give one result.\n"
         << "\n"
         << "PDF files:\n"
         << "  --pdf-decoder builtin  Cuneiform's reader: pages with a scanned image (default)\n"
         << "  --pdf-decoder pymupdf  PyMuPDF draws every page (in python3, or $CF_PYTHON),\n"
         << "                         so PDF files of text without a scan are read too\n"
         << "  --pdf-decoder auto     the reader, and PyMuPDF for the other pages\n"
         << "  --pdf-dpi N            the resolution PyMuPDF draws pages at (default: 300)\n"
         << "\n"
         << "Other:\n"
         << "  -h, --help             this help\n"
         << "  -V, --version          the version\n"
         << "\n"
         << "Environment: CF_DATADIR (the recognizer's data files), TMPDIR (temporary files).\n";
}

#ifdef USE_MAGICK
#include <Magick++.h>

// Formats rdoc does not read, through ImageMagick: one page. err: why not.
static bool read_with_magick(const char *fname, rdoc::Image &img, string &err) {
    Magick::Blob blob;
    try {
        Magick::Image image(fname);
        // Ghostscript draws no page of a PDF it cannot open (a password, a
        // broken file), and Magick gives an empty image without an error:
        // its type() then recurses until the stack ends
        if(image.columns() == 0 || image.rows() == 0) {
            err = string(fname) + ": ImageMagick finds no page in it";
            return false;
        }
        // Cuneiform seems to have problems with non-bitmap images.
        if(image.type() != Magick::BilevelType) {
            if(image.totalColors() > 2)
                image.monochrome();
            image.type(Magick::BilevelType);
        }
        image.write(&blob, "DIB");
    } catch(Magick::Exception &error_) {
        err = error_.what();
        return false;
    }
    const uint8_t *p = (const uint8_t*)blob.data();
    img.dib.assign(p, p + blob.length());
    return true;
}
#endif

/**
 * Pages to recognize, from a list like "1,3-5,8-" (numbered from 1). Empty
 * selects all.
 */
static bool parse_pages(const string &spec, size_t count, vector<size_t> &pages) {
    pages.clear();
    if(spec.empty()) {
        for(size_t i = 0; i < count; i++)
            pages.push_back(i);
        return true;
    }
    stringstream ss(spec);
    string item;
    while(getline(ss, item, ',')) {
        size_t dash = item.find('-');
        long from, to;
        char *end;
        if(dash == string::npos) {
            from = to = strtol(item.c_str(), &end, 10);
            if(*end || item.empty())
                return false;
        } else {
            string a = item.substr(0, dash), b = item.substr(dash + 1);
            from = a.empty() ? 1 : strtol(a.c_str(), &end, 10);
            if(!a.empty() && *end)
                return false;
            to = b.empty() ? (long)count : strtol(b.c_str(), &end, 10);
            if(!b.empty() && *end)
                return false;
        }
        if(from < 1 || to < from)
            return false;
        for(long p = from; p <= to && p <= (long)count; p++)
            pages.push_back(p - 1);
    }
    return !pages.empty();
}

// Pages larger than this a side are shrunk before they are read (about
// 340 dpi for A4): the recognizer is made for the letters of a scan. On
// photos of 8000 pixels a side, read as they are, a tenth of the text was
// lost, and more beyond; shrunk to 3000-4000 they read as well as at their
// own size, or better. A 1 bit page is shrunk by a whole factor, to about
// that size (600 dpi to 300; rdoc::Shrink). hOCR and TSV boxes are given
// back in the pixels of the image as loaded.
static const int kMaxPageSide = 4000;
// --upscale auto: grey and colour pages with small letters are enlarged
// before they are made black and white, for the recognizer reads letters
// of about 20 pixels best (10 point print at 300 dpi). On 150 pages of
// OmniDocBench (200 dpi, letters 11 to 17 pixels high) enlarged by 1.5,
// 12% fewer characters and 26% fewer words were wrong; scans at 300 dpi
// (letters 19 to 36 pixels) came out worse enlarged, and are left alone.
static const int kSmallLetters = 18, kLetters = 20;
static const double kMaxUpscale = 2;
static int maxPageSide() { return kMaxPageSide; }

// The boxes of an hOCR file ("bbox l t r b", "x_bboxes ...") times factor.
static void scale_hocr_boxes(const string &name, double factor);

static const long kMaxJobs = 256;	// --jobs
static const size_t kMaxWorkers = 8;	// processes for a page (PUMA_Word32_Workers)

// A part of a page the user marked (--zones).
struct Zone {
    size_t page = 0;	// from 0, of the pages read
    enum Kind { kText, kTable, kPicture } kind = kText;
    int left = 0, top = 0, width = 0, height = 0;
};

// The zones file: "PAGE KIND LEFT TOP WIDTH HEIGHT" a line, # comments.
static bool read_zones(const string &name, vector<Zone> &zones, string &err) {
    std::ifstream in(name);
    if(!in) {
        err = "cannot read " + name;
        return false;
    }
    string line;
    int number = 0;
    while(std::getline(in, line)) {
        number++;
        size_t hash = line.find('#');
        if(hash != string::npos)
            line.erase(hash);
        std::istringstream f(line);
        long page;
        string kind;
        Zone z;
        if(!(f >> page)) {
            if(line.find_first_not_of(" \t\r") == string::npos)
                continue;
            err = name + ":" + to_string(number) + ": not PAGE KIND LEFT TOP WIDTH HEIGHT";
            return false;
        }
        if(!(f >> kind >> z.left >> z.top >> z.width >> z.height) || page < 1 || z.width <= 0 || z.height <= 0) {
            err = name + ":" + to_string(number) + ": not PAGE KIND LEFT TOP WIDTH HEIGHT";
            return false;
        }
        if(kind == "text")
            z.kind = Zone::kText;
        else if(kind == "table")
            z.kind = Zone::kTable;
        else if(kind == "picture")
            z.kind = Zone::kPicture;
        else {
            err = name + ":" + to_string(number) + ": the kind is text, table or picture, not " + kind;
            return false;
        }
        z.page = (size_t)page - 1;
        zones.push_back(z);
    }
    return true;
}

static bool is_document_format(int32_t f) {
    return f == PUMA_TOPDF || f == PUMA_TODOCX || f == PUMA_TOLATEX || f == PUMA_TOTSV || f == PUMA_TOCELLS;
}

static string read_text_file(const string &name) {
    ifstream f(name, ios::binary);
    return string(istreambuf_iterator<char>(f), istreambuf_iterator<char>());
}

static void scale_hocr_boxes(const string &name, double factor) {
    string in = read_text_file(name), out;
    out.reserve(in.size() + in.size() / 8);
    size_t pos = 0;
    while(pos < in.size()) {
        // the numbers after "bbox " and "x_bboxes ", up to the next non-number
        size_t b = in.find("bbox", pos), x = in.find("x_bboxes", pos);
        size_t at = std::min(b, x);
        if(at == string::npos) {
            out.append(in, pos, string::npos);
            break;
        }
        size_t start = at + (at == x ? 8 : 4);
        out.append(in, pos, start - pos);
        pos = start;
        for(;;) {
            size_t p = pos;
            while(p < in.size() && in[p] == ' ')
                p++;
            size_t d = p;
            while(d < in.size() && isdigit((unsigned char)in[d]))
                d++;
            if(d == p)
                break;	// not a number: the boxes end
            out.append(in, pos, p - pos);
            out += to_string(lround(atol(in.substr(p, d - p).c_str()) * factor));
            pos = d;
        }
    }
    ofstream f(name, ios::binary | ios::trunc);
    f << out;
}

// The output of page n (from 0) by itself: book.html gives book-page2.html.
// The number goes before the first point: the recognizer names the folder of
// a page's pictures by the name without its extensions (book-page2_files), so
// each page has a folder of its own.
static string pageFileName(const string &out, size_t n) {
    const size_t slash = out.find_last_of("/\\");
    const size_t dot = out.find('.', slash == string::npos ? 0 : slash + 1);
    const string number = "-page" + to_string(n + 1);
    return dot == string::npos ? out + number : out.substr(0, dot) + number + out.substr(dot);
}

/**
 * Joins the outputs of the pages of a text-like format into one file:
 * text pages are separated by form feeds, HTML pages become one document.
 */
static bool join_pages(const vector<string> &parts, const string &out, int32_t format) {
    string all;
    for(size_t i = 0; i < parts.size(); i++) {
        string s = read_text_file(parts[i]);
        remove(parts[i].c_str());
        if(format == PUMA_TOHTML || format == PUMA_TOHOCR) {
            size_t body = s.find("<body>");
            size_t end = s.rfind("</body>");
            if(i > 0 && body != string::npos)
                s.erase(0, s.find('\n', body) == string::npos ? body + 6 : s.find('\n', body) + 1);
            if(i + 1 < parts.size() && (end = s.rfind("</body>")) != string::npos)
                s.erase(end);
            if(i > 0) {
                // one document: page and line ids must stay unique
                string n = to_string(i + 1);
                for(size_t p = 0; (p = s.find("id='page_1'", p)) != string::npos; p += 6)
                    s.replace(p, 11, "id='page_" + n + "'");
                for(size_t p = 0; (p = s.find("id='line_", p)) != string::npos; p += 9)
                    s.insert(p + 9, n + "_");
            }
        } else if(i > 0) {
            all += '\f';
        }
        all += s;
    }
    ofstream f(out, ios::binary | ios::trunc);
    f << all;
    return bool(f);
}

// Geometry thresholds (see normalizeGeometry)
static const double kTextStrength = 1.5;	// EstimateSkew strength of a page with text lines
static const double kDeskewStrength = 3.0;	// and these to go by (a skewed page: about 10)
static const double kMinDeskew = 6.0;		// smaller skews the recognizer handles as well (UNLV, --distort)
static const double kAnyDeskew = 0.3;		// --deskew on: any skew seen (a page to be shown straight)
static const double kMaxCross = 3.5;		// lines across a page on its side are faint (2.5 to 3)
static const double kClearAxis = 2.0;		// lines plainly across, or down, the page (tables: under 1.6)
static const long kSureLetters = 100;		// score that settles upright text (upside down: under 50, upright: several hundred)
static const int kSureDigit = 90;		// confidence of the digits of a number that counts
static const int kSampleRows = 900;		// the band read is a third of the page, or this
static const long kSampleLetters = 400;		// fewer in the band: try the whole page
static const long kTurnLetters = 20;		// 180: this score at least, and twice that upright; 90, 270: 40 and 3 times

// ------------------------------------------------- orientation and skew

// How readable a recognized page is: the different words of three letters
// or more that the dictionary has, and numbers of three digits or more read
// with confidence (tables of figures), each counting its characters but
// two; and all letters. Text read upside down or sideways gives few such words,
// short ones, the same few again and again.
// Letters only some languages have (not English, not common to the Cyrillic
// alphabets): a language without them in its alphabet does not read them.
static bool specialLetter(const std::string &utf8)
{
    if(utf8.size() < 2)
        return false;
    unsigned char a = (unsigned char)utf8[0], b = (unsigned char)utf8[1];
    unsigned c = (a & 0xE0) == 0xC0 ? ((a & 0x1Fu) << 6) | (b & 0x3Fu) : 0;
    if(c >= 0xC0 && c <= 0x24F)
        return c != 0xD7 && c != 0xF7;	// (× ÷)
    if(c >= 0x400 && c <= 0x4FF) {
        static const char32_t common[] = U"абвгдежзийклмнопрстуфхцчшщьюяАБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
        for(char32_t k : common)
            if(k == c)
                return false;
        return true;
    }
    return false;
}

static const int kSureLetter = 80;	// confidence of a special letter that counts

// A trial reading in a language.
struct LanguageTrial {
    bool ok = false;
    long confirmed = 0;	// as readability()
    long letters = 0;
    long special = 0;	// letters of its own alphabet read with confidence
    long sure = 0;		// all letters read with confidence
};

static void readability(const rdoc::Page &page, long &confirmed, long &letters, LanguageTrial *trial = nullptr)
{
    confirmed = letters = 0;
    std::set<std::string> seen;
    const bool debug = getenv("CF_DEBUG_GEOMETRY") != nullptr;
    auto line = [&](const rdoc::Line &l) {
        std::string word;
        size_t length = 0, digits = 0;
        bool sure = true, plain = true;
        auto endWord = [&] {
            // a word the dictionary has, or a number read with confidence
            bool number = digits == length && plain;
            if(length >= 3 && (number || (sure && digits == 0)) && seen.insert(word).second) {
                confirmed += (long)length - 2;
                if(debug)
                    fprintf(stderr, " %s", word.c_str());
            }
            word.clear();
            length = digits = 0;
            sure = plain = true;
        };
        for(const rdoc::Glyph &g : l.glyphs) {
            unsigned char c = g.text.empty() ? ' ' : (unsigned char)g.text[0];
            if(c < 0x80 && !isalnum(c)) {
                endWord();
                continue;
            }
            letters++;
            length++;
            if(trial && g.confidence >= kSureLetter) {
                trial->sure++;
                if(specialLetter(g.text))
                    trial->special++;
            }
            if(c < 0x80 && isdigit(c))
                digits++;	// numbers are not in the dictionary
            for(char ch : g.text)
                word += (char)tolower((unsigned char)ch);
            if(!g.known)
                sure = false;
            if(g.confidence < kSureDigit)
                plain = false;
        }
        endWord();
    };
    std::function<void(const std::vector<rdoc::Block> &)> blocks = [&](const std::vector<rdoc::Block> &bs) {
        for(const rdoc::Block &b : bs) {
            if(b.kind == rdoc::Block::kParagraph)
                for(const rdoc::Line &l : b.paragraph.lines)
                    line(l);
            else if(b.kind == rdoc::Block::kTable && b.table)
                for(const rdoc::Cell &cell : b.table->cells)
                    blocks(cell.blocks);
        }
    };
    for(const rdoc::Section &s : page.sections)
        for(const rdoc::Column &col : s.columns)
            blocks(col.blocks);
    if(debug)
        fprintf(stderr, "\n");
}

// Recognizes the band of the page with the most ink, or all of it, in this
// process.
static bool readSample(const rdoc::Image &img, const char *name, bool whole, long &confirmed, long &letters,
                       LanguageTrial *trial = nullptr)
{
    int band = std::min(img.Height(), std::max(img.Height() / 3, kSampleRows));
    rdoc::Image sample = whole || band == img.Height() ? img : rdoc::CropRows(img, rdoc::InkiestBand(img, band), band);
    confirmed = letters = 0;
    if(!PUMA_XOpen(sample.dib.data(), name))
        return false;
    bool ok = PUMA_XFinalRecognition();
    if(ok) {
        rdoc::Page page;
        ok = PUMA_XGetDocPage(&page);
        if(ok)
            readability(page, confirmed, letters, trial);
    }
    PUMA_XClose();
    return ok;
}

// How many processes may read this thread's page at once.
static void setWorkers(size_t n)
{
    uint32_t workers = (uint32_t)n;
    PUMA_SetImportData(PUMA_Word32_Workers, &workers);
}

#ifndef _WIN32
// How long a trial reading may take (CF_TRIAL_SECONDS): the recognizer
// can loop for ever on a page read the wrong way, or in the wrong language.
static unsigned trialSeconds()
{
    const char *s = getenv("CF_TRIAL_SECONDS");
    int n = s ? atoi(s) : 0;
    return n > 0 ? (unsigned)n : 60;
}

// A trial reading's child and the pipe its result comes by. With --jobs
// several threads read pages, and each may start children. A child must not
// hold the writing end of another thread's pipe (that thread would wait for
// the end of its own child's result until this child ends too): pipe, fork
// and the closing of the parent's writing end are one step, under a lock.
// The pipe is closed in programs run meanwhile (Python for PDF pages).
// Processes and not threads: a trial that loops for ever or crashes can be
// ended without the pages being read beside it.
struct TrialChild {
    pid_t pid = -1;	// 0 in the child, -1: there is none
    int fd = -1;	// the child writes to it, the parent reads
};

static TrialChild startTrial()
{
    static std::mutex lock;
    TrialChild c;
    int fds[2];
    fflush(stdout);
    fflush(stderr);
    std::lock_guard<std::mutex> hold(lock);
    if(pipe(fds) != 0)
        return c;
    fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    c.pid = fork();
    if(c.pid == 0) {
        close(fds[0]);
        c.fd = fds[1];
        return c;
    }
    close(fds[1]);
    if(c.pid < 0)
        close(fds[0]);
    else
        c.fd = fds[0];
    return c;
}

// Deletes a folder and what is in it (the trial reading's temporary files).
static void removeTree(const std::string &path)
{
    if(DIR *d = opendir(path.c_str())) {
        while(dirent *e = readdir(d)) {
            if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
                continue;
            std::string p = path + "/" + e->d_name;
            struct stat st;
            if(lstat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
                removeTree(p);
            else
                unlink(p.c_str());
        }
        closedir(d);
    }
    rmdir(path.c_str());
}
#endif

// The same in a child process where there is fork(): the recognizer keeps
// a little of each page for the next (the trial readings would change the
// result), and a page it fails on, turned the wrong way, takes only the
// child down. False if the reading fails.
static bool sampleReadability(const rdoc::Image &img, const char *name, bool whole, long &confirmed, long &letters)
{
#ifdef _WIN32
    return readSample(img, name, whole, confirmed, letters);
#else
    // CF_GEOMETRY_NOFORK: in this process, for debugging tools that do not
    // follow children
    if(getenv("CF_GEOMETRY_NOFORK"))
        return readSample(img, name, whole, confirmed, letters);
    // the child's temporary files go to a folder of its own, removed after
    // it (it ends without the recognizer's cleanup)
    const char *tmp = getenv("TMPDIR");
    std::string scratch = std::string(tmp && *tmp ? tmp : "/tmp") + "/cuneiform-trial-XXXXXX";
    if(!mkdtemp(&scratch[0]))
        scratch.clear();
    const TrialChild child = startTrial();
    const pid_t pid = child.pid;
    if(pid < 0) {
        if(!scratch.empty())
            removeTree(scratch);
        return readSample(img, name, whole, confirmed, letters);
    }
    if(pid == 0) {
        if(!scratch.empty())
            setenv("TMPDIR", scratch.c_str(), 1);
        alarm(trialSeconds());	// the recognizer can loop on a page read the wrong way
        setWorkers(1);	// others read beside it
        long result[3] = {0, 0, 0};
        result[0] = readSample(img, name, whole, result[1], result[2]);
        ssize_t n = write(child.fd, result, sizeof result);
        _exit(n == (ssize_t)sizeof result ? 0 : 1);	// no exit handlers, no flushing
    }
    long result[3] = {0, 0, 0};
    size_t got = 0;
    while(got < sizeof result) {
        ssize_t n = read(child.fd, (char *)result + got, sizeof result - got);
        if(n < 0 && errno == EINTR)
            continue;
        if(n <= 0)
            break;
        got += (size_t)n;
    }
    close(child.fd);
    int status = 0;
    while(waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    if(!scratch.empty())
        removeTree(scratch);
    if(got != sizeof result || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if(getenv("CF_DEBUG_GEOMETRY"))
            fprintf(stderr, "geometry: the trial reading %s %d\n", WIFSIGNALED(status) ? "died of signal" : "exited with",
                    WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status));
        return false;	// it failed, or crashed
    }
    confirmed = result[1];
    letters = result[2];
    return result[0] != 0;
#endif
}


// Reads the page in a language for its words (-l A+B), in a child process
// where there is fork(), as the trial readings are. False if it fails.
static bool readWordsHere(const rdoc::Image &img, const char *name, int language, std::vector<PUMA_Word> &words)
{
    int32_t lang = language, none = -1;
    Bool32 mend = FALSE, mendAfter = TRUE;	// PUMA_XGetWords mends the words, and says which
    PUMA_SetImportData(PUMA_Word32_Language, &lang);
    PUMA_SetImportData(PUMA_Word32_SecondLanguage, &none);
    PUMA_SetImportData(PUMA_Bool32_MendWords, &mend);
    words.clear();
    rdoc::Image page = img;	// the recognizer may change it
    bool ok = PUMA_XOpen(page.dib.data(), name) && PUMA_XFinalRecognition() && PUMA_XGetWords(words);
    PUMA_XClose();
    PUMA_SetImportData(PUMA_Bool32_MendWords, &mendAfter);
    return ok;
}

static bool readWords(const rdoc::Image &img, const char *name, int language, std::vector<PUMA_Word> &words)
{
#ifdef _WIN32
    bool ok = readWordsHere(img, name, language, words);
#else
    bool ok = false;
    if(getenv("CF_GEOMETRY_NOFORK"))
        ok = readWordsHere(img, name, language, words);
    else {
        const char *tmp = getenv("TMPDIR");
        std::string scratch = std::string(tmp && *tmp ? tmp : "/tmp") + "/cuneiform-trial-XXXXXX";
        if(!mkdtemp(&scratch[0]))
            scratch.clear();
        const TrialChild child = startTrial();
        const pid_t pid = child.pid;
        if(pid == 0) {
            if(!scratch.empty())
                setenv("TMPDIR", scratch.c_str(), 1);
            alarm(trialSeconds() * 5);	// a whole page
            // the words: their number, then each one's letters
            std::string out;
            auto put = [&](const void *p, size_t n) { out.append((const char *)p, n); };
            bool read = readWordsHere(img, name, language, words);
            uint32_t count = read ? (uint32_t)words.size() : 0;
            put(&count, sizeof count);
            for(uint32_t k = 0; k < count; k++) {
                uint32_t n = (uint32_t)words[k].letters.size();
                uint8_t known = (words[k].known ? 1 : 0) | (words[k].mended ? 2 : 0);
                put(&known, 1);
                put(&n, sizeof n);
                put(words[k].letters.data(), n * sizeof(PUMA_Letter));
            }
            size_t sent = 0;
            while(read && sent < out.size()) {
                ssize_t n = write(child.fd, out.data() + sent, out.size() - sent);
                if(n < 0 && errno == EINTR)
                    continue;
                if(n <= 0)
                    break;
                sent += (size_t)n;
            }
            _exit(read && sent == out.size() ? 0 : 1);
        }
        std::string in;
        if(pid > 0) {
            char buf[65536];
            for(;;) {
                ssize_t n = read(child.fd, buf, sizeof buf);
                if(n < 0 && errno == EINTR)
                    continue;
                if(n <= 0)
                    break;
                in.append(buf, (size_t)n);
            }
            close(child.fd);
        }
        int status = 0;
        if(pid > 0)
            while(waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        if(!scratch.empty())
            removeTree(scratch);
        if(pid < 0)
            ok = readWordsHere(img, name, language, words);
        else if(WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            size_t at = 0;
            auto get = [&](void *p, size_t n) {
                if(at + n > in.size())
                    return false;
                memcpy(p, in.data() + at, n);
                at += n;
                return true;
            };
            uint32_t count = 0;
            ok = get(&count, sizeof count);
            words.clear();
            for(uint32_t k = 0; ok && k < count; k++) {
                PUMA_Word w;
                uint8_t known = 0;
                uint32_t n = 0;
                ok = get(&known, 1) && get(&n, sizeof n) && n < 4096;
                if(ok) {
                    w.known = (known & 1) != 0;
                    w.mended = (known & 2) != 0;
                    w.letters.resize(n);
                    ok = get(w.letters.data(), n * sizeof(PUMA_Letter));
                }
                words.push_back(w);
            }
        }
    }
#endif
    return ok;	// the caller sets the language of the page again
}

// A language's score: the letters of the words its dictionary confirms,
// and those of its own alphabet read with confidence, which another
// language reads as something else; these no more than the confirmed (in
// a jumble some languages read their own letters with confidence). -1:
// not read.
static const long kSpecialWeight = 3;
static long languageScore(const LanguageTrial &t)
{
    return t.ok ? t.confirmed + kSpecialWeight * std::min(t.special, t.confirmed) : -1;
}

// The page read in each of the languages. The readings are trial readings
// in children that run side by side (a few at a time) where there is fork().
struct TrialJob {
    const rdoc::Image *img;
    int language;
};

static std::vector<LanguageTrial> languageTrials(const std::vector<TrialJob> &jobs, const char *name, int current)
{
    std::vector<LanguageTrial> trials(jobs.size());
#ifndef _WIN32
    if(!getenv("CF_GEOMETRY_NOFORK")) {
        long cpus = sysconf(_SC_NPROCESSORS_ONLN);
        size_t width = (size_t)std::max(1L, std::min(cpus, 8L));
        const char *tmp = getenv("TMPDIR");
        for(size_t first = 0; first < jobs.size(); first += width) {
            struct Child { pid_t pid; int fd; std::string scratch; };
            std::vector<Child> children;
            size_t last = std::min(jobs.size(), first + width);
            for(size_t k = first; k < last; k++) {
                std::string scratch = std::string(tmp && *tmp ? tmp : "/tmp") + "/cuneiform-trial-XXXXXX";
                if(!mkdtemp(&scratch[0]))
                    scratch.clear();
                const TrialChild child = startTrial();
                if(child.pid == 0) {
                    if(!scratch.empty())
                        setenv("TMPDIR", scratch.c_str(), 1);
                    alarm(trialSeconds());	// or in a language it is not in
                    setWorkers(1);	// the others read beside it
                    int32_t language = jobs[k].language;
                    PUMA_SetImportData(PUMA_Word32_Language, &language);
                    LanguageTrial result;
                    result.ok = readSample(*jobs[k].img, name, false, result.confirmed, result.letters, &result);
                    ssize_t n = write(child.fd, &result, sizeof result);
                    _exit(n == (ssize_t)sizeof result ? 0 : 1);
                }
                if(child.pid < 0) {
                    if(!scratch.empty())
                        removeTree(scratch);
                    children.push_back({-1, -1, ""});
                    continue;
                }
                children.push_back({child.pid, child.fd, scratch});
            }
            for(size_t k = first; k < last; k++) {
                Child &c = children[k - first];
                if(c.pid < 0)
                    continue;
                LanguageTrial result;
                size_t got = 0;
                while(got < sizeof result) {
                    ssize_t n = read(c.fd, (char *)&result + got, sizeof result - got);
                    if(n < 0 && errno == EINTR)
                        continue;
                    if(n <= 0)
                        break;
                    got += (size_t)n;
                }
                close(c.fd);
                int status = 0;
                while(waitpid(c.pid, &status, 0) < 0 && errno == EINTR) {}
                if(!c.scratch.empty())
                    removeTree(c.scratch);
                if(got == sizeof result && WIFEXITED(status) && WEXITSTATUS(status) == 0)
                    trials[k] = result;
                else if(getenv("CF_DEBUG_LANGUAGE"))
                    fprintf(stderr, "language: the trial in %s %s\n", language_code(jobs[k].language),
                            WIFSIGNALED(status) ? "was stopped or crashed" : "failed");
            }
        }
        return trials;
    }
#endif
    for(size_t k = 0; k < jobs.size(); k++) {
        int32_t language = jobs[k].language;
        PUMA_SetImportData(PUMA_Word32_Language, &language);
        LanguageTrial &r = trials[k];
        r.ok = readSample(*jobs[k].img, name, false, r.confirmed, r.letters, &r);
    }
    int32_t language = current;
    PUMA_SetImportData(PUMA_Word32_Language, &language);
    return trials;
}

static const long kLanguageLetters = 20;	// a language is found by this score at least

static double sureShare(const LanguageTrial &r)
{
    return r.ok && r.letters ? (double)r.sure / r.letters : -1.0;
}

// Text plainly in the alphabet of a reading: most of its letters sure, many.
static bool plainlyRead(const LanguageTrial &r)
{
    return r.ok && r.sure >= kSureLetters && sureShare(r) >= 0.5;
}

// What the readings of a page in the languages tell.
struct LanguageGuess {
    int language = -1;	// -1: too little text to tell
    long score = -1;	// the language's (languageScore)
    long sure = 0;		// letters read with confidence, in the surest language
    bool plain = false;	// the page plainly reads in that language: it is upright
};

// The language of the text of a page. The alphabet is that of the language
// the recognizer is surest of (the dictionaries do not tell: a big one finds
// words in the wrong alphabet's jumble); plainly Cyrillic when the page reads
// so in Russian and not in English, and then only the Cyrillic languages are
// read. The language of that alphabet is the one whose dictionary confirms
// most, with the letters only it has.
static LanguageGuess guessLanguage(const rdoc::Image &img, const char *name)
{
    const bool debug = getenv("CF_DEBUG_LANGUAGE") != nullptr;
    static const std::vector<int> cyrillic{PUMA_LANG_RUSSIAN, PUMA_LANG_UKRAINIAN, PUMA_LANG_BULGAR,
                                           PUMA_LANG_SERBIAN};
    auto isCyrillic = [](int l) { return std::find(cyrillic.begin(), cyrillic.end(), l) != cyrillic.end(); };
    std::vector<int> languages{PUMA_LANG_ENGLISH, PUMA_LANG_RUSSIAN};
    std::vector<TrialJob> jobs{{&img, PUMA_LANG_ENGLISH}, {&img, PUMA_LANG_RUSSIAN}};
    std::vector<LanguageTrial> t = languageTrials(jobs, name, PUMA_LANG_ENGLISH);
    const bool plainlyCyrillic = plainlyRead(t[1]) && sureShare(t[1]) >= 2 * sureShare(t[0]);
    jobs.clear();
    for(const langlist *l = langs; l->puma_number >= 0; l++) {
        int n = l->puma_number;
        if(n == PUMA_LANG_RUSENG || n == PUMA_LANG_ENGLISH || n == PUMA_LANG_RUSSIAN
           || (plainlyCyrillic && !isCyrillic(n)))
            continue;
        languages.push_back(n);
        jobs.push_back({&img, n});
    }
    std::vector<LanguageTrial> more = languageTrials(jobs, name, PUMA_LANG_ENGLISH);
    t.insert(t.end(), more.begin(), more.end());
    size_t surest = 0;
    for(size_t k = 0; k < languages.size(); k++) {
        if(debug)
            fprintf(stderr, "language: %-6s %s confirmed %ld, own letters %ld, sure %ld of %ld: score %ld\n",
                    language_code(languages[k]), t[k].ok ? "" : "(not read)", t[k].confirmed, t[k].special,
                    t[k].sure, t[k].letters, languageScore(t[k]));
        if(sureShare(t[k]) > sureShare(t[surest]))
            surest = k;
    }
    LanguageGuess g;
    g.sure = t[surest].ok ? t[surest].sure : 0;
    g.plain = plainlyRead(t[surest]);
    if(g.sure < kLanguageLetters)
        return g;	// next to nothing read with confidence: no text
    const bool script = isCyrillic(languages[surest]);
    // English or Russian unless another of the alphabet reads plainly
    // better: words of a related language are often in their dictionaries
    const size_t baseAt = script ? 1 : 0;
    size_t best = baseAt;
    for(size_t k = 2; k < languages.size(); k++)
        if(isCyrillic(languages[k]) == script && (best == baseAt || languageScore(t[k]) > languageScore(t[best])))
            best = k;
    long base = languageScore(t[baseAt]), other = best != baseAt ? languageScore(t[best]) : -1;
    if(other >= kLanguageLetters && other * 4 > base * 5) {
        g.language = languages[best];
        g.score = other;
    } else if(base >= kLanguageLetters) {
        g.language = languages[baseAt];
        g.score = base;
    }
    return g;
}

// The language of a page, turned upright for it: when it does not plainly
// read as it is, the other ways are read too, and the one with the most
// letters read with confidence wins, plainly. turn: that way, clockwise.
static LanguageGuess detectLanguage(const rdoc::Image &img, const char *name, bool mayTurn, int &turn)
{
    turn = 0;
    LanguageGuess upright = guessLanguage(img, name);
    if(upright.plain || !mayTurn)
        return upright;
    // the lines' way first (it is not always right), until a way reads plainly
    rdoc::SkewEstimate e = rdoc::EstimateSkew(img);
    std::vector<int> turns = e.vertical ? std::vector<int>{90, 270, 180} : std::vector<int>{180, 90, 270};
    LanguageGuess best = upright;
    for(int t : turns) {
        LanguageGuess g = guessLanguage(rdoc::Turn(img, t), name);
        if(getenv("CF_DEBUG_LANGUAGE"))
            fprintf(stderr, "language: turned %d: %ld sure letters, upright %ld\n", t, g.sure, upright.sure);
        if(g.sure > best.sure && g.sure * 2 > upright.sure * 3) {
            best = g;
            turn = t;
        }
        if(g.plain && turn == t)
            break;
    }
    return best;
}

struct Geometry {
    bool deskew = true;         // --deskew auto|on|off
    bool deskewAll = false;     // --deskew on: small skews too
    bool orientation = true;    // --orientation auto|off
    int rotate = 0;             // --rotate: clockwise, set by hand
    // --binarize: grey and colour pages are tried as they will be read
    bool binarize = false;
    rdoc::Binarization method = rdoc::Binarization::Auto;
};

// Straightens the page and turns it upright; says what it did.
// Light text on a dark page (a negative, a printed reverse): the
// recognizer reads dark marks on light, and finds nothing on it. A page
// whose pixels are mostly dark is turned into its negative; text pages are
// a tenth or so dark, pages with large photographs under half.
static const double kDarkPage = 0.7;

static bool invertDarkPage(rdoc::Image &img)
{
    const int bits = img.Bits(), w = img.Width(), h = img.Height();
    if(img.Empty() || w <= 0 || h <= 0 || (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32))
        return false;
    const uint8_t *pal = img.Palette();
    // palette entries: biClrUsed, or all the depth allows
    int entries = 0;
    if(bits <= 8) {
        const uint8_t *u = &img.dib[32];
        entries = u[0] | u[1] << 8 | u[2] << 16 | u[3] << 24;
        if(entries <= 0 || entries > (1 << bits))
            entries = 1 << bits;
    }
    auto grey = [](int b, int g, int r) { return (r * 299 + g * 587 + b * 114) / 1000; };
    long dark = 0, all = 0;
    for(int y = 0; y < h; y += 4) {
        const uint8_t *row = img.Row(y);
        for(int x = 0; x < w; x += 4) {
            int v;
            if(bits >= 24) {
                const uint8_t *p = row + x * (bits / 8);
                v = grey(p[0], p[1], p[2]);
            } else {
                int index = bits == 8 ? row[x] : bits == 4 ? (row[x / 2] >> (x % 2 ? 0 : 4)) & 15
                                                      : (row[x / 8] >> (7 - x % 8)) & 1;
                index = std::min(index, entries - 1);
                v = grey(pal[4 * index], pal[4 * index + 1], pal[4 * index + 2]);
            }
            dark += v < 128;
            all++;
        }
    }
    if(!all || dark < kDarkPage * all)
        return false;
    if(bits <= 8) {
        uint8_t *p = const_cast<uint8_t *>(pal);
        for(int i = 0; i < entries; i++)
            for(int c = 0; c < 3; c++)
                p[4 * i + c] = 255 - p[4 * i + c];
    } else {
        const int bytes = bits / 8;
        for(int y = 0; y < h; y++) {
            uint8_t *row = img.Row(y);
            for(int x = 0; x < w; x++)
                for(int c = 0; c < 3; c++)
                    row[x * bytes + c] = 255 - row[x * bytes + c];
        }
    }
    img.jpeg.clear();	// no longer the JPEG it came from
    return true;
}

// --binarize: one of rdoc::Binarize's, or the recognizer's own threshold
// (RIMAGE's Kronrod's: builtin or kronrod). RIMAGE has Deza's method too:
// on 20 pages of each of the newer sets it read 35% of the characters
// right (Kronrod's 51%, auto 89%), and some pages not at all; not offered.
enum { BinarizeBuiltin, BinarizeOtsu, BinarizeSauvola, BinarizePaper, BinarizeAuto,
       BinarizeDefault = BinarizeAuto };

static int binarizeMethod(const char *name)
{
    static const char *const names[] = {"builtin", "otsu", "sauvola", "paper", "auto"};
    for(int i = 0; i < 5; i++)
        if(strcmp(name, names[i]) == 0)
            return i;
    return strcmp(name, "kronrod") == 0 ? BinarizeBuiltin : -1;
}

// the recognizer binarizes the page itself
static bool binarizeOwn(int method) { return method == BinarizeBuiltin; }

static rdoc::Binarization binarizeAs(int method)
{
    return method == BinarizeSauvola ? rdoc::Binarization::Sauvola
        : method == BinarizePaper ? rdoc::Binarization::Paper
        : method == BinarizeOtsu ? rdoc::Binarization::Otsu : rdoc::Binarization::Auto;
}

// The page read as it lies while its skew is measured and trial readings tell
// whether it is upright (normalizeGeometry). It nearly always stays as it is,
// and is then read already. The reading runs in a child, a copy of the program
// that goes on as if nothing were to be done and finishes the program's work:
// a page lying the wrong way can make the recognizer loop or crash, and leaves
// something of itself in it. The child says and writes nothing before it hears
// that the page is right (await); else it is ended, and the page is turned or
// straightened and read here, as without it.
class ReadingAhead {
public:
    explicit ReadingAhead(bool wanted) : wanted_(wanted) {}
    ReadingAhead(const ReadingAhead &) = delete;
    ReadingAhead &operator=(const ReadingAhead &) = delete;
    ~ReadingAhead() { stop(); }

    // True in the child: go on with the page as it is.
    bool start()
    {
#ifndef _WIN32
        if(!wanted_ || getenv("CF_GEOMETRY_NOFORK"))
            return false;
        wanted_ = false;
        if(pipe(fds_) != 0)
            return false;
        // the child's temporary files, for it may be ended at any time
        const char *tmp = getenv("TMPDIR");
        scratch_ = std::string(tmp && *tmp ? tmp : "/tmp") + "/cuneiform-ahead-XXXXXX";
        if(!mkdtemp(&scratch_[0]))
            scratch_.clear();
        cout.flush();
        cerr.flush();
        fflush(stdout);
        fflush(stderr);
        const pid_t parent = getpid();
        pid_ = fork();
        if(pid_ == 0) {
            close(fds_[1]);
#ifdef __linux__
            // it does not outlive the program, when that is killed
            prctl(PR_SET_PDEATHSIG, SIGKILL);
#endif
            if(getppid() != parent)
                _exit(1);
            if(!scratch_.empty())
                setenv("TMPDIR", scratch_.c_str(), 1);
            scratch_.clear();	// the parent removes it
            child_ = true;
            return true;
        }
        if(pid_ < 0)
            clean();
#endif
        return false;
    }

    // In the child, the page read: returns when that was the page to read.
    void await()
    {
#ifndef _WIN32
        if(!child_)
            return;
        char go = 0;
        ssize_t n;
        do
            n = read(fds_[0], &go, 1);
        while(n < 0 && errno == EINTR);
        if(n != 1)
            _exit(1);	// the parent is gone
        close(fds_[0]);
        child_ = false;
#endif
    }

    // In the parent, the page stays as it is: the child finishes. If it does not
    // (it crashed), the page is to be read here.
    void accept()
    {
#ifndef _WIN32
        if(pid_ <= 0)
            return;
        // (this process holds the reading end too: no SIGPIPE)
        bool told = write(fds_[1], "g", 1) == 1;
        if(!told)
            kill(pid_, SIGKILL);
        int status = 0;
        pid_t got;
        while((got = waitpid(pid_, &status, 0)) < 0 && errno == EINTR) {}
        if(told && got == pid_ && WIFEXITED(status)) {
            finished = true;
            exitCode = WEXITSTATUS(status);
        }
        pid_ = -1;
        clean();
#endif
    }

    // In the parent: the child, if there is one, reads what is not to be read.
    void stop()
    {
#ifndef _WIN32
        if(pid_ <= 0)
            return;
        kill(pid_, SIGKILL);
        while(waitpid(pid_, nullptr, 0) < 0 && errno == EINTR) {}
        pid_ = -1;
        clean();
#endif
    }

    bool finished = false;	// the child did the program's work:
    int exitCode = 0;	// how it ended

private:
    bool wanted_;
#ifndef _WIN32
    void clean()
    {
        close(fds_[0]);
        close(fds_[1]);
        if(!scratch_.empty())
            removeTree(scratch_);
        scratch_.clear();
    }
    pid_t pid_ = -1;	// in the parent
    bool child_ = false;	// this is the child, and has not heard yet
    int fds_[2] = {-1, -1};
    std::string scratch_;
#endif
};

static void normalizeGeometry(rdoc::Image &img, const Geometry &g, const char *name, std::string &done)
{
    done.clear();
    char note[96];
    if(g.rotate) {
        img = rdoc::Turn(img, g.rotate);
        snprintf(note, sizeof note, "turned %d degrees (--rotate)", g.rotate);
        done = note;
    }
    if(!g.deskew && (!g.orientation || g.rotate))
        return;
    rdoc::SkewEstimate e = rdoc::EstimateSkew(img);
    const bool debug = getenv("CF_DEBUG_GEOMETRY") != nullptr;
    if(debug)
        fprintf(stderr, "geometry: skew %.2f vertical %d strength %.2f axis %.2f cross %.2f\n",
                e.degrees, (int)e.vertical, e.strength, e.axisRatio, e.crossStrength);
    if(e.strength < kTextStrength)
        return;	// no lines of text to go by
    // lines down the page, plainly, and nothing much across: the page lies
    // on its side. A table of figures has lines both ways, its columns
    // often clearer than its rows; a page of a few lines is unclear too.
    bool sideways = e.vertical && e.axisRatio >= kClearAxis && e.crossStrength < kMaxCross;
    // straighten only by plain lines: a few lines of italics slant like
    // lines down the page, faintly, and so do the columns of a table
    if(g.deskew && std::abs(e.degrees) >= (g.deskewAll ? kAnyDeskew : kMinDeskew) && e.strength >= kDeskewStrength
       && (!e.vertical || sideways)) {
        img = rdoc::RotateBy(img, -e.degrees);
        snprintf(note, sizeof note, "%sskew of %.2f degrees straightened", done.empty() ? "" : ", ", e.degrees);
        done += note;
    }
    if(!g.orientation || g.rotate)
        return;
    // the turns to try, clockwise, upright first: sideways lines need a
    // quarter turn; when it is not plain which way the lines run, all four
    std::vector<int> turns = !e.vertical ? std::vector<int>{0, 180}
        : sideways ? std::vector<int>{0, 90, 270} : std::vector<int>{0, 180, 90, 270};
    // the scores of the turns read (-1: not read)
    std::map<int, long> score;
    // tried black and white as it will be read: the recognizer's own
    // threshold reads grey scans badly upright, and upside down then
    // wins by the chance words it finds
    const rdoc::Image tried = g.binarize ? rdoc::Binarize(img, g.method) : img;
    auto trial = [&](const std::vector<int> &which) {
        // the band with the most ink may be a picture: then the whole page
        for(int pass = 0; pass < 2; pass++) {
            bool whole = pass == 1;
            long mostLetters = 0;
            bool cropped = false;	// a band, not the whole page, was read
            for(int turn : which) {
                rdoc::Image candidate = turn ? rdoc::Turn(tried, turn) : tried;
                cropped = cropped || candidate.Height() > kSampleRows;
                long confirmed = -1, letters = 0;
                if(!sampleReadability(candidate, name, whole, confirmed, letters)) {
                    confirmed = -1;
                    if(debug)
                        fprintf(stderr, "geometry: turn %d%s: not recognized\n", turn, whole ? " (whole page)" : "");
                } else if(debug)
                    fprintf(stderr, "geometry: turn %d%s: score %ld, %ld letters\n",
                            turn, whole ? " (whole page)" : "", confirmed, letters);
                score[turn] = confirmed;
                mostLetters = std::max(mostLetters, letters);
                // upright text, plainly: no need to try the rest
                if(turn == 0 && confirmed >= kSureLetters && confirmed * 8 >= letters)
                    return;
            }
            if(mostLetters >= kSampleLetters || !cropped)
                return;	// enough to go by, or the band was the whole page
        }
    };
    trial(turns);
    auto bestTurn = [&] {
        int b = 0;
        for(const auto &ts : score)
            if(ts.second > score[b])
                b = ts.first;
        return b;
    };
    // nothing readable either way up: it may lie on its side after all
    if(!sideways && score[bestTurn()] < kTurnLetters && !score.count(90))
        trial({90, 270});
    // the upright reading failed (the recognizer died on the band): the
    // whole page upright; failing again, it is no sign the page is upside
    // down, and a reading upside down has to be plainly text to turn it
    if(score[0] < 0) {
        long confirmed = -1, letters = 0;
        if(sampleReadability(tried, name, true, confirmed, letters))
            score[0] = confirmed;
        if(debug)
            fprintf(stderr, "geometry: turn 0 (whole page, again): score %ld\n", score[0]);
    }
    const bool uprightFailed = score[0] < 0;
    int best = bestTurn();
    long bestScore = score[best], upright = std::max(0L, score[0]);
    // a few confirmed words are chance: a page with little text stays as it is
    // a quarter turn has to win more plainly: a table read sideways gives
    // a few words by chance
    bool quarter = best == 90 || best == 270;
    if(best && bestScore >= (quarter ? 2 : 1) * kTurnLetters
       && bestScore >= (quarter ? 3 : 2) * upright && (quarter || !uprightFailed || bestScore >= kSureLetters)) {
        img = rdoc::Turn(img, best);
        snprintf(note, sizeof note, "%sturned %d degrees", done.empty() ? "" : ", ", best);
        done += note;
    }
}

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
// (declared here: <windows.h> clashes with the compat types)
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int);

// Windows: files are opened in binary mode, as on other systems (the recognizer's
// data files are binary, the output is written byte for byte); the console shows
// UTF-8. The manifest (cuneiform.manifest) makes UTF-8 the code page of the
// file names and of argv.
static void windowsSetup() {
    _set_fmode(_O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stdin), _O_BINARY);
    SetConsoleOutputCP(65001);
}
#endif

int main(int argc, char **argv) {
#ifdef _WIN32
    windowsSetup();
#endif
    vector<string> infiles;
    int langcode = -1;	// -1: found by reading (-l auto)
    Languages languages;	// -l A+B: the others
    Bool32 dotmatrix = FALSE;
    Bool32 fax = FALSE;
    Bool32 onecolumn = FALSE;
    Bool32 keepLines = FALSE;
    bool table = false;	// --table: each page is one table
    vector<Zone> zones;	// --zones
    string savePrefix;	// --save-pages
    bool prepareOnly = false;	// --prepare-only: the pages saved, not read
    bool charConfs = false;	// --char-confs
    size_t jobs = 1;	// --jobs: pages read at once
    int binarize = BinarizeDefault;	// --binarize
    double upscale = 0;	// --upscale: grey and colour pages enlarged by it; 0 auto
    int photoMode = -1;	// --photo: 1 on, 0 off, -1 auto (camera JPEG files)
    const char *defaultnamestem = "cuneiform-out.";
    string outfilename;
    string pagespec;
    rdoc::ImageFile::Options openOptions;
    Geometry geometry;
    int32_t outputformat = PUMA_TOTEXT;

    for(int i=1; i<argc; i++)
        if(strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-V") == 0) {
            cout << "cuneiform " << CF_VERSION << "\n";
            return 0;
        }
    cout << "Cuneiform for Linux " << CF_VERSION << "\n";
    if(argc == 1) {
        print_usage(argv[0]);
        return 0;
    }
    for(int i=1; i<argc && strcmp(argv[i], "--") != 0; i++)
        if(strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    bool formatGiven = false;
    bool optionsDone = false;	// after "--" every argument is a file

    /* Parsing command line parameters. */
    for(int i=1; i<argc; i++) {
        if(optionsDone) {
            infiles.push_back(argv[i]);
        } else if(strcmp(argv[i], "--") == 0) {
            optionsDone = true;
        /* Changing language. */
        } else if(strcmp(argv[i], "-l") == 0) {
            langcode = -2;
            if(++i >= argc) {
                cout << supported_languages();
                return 1;
            }
            if(strcmp(argv[i], "auto") == 0)
                langcode = -1;
            else if(parse_languages(argv[i], languages))
                langcode = languages.main;
            if(langcode == -2) {
                cerr << "Unknown language " << argv[i] << ".\n";
                cerr << supported_languages();
                return 1;
            }
        } else if(strcmp(argv[i], "-f") == 0) {
            outputformat = -1;
            if(++i >= argc) {
                cout << supported_formats();
                return 1;
            }
            for(int j=0; formats[j].puma_number >= 0; j++) {
                if(strcmp(formats[j].name, argv[i]) == 0) {
                    outputformat = formats[j].puma_number;
                    break;
                }
            }
            if(outputformat == -1) {
                cerr << "Unknown format " << argv[i] << ".\n";
                cerr << supported_formats();
                return 1;
            }
            formatGiven = true;
        } else if(strcmp(argv[i], "-o") == 0) {
            if(++i >= argc) {
                cerr << "Missing output file name.\n";
                return 1;
            }
            outfilename = argv[i];
        } else if(strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--pages") == 0) {
            if(++i >= argc) {
                cerr << "Missing page list.\n";
                return 1;
            }
            pagespec = argv[i];
        } else if(strcmp(argv[i], "-j") == 0 || strcmp(argv[i], "--jobs") == 0) {
            const char *v = ++i < argc ? argv[i] : "";
            char *end = nullptr;
            long n = strcmp(v, "auto") == 0 ? std::max(1L, std::min((long)std::thread::hardware_concurrency(), kMaxJobs))
                : strtol(v, &end, 10);
            if(n < 1 || n > kMaxJobs || (end && *end)) {
                cerr << "--jobs takes auto or a number of pages from 1 to " << kMaxJobs << ".\n";
                return 1;
            }
            jobs = (size_t)n;
        } else if(strcmp(argv[i], "--dotmatrix") == 0) {
            dotmatrix = TRUE;
        } else if(strcmp(argv[i], "--fax") == 0) {
            fax = TRUE;
        } else if(strcmp(argv[i], "--singlecolumn") == 0) {
            onecolumn = TRUE;
        } else if(strcmp(argv[i], "--keep-lines") == 0) {
            keepLines = TRUE;
        } else if(strcmp(argv[i], "--table") == 0) {
            table = true;
        } else if(strcmp(argv[i], "--photo") == 0) {
            if(++i >= argc || (strcmp(argv[i], "auto") && strcmp(argv[i], "on") && strcmp(argv[i], "off"))) {
                cerr << "--photo takes auto, on or off.\n";
                return 1;
            }
            photoMode = strcmp(argv[i], "on") == 0 ? 1 : strcmp(argv[i], "off") == 0 ? 0 : -1;
        } else if(strcmp(argv[i], "--upscale") == 0) {
            upscale = ++i >= argc ? -1 : strcmp(argv[i], "auto") == 0 ? 0 : strcmp(argv[i], "off") == 0 ? 1 : atof(argv[i]);
            if(upscale != 0 && (upscale < 1 || upscale > 4)) {
                cerr << "--upscale takes auto, off or a factor from 1 to 4.\n";
                return 1;
            }
        } else if(strcmp(argv[i], "--binarize") == 0) {
            binarize = ++i < argc ? binarizeMethod(argv[i]) : -1;
            if(binarize < 0) {
                cerr << "--binarize takes auto, otsu, sauvola, paper or kronrod (builtin).\n";
                return 1;
            }
        } else if(strcmp(argv[i], "--char-confs") == 0) {
            charConfs = true;
        } else if(strcmp(argv[i], "--save-pages") == 0) {
            if(++i >= argc || !argv[i][0]) {
                cerr << "--save-pages needs the start of the file names (pages/scan gives pages/scan-001.png).\n";
                return 1;
            }
            savePrefix = argv[i];
        } else if(strcmp(argv[i], "--prepare-only") == 0) {
            prepareOnly = true;
        } else if(strcmp(argv[i], "--zones") == 0) {
            string why;
            if(++i >= argc) {
                cerr << "--zones needs a file.\n";
                return 1;
            }
            if(!read_zones(argv[i], zones, why)) {
                cerr << why << "\n";
                return 1;
            }
        } else if(strcmp(argv[i], "--deskew") == 0 || strcmp(argv[i], "--orientation") == 0) {
            bool deskew = argv[i][2] == 'd';
            bool on = ++i < argc && deskew && strcmp(argv[i], "on") == 0;
            if(i >= argc || (strcmp(argv[i], "auto") != 0 && strcmp(argv[i], "off") != 0 && !on)) {
                cerr << (deskew ? "--deskew takes auto, on or off.\n" : "--orientation takes auto or off.\n");
                return 1;
            }
            (deskew ? geometry.deskew : geometry.orientation) = strcmp(argv[i], "off") != 0;
            if(deskew)
                geometry.deskewAll = on;
        } else if(strcmp(argv[i], "--rotate") == 0) {
            int r = ++i < argc ? atoi(argv[i]) : -1;
            if(r != 0 && r != 90 && r != 180 && r != 270) {
                cerr << "--rotate takes 0, 90, 180 or 270 (degrees clockwise).\n";
                return 1;
            }
            geometry.rotate = r;
        } else if(strcmp(argv[i], "--pdf-decoder") == 0) {
            if(++i >= argc) {
                cerr << "Missing PDF decoder (builtin, pymupdf or auto).\n";
                return 1;
            }
            if(strcmp(argv[i], "builtin") == 0)
                openOptions.pdf = rdoc::ImageFile::PdfDecoder::Builtin;
            else if(strcmp(argv[i], "pymupdf") == 0)
                openOptions.pdf = rdoc::ImageFile::PdfDecoder::PyMuPdf;
            else if(strcmp(argv[i], "auto") == 0)
                openOptions.pdf = rdoc::ImageFile::PdfDecoder::Auto;
            else {
                cerr << "Unknown PDF decoder " << argv[i] << " (builtin, pymupdf or auto).\n";
                return 1;
            }
        } else if(strcmp(argv[i], "--pdf-dpi") == 0) {
            if(++i >= argc || atoi(argv[i]) < 72 || atoi(argv[i]) > 1200) {
                cerr << "--pdf-dpi needs a resolution from 72 to 1200.\n";
                return 1;
            }
            openOptions.pdfDpi = atoi(argv[i]);
        } else if(argv[i][0] == '-' && argv[i][1]) {
            cerr << "Unknown option " << argv[i] << " (" << "cuneiform --help lists them).\n";
            return 1;
        } else {
        /* No switches: an input file. */
        infiles.push_back(argv[i]);
        }
    }

    // -o book.tex without -f: the format of the extension
    if(!formatGiven && !outfilename.empty()) {
        int32_t f = format_of_file_name(outfilename);
        if(f >= 0) {
            outputformat = f;
            if(f != PUMA_TOTEXT)
                cout << "Format " << format_name(f) << " (from the name " << outfilename << ").\n";
        } else
            cout << "Format text (" << outfilename << " does not name a format: -f gives one).\n";
    }

    if (outfilename.empty()) {
        outfilename = defaultnamestem;
        for(const formatlist *f = formats; f->puma_number >= 0; f++)
            if(f->puma_number == outputformat)
                outfilename += f->ext;
    }

    if(infiles.empty()) {
        cerr << "No input file (cuneiform --help shows how to use it).\n";
        return 1;
    }

    // pages of zones are documents of blocks: their text and HTML from them
    const bool docOut = is_document_format(outputformat) ||
        (!zones.empty() && (outputformat == PUMA_TOTEXT || outputformat == PUMA_TOHTML));
    if(prepareOnly && (savePrefix.empty() || !zones.empty())) {
        cerr << "--prepare-only needs --save-pages, and is for whole pages (not --zones).\n";
        return 1;
    }
    if(!zones.empty() && !docOut) {
        cerr << "--zones needs the format text, html, docx, pdf, latex, tsv or cells.\n";
        return 1;
    }
    if(table && !docOut) {
        cerr << "--table needs the format cells, tsv, docx, latex or pdf (with --zones text and html too).\n";
        return 1;
    }

    // the pages of the inputs, in order: -p selects in each file
    struct Input {
        string name;
        unique_ptr<rdoc::ImageFile> file;	// none: through ImageMagick
        size_t pageCount = 1;
        string why;	// why rdoc did not open it
        unique_ptr<mutex> reading{new mutex};	// a file gives one page at a time
    };
    vector<Input> inputs;
    vector<pair<size_t, size_t>> pages;	// input, page in it
    string err;
#ifdef USE_MAGICK
    bool magick = false;
#endif
    for(const string &name : infiles) {
        Input in;
        in.name = name;
        in.file = rdoc::ImageFile::Open(name, openOptions, err);
        if(in.file)
            in.pageCount = in.file->PageCount();
#ifdef USE_MAGICK
        else {
            in.why = err;
            if(!magick)
                Magick::InitializeMagick("");
            magick = true;
        }
#else
        else {
            cerr << err << "\n";
            return 1;
        }
#endif
        vector<size_t> sel;
        if(!parse_pages(pagespec, in.pageCount, sel)) {
            cerr << "Bad page list " << pagespec << " (" << name << " has " << in.pageCount << " pages).\n";
            return 1;
        }
        for(size_t s : sel)
            pages.emplace_back(inputs.size(), s);
        inputs.push_back(std::move(in));
    }

    if(!PUMA_Init(0, 0)) {
        cerr << "PUMA_Init failed.\n";
        return 1;
    }

    // the options, for the recognizer of this thread
    auto setOptions = [&] {
        PUMA_SetImportData(PUMA_Bool32_DotMatrix, &dotmatrix);
        PUMA_SetImportData(PUMA_Bool32_Fax100, &fax);
        PUMA_SetImportData(PUMA_Bool32_OneColumn, &onecolumn);
        PUMA_SetImportData(PUMA_Bool32_PreserveLineBreaks, &keepLines);
    };
    setOptions();

    // a page loaded was shrunk by this (1: as it is), and from this size
    struct LoadedSize {
        double shrink = 1;
        int width = 0, height = 0;
    };
    auto readPage = [&](size_t n, rdoc::Image &img, bool quiet, ostream &errs) {
        const Input &in = inputs[pages[n].first];
        lock_guard<mutex> hold(*in.reading);
        string err;
        if(in.file) {
            if(in.file->ReadPage(pages[n].second, img, err))
                return true;
            if(!quiet)
                errs << in.name << ": page " << pages[n].second + 1 << ": " << err << "\n";
            return false;
        }
#ifdef USE_MAGICK
        if(read_with_magick(in.name.c_str(), img, err))
            return true;
        if(!quiet)	// both reasons: the first often says more (a password)
            errs << in.why << "\n" << err << "\n";
        return false;
#else
        return false;
#endif
    };
    auto loadPage = [&](size_t n, rdoc::Image &img, LoadedSize &size, bool quiet, ostream &out, ostream &errs) {
        double &pageShrink = size.shrink;
        int &pageWidth = size.width, &pageHeight = size.height;
        if(!readPage(n, img, quiet, errs))
            return false;
        // a camera's JPEG: turned as its EXIF says, and made a page (--photo)
        bool photo = photoMode == 1 || (photoMode < 0 && rdoc::IsCameraPhoto(img));
        if(int turn = rdoc::ExifTurn(img)) {
            img = rdoc::Turn(img, turn);
            if(!quiet)
                out << "turned by " << turn << " degrees, as its EXIF says\n";
        }
        if(photo) {
            string done;
            img = rdoc::PreparePhoto(img, done);
            if(!quiet && !done.empty())
                out << "photo: " << done << " (--photo off reads it as it is)\n";
        }
        pageWidth = img.Width();
        pageHeight = img.Height();
        if(std::max(pageWidth, pageHeight) > maxPageSide()) {
            img = rdoc::Shrink(img, maxPageSide());
            pageShrink = (double)std::max(img.Width(), img.Height()) / std::max(pageWidth, pageHeight);
        } else if(img.Bits() != 1 && upscale != 1) {
            // --upscale auto: letters under kSmallLetters pixels high made kLetters high
            double f = upscale;
            if(f <= 0) {
                int letters = rdoc::LetterHeight(img);
                f = letters > 0 && letters < kSmallLetters ? std::min(kMaxUpscale, (double)kLetters / letters) : 1;
            }
            f = std::min(f, (double)maxPageSide() / std::max(pageWidth, pageHeight));
            if(f > 1.05) {
                img = rdoc::Enlarge(img, f);
                pageShrink = (double)std::max(img.Width(), img.Height()) / std::max(pageWidth, pageHeight);
            }
        }
        return true;
    };

    // Set the language; -l auto: by the first pages with enough text, turned
    // upright for it (the page is turned upright again after this, by its
    // language)
    if(langcode < 0 && prepareOnly && (!geometry.orientation || geometry.rotate))
        langcode = PUMA_LANG_ENGLISH;	// nothing is read, not even to tell which way up a page is
    if(langcode < 0) {
        int found = -1;
        long bestScore = -1;
        for(size_t n = 0; n < pages.size() && n < 3 && found < 0; n++) {
            rdoc::Image img;
            LoadedSize size;
            if(!loadPage(n, img, size, true, cout, cerr))
                continue;
            if(geometry.rotate)
                img = rdoc::Turn(img, geometry.rotate);
            const char *name = inputs[pages[n].first].name.c_str();
            int turn = 0;
            LanguageGuess g = detectLanguage(img, name, geometry.orientation && !geometry.rotate, turn);
            if(g.language >= 0 && g.score > bestScore) {
                found = g.language;
                bestScore = g.score;
            }
        }
        if(found >= 0) {
            langcode = found;
            cout << "Language " << language_code(langcode) << " (" << language_name(langcode)
                 << ", found by reading; -l gives it).\n";
        } else {
            langcode = PUMA_LANG_ENGLISH;
            cout << "Language eng (too little text to tell: -l gives it).\n";
        }
    }
    int32_t secondLanguage = languages.second;
    auto setLanguage = [&] {
        PUMA_SetImportData(PUMA_Word32_Language, &langcode);
        PUMA_SetImportData(PUMA_Word32_SecondLanguage, &secondLanguage);
    };
    setLanguage();

    rdoc::Document doc;
    {
        string stem = infiles[0];
        size_t slash = stem.find_last_of("/\\");
        if(slash != string::npos)
            stem.erase(0, slash + 1);
        doc.title = stem;
    }
    vector<string> parts;	// outputs of the pages, to be joined
    bool joined = pages.size() > 1 && outputformat != PUMA_TORTF && outputformat != PUMA_TOEDNATIVE && !docOut;
    geometry.binarize = !binarizeOwn(binarize);
    geometry.method = binarizeAs(binarize);
    size_t done = 0;	// pages whose results were taken
    int failed = 0;

    // What a page read gives: taken into the document in the order of the pages.
    struct PageResult {
        bool ready = false;	// the page was read, or failed
        bool ok = false;
        bool broken = false;	// PUMA_XClose failed: no more pages
        bool hasPage = false;
        rdoc::Page page;	// hasPage: for the document
        string part;	// or the file of its output
        ostringstream out, errs;	// --jobs, readAhead: what it said
        bool finished = false;	// ReadingAhead's child did the rest of the program
        int exitCode = 0;
    };

    // One page is read while its skew and the way up it lies are looked for
    // (ReadingAhead). Of several, --jobs reads some at the same time.
    const bool readAhead = pages.size() == 1 && (geometry.orientation || geometry.deskew) && !geometry.rotate && !prepareOnly
        && savePrefix.empty() && std::thread::hardware_concurrency() > 1;

    // Reads page n in the recognizer of this thread. It says what it does on
    // out and errs, and changes nothing the other pages use.
    auto processPage = [&](size_t n, PageResult &result, ostream &out, ostream &errs) {
        const Input &in = inputs[pages[n].first];
        size_t index = pages[n].second;
        const char *infilename = in.name.c_str();
        rdoc::Image img;
        LoadedSize size;
        if(!loadPage(n, img, size, false, out, errs))
            return;
        const double pageShrink = size.shrink;
        if(pages.size() > 1) {
            if(inputs.size() > 1)
                out << infilename << ": ";
            out << "Page " << index + 1 << " of " << in.pageCount << "\n";
        }

        if(pageShrink != 1) {
            if(inputs.size() > 1)
                out << infilename << ": ";
            out << (pageShrink < 1 ? "shrunk" : "enlarged") << " from " << size.width << "x" << size.height << " to " << img.Width() << "x"
                 << img.Height() << " pixels to be read (boxes are given in the pixels as loaded)\n";
        }

        // the zones of this page, in the pixels as loaded
        vector<Zone> pageZones;
        for(const Zone &z : zones)
            if(z.page == n) {
                Zone s = z;
                s.left = (int)std::lround(z.left * pageShrink);
                s.top = (int)std::lround(z.top * pageShrink);
                s.width = std::max(1, (int)std::lround(z.width * pageShrink));
                s.height = std::max(1, (int)std::lround(z.height * pageShrink));
                if(s.left < img.Width() && s.top < img.Height())
                    pageZones.push_back(s);
                else
                    errs << infilename << ": a zone of page " << n + 1 << " is outside it.\n";
            }

        if(invertDarkPage(img)) {
            if(inputs.size() > 1)
                out << infilename << ": ";
            out << "light text on a dark page: read as its negative\n";
        }

        // the zones were marked on the page as it is: not straightened or turned
        ReadingAhead ahead(readAhead);
        if(pageZones.empty()) {
            string geometryDone;
            if(!ahead.start()) {	// (the child reads the page as it is)
                normalizeGeometry(img, geometry, infilename, geometryDone);
                if(geometryDone.empty())
                    ahead.accept();
                else
                    ahead.stop();
            }
            if(ahead.finished) {
                result.finished = true;
                result.exitCode = ahead.exitCode;
                return;
            }
            if(!geometryDone.empty()) {
                if(inputs.size() > 1)
                    out << infilename << ": ";
                out << geometryDone << "\n";
            }
        }

        // grey and colour pages: made black and white here (--binarize)
        if(!binarizeOwn(binarize) && img.Bits() != 1) {
            img = rdoc::Binarize(img, binarizeAs(binarize));
        }

        // --save-pages: the page (or a zone of it, 'part') as the recognizer gets it
        char pageName[32];
        snprintf(pageName, sizeof pageName, "-%03u", (unsigned)(n + 1));
        auto savePage = [&](const rdoc::Image &image, const string &part) {
            if(savePrefix.empty())
                return;
            string why, name = savePrefix + pageName + part + ".png";
            if(rdoc::WritePng(image, name, why))
                out << "Saved " << name << "\n";
            else
                errs << why << "\n";
        };
        auto saveRead = [&](const string &part) {	// after PUMA_XOpen: what it reads
            rdoc::Image bw;
            if(!savePrefix.empty() && PUMA_XGetRecogImage(&bw))
                savePage(bw, part + "-bw");
        };

        // reads 'image' in the language(s): PUMA left open on it
        auto recognize = [&](const rdoc::Image &image) {
            // -l A+B: the page read in the other languages first, for their words
            std::vector<std::vector<PUMA_Word>> otherWords;
            for(int lang : languages.others) {
                otherWords.emplace_back();
                if(!readWords(image, infilename, lang, otherWords.back()))
                    errs << infilename << ": not read in " << language_code(lang) << ".\n";
            }
            Bool32 mendNow = languages.others.empty();	// else after the other readings' words
            if(!languages.others.empty()) {
                PUMA_SetImportData(PUMA_Word32_Language, &langcode);
                PUMA_SetImportData(PUMA_Word32_SecondLanguage, &secondLanguage);
            }
            PUMA_SetImportData(PUMA_Bool32_MendWords, &mendNow);

            if(!PUMA_XOpen(const_cast<uint8_t *>(image.dib.data()), infilename)) {
                errs << "PUMA_Xopen failed.\n";
                return false;
            }
            if(!PUMA_XFinalRecognition()) {
                errs << "PUMA_XFinalrecognition failed.\n";
                PUMA_XClose();
                return false;
            }
            for(size_t k = 0; k < otherWords.size(); k++) {
                int32_t taken = PUMA_XTakeWords(otherWords[k]);
                if(getenv("CF_DEBUG_WORDS"))
                    fprintf(stderr, "words: %d of %s\n", (int)taken, language_code(languages.others[k]));
            }
            if(!mendNow) {	// the words no reading knows, in the first language
                PUMA_XMendWords();
                Bool32 mend = TRUE;
                PUMA_SetImportData(PUMA_Bool32_MendWords, &mend);
            }
            return true;
        };

        if(!pageZones.empty()) {
            // each zone by itself (the rest of the page white), its blocks in turn
            rdoc::Page page;
            bool have = false;
            vector<rdoc::Block> blocks;
            int zoneNumber = 0;
            for(const Zone &z : pageZones) {
                string zonePart = "-z" + to_string(++zoneNumber);
                if(z.kind == Zone::kPicture) {
                    rdoc::Block b;
                    b.kind = rdoc::Block::kPicture;
                    b.picture = std::make_shared<rdoc::Picture>();
                    b.picture->image = rdoc::CropRect(img, z.left, z.top, z.width, z.height);
                    int w = b.picture->image.Width(), h = b.picture->image.Height();
                    b.picture->box = {z.left, z.top, z.left + w, z.top + h};
                    int dx = img.DpiX() > 0 ? img.DpiX() : 300, dy = img.DpiY() > 0 ? img.DpiY() : 300;
                    b.picture->widthTw = w * 1440 / dx;
                    b.picture->heightTw = h * 1440 / dy;
                    savePage(b.picture->image, zonePart);
                    blocks.push_back(std::move(b));
                    continue;
                }
                // (PUMA keeps the image it reads till it is closed)
                rdoc::Image only = rdoc::KeepRect(img, z.left, z.top, z.width, z.height);
                savePage(only, zonePart);
                if(!recognize(only))
                    continue;
                saveRead(zonePart);
                rdoc::Page part;
                bool got = PUMA_XGetDocPage(&part);
                PUMA_XClose();
                if(!got)
                    continue;
                if(z.kind == Zone::kTable)
                    rdoc::MakeOneTable(part);
                for(rdoc::Section &sec : part.sections)
                    for(rdoc::Column &col : sec.columns)
                        for(rdoc::Block &b : col.blocks)
                            blocks.push_back(std::move(b));
                if(!have) {
                    page = std::move(part);
                    have = true;
                }
            }
            if(!have) {	// pictures only
                int dx = img.DpiX() > 0 ? img.DpiX() : 300, dy = img.DpiY() > 0 ? img.DpiY() : 300;
                page.widthTw = img.Width() * 1440 / dx;
                page.heightTw = img.Height() * 1440 / dy;
                page.dpiX = dx;
                page.dpiY = dy;
            }
            page.image = img;
            page.imageWidth = img.Width();
            page.imageHeight = img.Height();
            page.sections.assign(1, rdoc::Section());
            page.sections[0].columns.assign(1, rdoc::Column());
            page.sections[0].columns[0].widthTw = std::max(1, page.widthTw - page.marginLeftTw - page.marginRightTw);
            page.sections[0].columns[0].blocks = std::move(blocks);
            if(outputformat == PUMA_TOTSV && pageShrink != 1)
                rdoc::ScaleBoxes(page, 1 / pageShrink);	// TSV gives pixels
            result.page = std::move(page);
            result.hasPage = result.ok = true;
            return;
        }

        savePage(img, "");
        if(prepareOnly) {	// the page saved as it would be read: no more
            result.ok = true;
            return;
        }
        const bool recognized = recognize(img);
        ahead.await();	// nothing was said or written before this
        if(!recognized)
            return;
        saveRead("");

        bool ok;
        if(docOut) {
            ok = result.hasPage = PUMA_XGetDocPage(&result.page);
            if(ok) {
                if(table)
                    rdoc::MakeOneTable(result.page);
                if(outputformat == PUMA_TOTSV && pageShrink != 1)
                    rdoc::ScaleBoxes(result.page, 1 / pageShrink);	// TSV gives pixels
            }
        } else if(outputformat == PUMA_TOEDNATIVE && pages.size() > 1) {
            // a file a page, named when the page's turn comes (takePage)
            const string part = pageFileName(outfilename, n);
            ok = PUMA_XSave(part.c_str(), outputformat, PUMA_CODE_UTF8);
            if(ok)
                result.part = part;
        } else if(joined) {
            const string part = pageFileName(outfilename, n);
            ok = PUMA_XSave(part.c_str(), outputformat, PUMA_CODE_UTF8);
            if(ok && outputformat == PUMA_TOHOCR && pageShrink != 1)
                scale_hocr_boxes(part, 1 / pageShrink);
            if(ok)
                result.part = part;
        } else if(done > 0) {
            // RTF: the pages go into one document (in one recognizer: no --jobs)
            ok = PUMA_Save(NULL, outfilename.c_str(), outputformat, PUMA_CODE_UTF8, TRUE);
        } else {
            ok = PUMA_XSave(outfilename.c_str(), outputformat, PUMA_CODE_UTF8);
            if(ok && outputformat == PUMA_TOHOCR && pageShrink != 1)
                scale_hocr_boxes(outfilename, 1 / pageShrink);
        }
        if(!ok) {
            errs << "PUMA_XSave failed.\n";
            PUMA_XClose();
            return;
        }
        result.ok = true;

        if(!PUMA_XClose()) {
            errs << "PUMA_XClose failed.\n";
            result.broken = true;
        }
    };

    // Takes the result of page n, the pages before it taken: false to stop.
    auto takePage = [&](size_t n, PageResult &result) {
        if(!result.ok) {
            failed++;
            return true;
        }
        if(result.hasPage)
            doc.pages.push_back(std::move(result.page));
        else if(!result.part.empty() && joined)
            parts.push_back(result.part);
        else if(!result.part.empty()) {
            // one page a file: name.cf, name-2.cf, name-3.cf, ...
            string name = outfilename;
            if(done > 0) {
                size_t dot = name.rfind('.');
                string suffix = "-" + to_string(inputs.size() > 1 ? n + 1 : pages[n].second + 1);
                name = dot == string::npos ? name + suffix : name.substr(0, dot) + suffix + name.substr(dot);
            }
            remove(name.c_str());	// (rename does not replace a file on Windows)
            if(rename(result.part.c_str(), name.c_str()) != 0) {
                cerr << "Could not write " << name << ".\n";
                failed++;
                return true;
            }
        }
        done++;
        return !result.broken;
    };

    bool stopped = false;
    if(outputformat == PUMA_TORTF && !docOut)
        jobs = 1;	// each page is added to the document the recognizer holds
    jobs = std::min(jobs, std::max<size_t>(pages.size(), 1));
#ifndef _WIN32
    // The processors the pages leave free help each page
    const size_t workers = getenv("CF_GEOMETRY_NOFORK") ? 1
        : std::max<size_t>(1, std::min<size_t>(std::thread::hardware_concurrency() / jobs, kMaxWorkers));
#else
    const size_t workers = 1;
#endif
    setWorkers(workers);
    if(jobs == 1) {
        for(size_t n = 0; n < pages.size() && !stopped; n++) {
            PageResult result;
            if(readAhead) {
                processPage(n, result, result.out, result.errs);
                if(result.finished) {
                    PUMA_Done();
                    return result.exitCode;
                }
                cout << result.out.str() << flush;
                cerr << result.errs.str() << flush;
            } else
                processPage(n, result, cout, cerr);
            stopped = !takePage(n, result);
        }
    } else {
        // --jobs: this thread and jobs - 1 more, each with a recognizer of its
        // own, take the next page not taken yet. Results wait for the pages
        // before them; whoever finishes the page waited for hands them over.
        vector<PageResult> results(pages.size());
        atomic<size_t> next{0};
        atomic<bool> stop{false};
        mutex handing;	// results, taken, and what takePage changes
        size_t taken = 0;
        auto work = [&] {
            while(!stop) {
                const size_t n = next++;
                if(n >= pages.size())
                    return;
                PageResult &mine = results[n];	// no one else's until it is ready
                processPage(n, mine, mine.out, mine.errs);
                lock_guard<mutex> hold(handing);
                mine.ready = true;
                for(; taken < results.size() && results[taken].ready && !stop; taken++) {
                    PageResult &r = results[taken];
                    cout << r.out.str() << flush;
                    cerr << r.errs.str() << flush;
                    if(!takePage(taken, r))
                        stop = true;
                    r = PageResult();
                }
            }
        };
        vector<thread> threads;
        for(size_t k = 1; k < jobs; k++)
            threads.emplace_back([&] {
                if(!PUMA_Init(0, 0)) {	// the other threads read the pages
                    lock_guard<mutex> hold(handing);
                    cerr << "PUMA_Init failed in a thread of --jobs.\n";
                    return;
                }
                setOptions();
                setLanguage();
                setWorkers(workers);
                work();
                PUMA_Done();
            });
        work();
        for(thread &t : threads)
            t.join();
        stopped = stop;
    }
    if(stopped)
        return 1;

    int rc = done > 0 ? 0 : 1;
    if(done > 0 && docOut && !prepareOnly) {
        bool ok = outputformat == PUMA_TOPDF ? rdoc::WritePdf(doc, outfilename, err)
            : outputformat == PUMA_TOTEXT ? rdoc::WriteText(doc, outfilename, err)
            : outputformat == PUMA_TOHTML ? rdoc::WriteHtml(doc, outfilename, err)
            : outputformat == PUMA_TODOCX ? rdoc::WriteDocx(doc, outfilename, err)
            : outputformat == PUMA_TOTSV ? rdoc::WriteTsv(doc, outfilename, err, charConfs)
            : outputformat == PUMA_TOCELLS ? rdoc::WriteCells(doc, outfilename, err)
            : rdoc::WriteLatex(doc, outfilename, err);
        if(!ok) {
            cerr << err << "\n";
            rc = 1;
        }
    }
    if(done > 0 && joined && !prepareOnly && !join_pages(parts, outfilename, outputformat)) {
        cerr << "Could not write " << outfilename << ".\n";
        rc = 1;
    }
    if(failed && done > 0)
        cerr << failed << " of " << pages.size() << " pages could not be recognized.\n";

    if(!PUMA_Done()) {
        cerr << "PUMA_Done failed.\n";
        return 1;
    }

    return rc;
}
