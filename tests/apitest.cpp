/*
 * API test: drives libcuneiform through calls the command line tool does not
 * make. Every document is recognized in one PUMA_Init session, so state left
 * over from one document shows up in the next one.
 *
 *   apitest <out-dir> <columns.bmp> <styles.bmp> <rus.bmp>
 *
 * It writes one output file per step and a log, api.log, with the return
 * value of each call. tests/regress.sh compares all of them with the
 * references. Needs CF_DATADIR, like the CLI.
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "cuneiform.h"

// Exported by libcuneiform; their prototypes are commented out in cuneiform.h.
struct ApiRect { int32_t left, top, right, bottom; };
extern "C" {
PumaBool PUMA_XPageAnalysis(void);
PumaBool PUMA_XSetTemplate(ApiRect rect);
PumaBool PUMA_XGetTemplate(ApiRect *pRect);
}

static std::string out_dir;
static FILE *apilog = nullptr;

static std::vector<char> read_dib(const char *name) {
    std::vector<char> dib;
    FILE *f = fopen(name, "rb");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", name);
        exit(2);
    }
    char magic[2];
    int32_t file_size = 0;
    if (fread(magic, 1, 2, f) != 2 || magic[0] != 'B' || magic[1] != 'M' ||
        fread(&file_size, 4, 1, f) != 1) {
        fprintf(stderr, "%s is not a BMP file\n", name);
        exit(2);
    }
    // the DIB is the file without its 14-byte file header
    dib.resize(file_size - 14);
    fseek(f, 14, SEEK_SET);
    if (fread(dib.data(), 1, dib.size(), f) != dib.size()) {
        fprintf(stderr, "short read in %s\n", name);
        exit(2);
    }
    fclose(f);
    return dib;
}

static void check(const char *what, long rc) {
    fprintf(apilog, "%s: %ld\n", what, rc);
}

static std::string out(const char *name) {
    return out_dir + "/" + name;
}

static void save(const char *name, int format, int code) {
    std::string path = out(name);
    check(name, PUMA_XSave(path.c_str(), format, code));
}

// Progress callbacks. Steps are counted so that the log shows whether the
// callbacks run; cancel_after makes the step callback stop recognition.
static int starts, finishes, steps, cancel_after = -1;

static void on_start(void) { starts++; }
static void on_finish(void) { finishes++; }
static PumaBool on_step(uint32_t, const char *, uint32_t) {
    steps++;
    return cancel_after < 0 || steps <= cancel_after;
}

static void open_doc(const std::vector<char> &dib, const char *id) {
    check(id, PUMA_XOpen(const_cast<char *>(dib.data()), id));
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "usage: %s out-dir columns.bmp styles.bmp rus.bmp\n", argv[0]);
        return 2;
    }
    out_dir = argv[1];
    std::string log_name = out("api.log");
    apilog = fopen(log_name.c_str(), "wb");
    if (!apilog) {
        fprintf(stderr, "cannot write %s\n", log_name.c_str());
        return 2;
    }
    std::vector<char> columns = read_dib(argv[2]);
    std::vector<char> styles = read_dib(argv[3]);
    std::vector<char> rus = read_dib(argv[4]);

    check("init", PUMA_Init(0, nullptr));
    PUMA_SetImportData(PUMA_FNPUMA_ProgressStart, (void *)on_start);
    PUMA_SetImportData(PUMA_FNPUMA_ProgressFinish, (void *)on_finish);
    PUMA_SetImportData(PUMA_FNPUMA_ProgressStep, (void *)on_step);

    int lang = PUMA_LANG_ENGLISH;
    PUMA_SetImportData(PUMA_Word32_Language, &lang);

    // 1. Only the right column of the page, through a template rectangle.
    open_doc(columns, "columns-template");
    ApiRect rect = {1250, 230, 2300, 1900}, got = {0, 0, 0, 0};
    check("set template", PUMA_XSetTemplate(rect));
    check("get template", PUMA_XGetTemplate(&got));
    fprintf(apilog, "template: %d %d %d %d\n", got.left, got.top, got.right, got.bottom);
    check("recognize", PUMA_XFinalRecognition());
    save("api_template.txt", PUMA_TOTEXT, PUMA_CODE_UTF8);
    ApiRect full = {-1, -1, -1, -1};
    check("reset template", PUMA_XSetTemplate(full));
    check("close", PUMA_XClose());
    fprintf(apilog, "progress: %s\n", starts && finishes && steps ? "called" : "not called");

    // 2. Layout first, then recognition, without fonts, formatting or pictures.
    PumaBool off = 0, on = 1;
    uint32_t pictures = PUMA_PICTURE_NONE, format = PUMA_FORMAT_NONE;
    unsigned char unrecognized = '~';
    PUMA_SetImportData(PUMA_PumaBool32_Bold, &off);
    PUMA_SetImportData(PUMA_PumaBool32_Italic, &off);
    PUMA_SetImportData(PUMA_PumaBool32_Size, &off);
    PUMA_SetImportData(PUMA_Word32_Pictures, &pictures);
    PUMA_SetImportData(PUMA_Word32_Format, &format);
    PUMA_SetImportData(PUMA_Word8_Format, &unrecognized);
    open_doc(styles, "styles-plain");
    check("layout", PUMA_XPageAnalysis());
    check("recognize", PUMA_XFinalRecognition());
    save("api_plain.rtf", PUMA_TORTF, PUMA_CODE_UTF8);
    save("api_plain.html", PUMA_TOHTML, PUMA_CODE_UTF8);
    check("close", PUMA_XClose());

    // 3. Russian text in every single-byte code page, and into memory.
    lang = PUMA_LANG_RUSSIAN;
    PUMA_SetImportData(PUMA_Word32_Language, &lang);
    PUMA_SetImportData(PUMA_PumaBool32_Speller, &on);
    open_doc(rus, "rus-codes");
    check("recognize", PUMA_XFinalRecognition());
    save("api_rus_koi8.txt", PUMA_TOTEXT, PUMA_CODE_KOI8);
    save("api_rus_iso.txt", PUMA_TOTEXT, PUMA_CODE_ISO);
    save("api_rus_ansi.txt", PUMA_TOTEXT, PUMA_CODE_ANSI);
    save("api_rus_ascii.txt", PUMA_TOTEXT, PUMA_CODE_ASCII);
    {
        std::vector<char> mem(1 << 20);
        uint32_t n = PUMA_SaveToMemory(nullptr, PUMA_TOHTML, PUMA_CODE_UTF8,
                                       mem.data(), (uint32_t)mem.size());
        check("save to memory", n > 0);
        std::string path = out("api_rus_memory.html");
        FILE *f = fopen(path.c_str(), "wb");
        if (f) {
            fwrite(mem.data(), 1, strnlen(mem.data(), n), f);
            fclose(f);
        }
    }
    check("close", PUMA_XClose());

    // 4. Recognition cancelled from the progress callback part way through,
    //    then the same page again to show the session still works.
    lang = PUMA_LANG_ENGLISH;
    PUMA_SetImportData(PUMA_Word32_Language, &lang);
    pictures = PUMA_PICTURE_ALL;
    format = PUMA_FORMAT_ALL;
    PUMA_SetImportData(PUMA_Word32_Pictures, &pictures);
    PUMA_SetImportData(PUMA_Word32_Format, &format);
    PUMA_SetImportData(PUMA_PumaBool32_Bold, &on);
    PUMA_SetImportData(PUMA_PumaBool32_Italic, &on);
    PUMA_SetImportData(PUMA_PumaBool32_Size, &on);
    for (int cancel : {3, 12, 40}) {
        steps = 0;
        cancel_after = cancel;
        open_doc(columns, "columns-cancelled");
        check("recognize (cancelled)", PUMA_XFinalRecognition());
        check("close", PUMA_XClose());
    }
    cancel_after = -1;

    // 5. Auto-rotation and frames only, on the full page.
    format = PUMA_FORMAT_ONLY_FRAME;
    PUMA_SetImportData(PUMA_Word32_Format, &format);
    PUMA_SetImportData(PUMA_PumaBool32_AutoRotate, &on);
    open_doc(columns, "columns-frames");
    check("recognize", PUMA_XFinalRecognition());
    save("api_frames.rtf", PUMA_TORTF, PUMA_CODE_UTF8);
    save("api_frames.txt", PUMA_TOTEXT, PUMA_CODE_UTF8);
    check("close", PUMA_XClose());

    check("done", PUMA_Done());
    fclose(apilog);
    return 0;
}
