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

using namespace std;

struct langlist {
    int puma_number;
    const char *name;
};

/* Language codes according to ISO 639-2.
 */
static const langlist langs[] = {
        {PUMA_LANG_ENGLISH,   "eng"},
        {PUMA_LANG_GERMAN,    "ger"},
        {PUMA_LANG_FRENCH,    "fra"},
        {PUMA_LANG_RUSSIAN,   "rus"},
        {PUMA_LANG_SWEDISH,   "swe"},
        {PUMA_LANG_SPANISH,   "spa"},
        {PUMA_LANG_ITALIAN,   "ita"},
        {PUMA_LANG_RUSENG,    "ruseng"},
        {PUMA_LANG_UKRAINIAN, "ukr"},
        {PUMA_LANG_SERBIAN,   "srp"},
        {PUMA_LANG_CROATIAN,  "hrv"},
        {PUMA_LANG_POLISH,    "pol"},
        {PUMA_LANG_DANISH,    "dan"},
        {PUMA_LANG_PORTUGUESE,"por"},
        {PUMA_LANG_DUTCH,     "dut"},
//        {LANG_DIG,       "dig"}, // This probably means "recognize digits only".
//        {LANG_UZBEK,     "uzb"}, // These don't seem to have data files. Thus they are disabled.
//        {LANG_KAZ,       "kaz"},
//        {LANG_KAZ_ENG,   "kazeng"},
        {PUMA_LANG_CZECH,     "cze"},
        {PUMA_LANG_ROMAN,     "rum"},
        {PUMA_LANG_HUNGAR,    "hun"},
        {PUMA_LANG_BULGAR,    "bul"},
        {PUMA_LANG_SLOVENIAN, "slv"},
        {PUMA_LANG_LATVIAN,   "lav"},
        {PUMA_LANG_LITHUANIAN,"lit"},
        {PUMA_LANG_ESTONIAN,  "est"},
        {PUMA_LANG_TURKISH,   "tur"},
        {-1, NULL}
};

struct formatlist {
    int puma_number;
    const char * name;
    const char * descr;
};

static const formatlist formats[] = {
// Does not work.    {PUMA_TOTABLEDBF,   "dbf",       "DBF format"},
    {PUMA_TOHTML,       "html",      "HTML format"},
    {PUMA_TOHOCR,       "hocr",      "hOCR HTML format"},
    {PUMA_TOEDNATIVE,   "native",    "Cuneiform 2000 format"},
    {PUMA_TORTF,        "rtf",       "RTF format"},
    {PUMA_TOSMARTTEXT,  "smarttext", "plain text with TeX paragraphs"},
    {PUMA_TOTEXT,       "text",      "plain text"},
    {PUMA_TOPDF,        "pdf",       "searchable PDF: the page images with the text over them"},
    {PUMA_TODOCX,       "docx",      "Word document (Office Open XML)"},
    {PUMA_TOLATEX,      "latex",     "LaTeX document (pictures go to <name>_files/)"},
    {PUMA_TOTSV,        "tsv",       "words with boxes and confidence, as Tesseract's TSV"},
// Table code is missing. {PUMA_TOTABLETXT,   "tabletxt",  ""},
    {-1, NULL}
};


static string supported_languages() {
    ostringstream os;
    os << "Supported languages:";
    for(const langlist *l = langs; l->puma_number >= 0; l++)
        os << " " << l->name;
    os << ".\n";
    return os.str();
}

static string supported_formats() {
    ostringstream os;
    os << "Supported formats:\n";
    for(const formatlist * f = formats; f->puma_number >= 0; f++)
        os << "    " << setiosflags(ios::left) << setw(12) << f->name << " " << f->descr << "\n";
    return os.str();
}

#ifdef USE_MAGICK
#include <Magick++.h>

