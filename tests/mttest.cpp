/*
 * Threads test: several recognizers at once, one in each thread.
 *
 *   mttest [--serial] <out-dir> <threads> <rounds> <page.bmp>...
 *
 * First one thread reads every page; what it writes is the reference. Then
 * <threads> threads start together: each makes its own recognizer
 * (PUMA_Init ... PUMA_Done) and reads all the pages <rounds> times, every
 * thread in its own order, and each text must be the reference's, byte for
 * byte. With --serial the threads run one after another (the harness and
 * repeated PUMA_Init/PUMA_Done are tested without concurrency).
 *
 * A text that differs is written to out-dir/mt_diff_<thread>_<round>_<page>.txt
 * (the reference to mt_ref_<page>.txt). Prints one line per thread and a summary; exit status 0 when every text
 * matched, 1 when one did not, 2 on bad usage or unreadable input.
 * Needs CF_DATADIR, like the CLI.
 */
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "cuneiform.h"

static std::vector<char> read_dib(const char *name) {
    std::ifstream f(name, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (s.size() < 54 || s[0] != 'B' || s[1] != 'M') {
        fprintf(stderr, "%s is not a BMP file\n", name);
        exit(2);
    }
    return std::vector<char>(s.begin() + 14, s.end());  // the DIB: no file header
}

static std::string slurp(const std::string &name) {
    std::ifstream f(name, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

struct Page {
    std::string name;
    std::vector<char> dib;
    std::string reference;
};

// One recognizer: reads pages in the order given, returns their texts.
static std::vector<std::string> recognize(std::vector<Page> &pages, const std::vector<int> &order,
                                          const std::string &tmp, std::string &error) {
    std::vector<std::string> texts(pages.size());
    if (!PUMA_Init(0, nullptr)) {
        error = "PUMA_Init failed";
        return texts;
    }
    int lang = PUMA_LANG_ENGLISH;
    PUMA_SetImportData(PUMA_Word32_Language, &lang);
    for (int i : order) {
        std::vector<char> dib = pages[i].dib;  // the recognizer may write to it
        if (!PUMA_XOpen(dib.data(), pages[i].name.c_str()) || !PUMA_XFinalRecognition() ||
            !PUMA_XSave(tmp.c_str(), PUMA_TOTEXT, PUMA_CODE_UTF8)) {
            error = "recognition failed on " + pages[i].name;
            PUMA_XClose();
            break;
        }
        PUMA_XClose();
        texts[i] = slurp(tmp);
    }
    if (!PUMA_Done() && error.empty())
        error = "PUMA_Done failed";
    remove(tmp.c_str());
    return texts;
}

int main(int argc, char **argv) {
    bool serial = argc > 1 && std::string(argv[1]) == "--serial";
    int a = serial ? 2 : 1;
    if (argc - a < 4) {
        fprintf(stderr, "usage: %s [--serial] out-dir threads rounds page.bmp...\n", argv[0]);
        return 2;
    }
    std::string out_dir = argv[a];
    int nthreads = atoi(argv[a + 1]), rounds = atoi(argv[a + 2]);
    if (nthreads < 1 || rounds < 1) {
        fprintf(stderr, "threads and rounds must be at least 1\n");
        return 2;
    }
    std::vector<Page> pages;
    for (int i = a + 3; i < argc; ++i)
        pages.push_back({argv[i], read_dib(argv[i]), ""});

    std::vector<int> straight;
    for (size_t i = 0; i < pages.size(); ++i)
        straight.push_back((int)i);
    std::string error;
    std::vector<std::string> ref;
    std::thread([&] { ref = recognize(pages, straight, out_dir + "/mt_ref.txt", error); }).join();
    if (!error.empty()) {
        fprintf(stderr, "reference: %s\n", error.c_str());
        return 1;
    }
    for (size_t i = 0; i < pages.size(); ++i) {
        pages[i].reference = ref[i];
        std::ofstream(out_dir + "/mt_ref_" + std::to_string(i) + ".txt", std::ios::binary) << ref[i];
    }

    std::atomic<int> mismatches{0}, failures{0};
    std::vector<std::string> reports(nthreads);
    auto worker = [&](int t) {
        int bad = 0, done = 0;
        std::string err, which;
        for (int r = 0; r < rounds && err.empty(); ++r) {
            std::vector<int> order;  // thread t, round r: rotated by t + r, every other round reversed
            for (size_t k = 0; k < pages.size(); ++k)
                order.push_back((int)((k + t + r) % pages.size()));
            if ((t + r) % 2)
                std::reverse(order.begin(), order.end());
            std::vector<std::string> got = recognize(
                pages, order, out_dir + "/mt_" + std::to_string(t) + ".txt", err);
            std::string orderText;
            for (int i : order)
                orderText += (orderText.empty() ? "" : " ") + std::to_string(i);
            for (size_t i = 0; i < pages.size() && err.empty(); ++i, ++done)
                if (got[i] != pages[i].reference) {
                    ++bad;
                    which += " " + pages[i].name + " (round " + std::to_string(r) + ", order " +
                             orderText + ")";
                    std::ofstream(out_dir + "/mt_diff_" + std::to_string(t) + "_" +
                                  std::to_string(r) + "_" + std::to_string(i) + ".txt",
                                  std::ios::binary) << got[i];
                }
        }
        mismatches += bad;
        if (!err.empty())
            ++failures;
        reports[t] = "thread " + std::to_string(t) + ": " + std::to_string(done) + " texts, " +
                     std::to_string(bad) + " differ" + (which.empty() ? "" : ":" + which) +
                     (err.empty() ? "" : ", " + err);
    };
    std::vector<std::thread> threads;
    for (int t = 0; t < nthreads; ++t) {
        threads.emplace_back(worker, t);
        if (serial)
            threads.back().join();
    }
    for (std::thread &th : threads)
        if (th.joinable())
            th.join();
    for (const std::string &r : reports)
        printf("%s\n", r.c_str());
    printf("%s: %d threads x %d rounds x %zu pages, %d texts differ, %d threads failed\n",
           serial ? "serial" : "concurrent", nthreads, rounds, pages.size(), mismatches.load(),
           failures.load());
    return mismatches || failures ? 1 : 0;
}