// Formats rdoc does not read, through ImageMagick: one page.
static bool read_with_magick(const char *fname, rdoc::Image &img) {
    Magick::Blob blob;
    try {
        Magick::Image image(fname);
        // Cuneiform seems to have problems with non-bitmap images.
        if(image.type() != Magick::BilevelType) {
            if(image.totalColors() > 2)
                image.monochrome();
            image.type(Magick::BilevelType);
        }
        image.write(&blob, "DIB");
    } catch(Magick::Exception &error_) {
        cerr << error_.what() << "\n";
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

static bool is_document_format(int32_t f) {
    return f == PUMA_TOPDF || f == PUMA_TODOCX || f == PUMA_TOLATEX || f == PUMA_TOTSV;
}

static string read_text_file(const string &name) {
    ifstream f(name, ios::binary);
    return string(istreambuf_iterator<char>(f), istreambuf_iterator<char>());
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

int main(int argc, char **argv) {
    vector<string> infiles;
    int langcode = PUMA_LANG_ENGLISH;
    // By default recognize plain english text
    Bool32 dotmatrix = FALSE;
    Bool32 fax = FALSE;
    Bool32 onecolumn = FALSE;
    const char *defaultnamestem = "cuneiform-out.";
    string outfilename;
    string pagespec;
    rdoc::ImageFile::Options openOptions;
    int32_t outputformat = PUMA_TOTEXT;

    for(int i=1; i<argc; i++)
        if(strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-V") == 0) {
            cout << "cuneiform " << CF_VERSION << "\n";
            return 0;
        }
    cout << "Cuneiform for Linux " << CF_VERSION << "\n";

    /* Parsing command line parameters. */
    for(int i=1; i<argc; i++) {
        /* Changing language. */
        if(strcmp(argv[i], "-l") == 0) {
            langcode = -1;
            if(++i >= argc) {
                cout << supported_languages();
                return 1;
            }
            for(int j=0; langs[j].puma_number >= 0; j++) {
                if(strcmp(langs[j].name, argv[i]) == 0) {
                    langcode = langs[j].puma_number;
                    break;
                }
            }
            if(langcode == -1) {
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
        } else if(strcmp(argv[i], "--dotmatrix") == 0) {
            dotmatrix = TRUE;
        } else if(strcmp(argv[i], "--fax") == 0) {
            fax = TRUE;
        } else if(strcmp(argv[i], "--singlecolumn") == 0) {
            onecolumn = TRUE;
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
        } else {
        /* No switches: an input file. */
        infiles.push_back(argv[i]);
        }
    }

    if (outfilename.empty()) {
        outfilename = defaultnamestem;
        switch (outputformat) {
            case PUMA_TOHOCR:
            case PUMA_TOHTML:
                outfilename += "html";
                break;

            case PUMA_TORTF:
                outfilename += "rtf";
                break;

            case PUMA_TOTEXT:
            case PUMA_TOSMARTTEXT:
            case PUMA_TOTABLETXT:
                outfilename += "txt";
                break;

            case PUMA_TOEDNATIVE:
                outfilename += "cf";
                break;

            case PUMA_TOTABLEDBF:
                outfilename += "dbf";
                break;

            case PUMA_TOPDF:
                outfilename += "pdf";
                break;

            case PUMA_TODOCX:
                outfilename += "docx";
                break;

            case PUMA_TOLATEX:
                outfilename += "tex";
                break;

            case PUMA_TOTSV:
                outfilename += "tsv";
                break;

            default:
                outfilename += "buginprogram";
                break;
        }
    }

    if(infiles.empty()) {
        cout << "Usage: " << argv[0] << " [-l languagename -f format --dotmatrix --fax --singlecolumn"
             << " -p pages --pdf-decoder builtin|pymupdf|auto --pdf-dpi N -o result_file] imagefile...\n"
             << "Image files: " << rdoc::InputFormats()
#ifdef USE_MAGICK
             << " and what ImageMagick reads"
#endif
             << "; files of several pages, and several files, give one result.\n"
             << "Pages (-p) are numbered from 1, as in 1,3-5,8-, in each file.\n"
             << "--version (-V) prints the version.\n"
             << "PDF files are read by Cuneiform's reader (builtin: pages with a scanned image), by PyMuPDF\n"
             << "(pymupdf: every page, rendered; pages without an image at --pdf-dpi, 300 by default), or by\n"
             << "the reader with PyMuPDF for the rest (auto). PyMuPDF runs in python3, or in $CF_PYTHON.\n";
        return 0;
    }

    // the pages of the inputs, in order: -p selects in each file
    struct Input {
        string name;
        unique_ptr<rdoc::ImageFile> file;	// none: through ImageMagick
        size_t pageCount = 1;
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
        else if(!magick) {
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

    // Set the language.
    PUMA_SetImportData(PUMA_Word32_Language, &langcode);
    PUMA_SetImportData(PUMA_Bool32_DotMatrix, &dotmatrix);
    PUMA_SetImportData(PUMA_Bool32_Fax100, &fax);
    PUMA_SetImportData(PUMA_Bool32_OneColumn, &onecolumn);

    rdoc::Document doc;
    {
        string stem = infiles[0];
        size_t slash = stem.find_last_of("/\\");
        if(slash != string::npos)
            stem.erase(0, slash + 1);
        doc.title = stem;
    }
    vector<string> parts;	// outputs of the pages, to be joined
    bool joined = pages.size() > 1 && outputformat != PUMA_TORTF && !is_document_format(outputformat);
    size_t done = 0;
    int failed = 0;
    for(size_t n = 0; n < pages.size(); n++) {
        const Input &in = inputs[pages[n].first];
        size_t index = pages[n].second;
        const char *infilename = in.name.c_str();
        rdoc::Image img;
        if(in.file) {
            if(!in.file->ReadPage(index, img, err)) {
                cerr << infilename << ": page " << index + 1 << ": " << err << "\n";
                failed++;
                continue;
            }
        }
#ifdef USE_MAGICK
        else if(!read_with_magick(infilename, img)) {
            failed++;
            continue;
        }
#endif
        if(pages.size() > 1) {
            if(inputs.size() > 1)
                cout << infilename << ": ";
            cout << "Page " << index + 1 << " of " << in.pageCount << "\n";
        }

        if(!PUMA_XOpen(img.dib.data(), infilename)) {
            cerr << "PUMA_Xopen failed.\n";
            failed++;
            continue;
        }
        if(!PUMA_XFinalRecognition()) {
            cerr << "PUMA_XFinalrecognition failed.\n";
            PUMA_XClose();
            failed++;
            continue;
        }

        bool ok;
        if(is_document_format(outputformat)) {
            doc.pages.emplace_back();
            ok = PUMA_XGetDocPage(&doc.pages.back());
            if(!ok)
                doc.pages.pop_back();
        } else if(outputformat == PUMA_TOEDNATIVE && pages.size() > 1) {
            // one page a file: name-2.cf, name-3.cf, ...
            string name = outfilename;
            if(done > 0) {
                size_t dot = name.rfind('.');
                string suffix = "-" + to_string(inputs.size() > 1 ? n + 1 : index + 1);
                name = dot == string::npos ? name + suffix : name.substr(0, dot) + suffix + name.substr(dot);
            }
            ok = PUMA_XSave(name.c_str(), outputformat, PUMA_CODE_UTF8);
        } else if(joined) {
            string part = outfilename + ".page" + to_string(n + 1);
            ok = PUMA_XSave(part.c_str(), outputformat, PUMA_CODE_UTF8);
            if(ok)
                parts.push_back(part);
        } else if(done > 0) {
            // RTF: the pages go into one document
            ok = PUMA_Save(NULL, outfilename.c_str(), outputformat, PUMA_CODE_UTF8, TRUE);
        } else {
            ok = PUMA_XSave(outfilename.c_str(), outputformat, PUMA_CODE_UTF8);
        }
        if(!ok) {
            cerr << "PUMA_XSave failed.\n";
            PUMA_XClose();
            failed++;
            continue;
        }
        done++;

        if(!PUMA_XClose()) {
            cerr << "PUMA_XClose failed.\n";
            return 1;
        }
    }

    int rc = done > 0 ? 0 : 1;
    if(done > 0 && is_document_format(outputformat)) {
        bool ok = outputformat == PUMA_TOPDF ? rdoc::WritePdf(doc, outfilename, err)
            : outputformat == PUMA_TODOCX ? rdoc::WriteDocx(doc, outfilename, err)
            : outputformat == PUMA_TOTSV ? rdoc::WriteTsv(doc, outfilename, err)
            : rdoc::WriteLatex(doc, outfilename, err);
        if(!ok) {
            cerr << err << "\n";
            rc = 1;
        }
    }
    if(done > 0 && joined && !join_pages(parts, outfilename, outputformat)) {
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
