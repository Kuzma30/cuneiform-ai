/*
 * PDF pages rendered by PyMuPDF (the Python binding of MuPDF), for what
 * rdoc's own PDF reader does not do: pages of text or vector drawings with
 * no scanned image, encrypted files that open without a password, filters
 * and image types it lacks. A Python process renders one page to a PNM
 * file, which rdoc reads.
 *
 * A page is rendered at the resolution of its largest image, so a scan
 * keeps its pixels, else at Options::pdfDpi; in grey when every image on
 * it is grey or bilevel, else in colour.
 */

#include "rdoc_own.h"
#include <cerrno>
#include <cstdlib>
#include <mutex>
#include <map>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

namespace rdoc {

namespace {

// argv: count PDF | render PDF INDEX OUT.pnm DPI. The last line of the
// output is "OK <value>": the page count, or the resolution rendered at.
const char kScript[] = R"PY(
import sys
try:
    import pymupdf
except ImportError:
    import fitz as pymupdf
pymupdf.TOOLS.mupdf_display_errors(False)
cmd, path = sys.argv[1], sys.argv[2]
try:
    doc = pymupdf.open(path)
except Exception as e:
    sys.exit('PyMuPDF cannot open the file: %s' % e)
if doc.needs_pass and not doc.authenticate(''):
    sys.exit('the file is encrypted with a password')
if cmd == 'count':
    print('OK', doc.page_count)
    sys.exit(0)
index, out, dpi = int(sys.argv[3]), sys.argv[4], int(sys.argv[5])
page = doc[index]
best, grey = 0, True
for info in page.get_image_info():
    w, h, box = info['width'], info['height'], pymupdf.Rect(info['bbox'])
    if w <= 0 or h <= 0 or box.is_empty:
        continue
    if info.get('colorspace', 1) not in (0, 1):
        grey = False
    if w * h > best:
        best = w * h
        # pixels over points on the longer side: the image may be turned
        dpi = round(max(w, h) * 72 / max(box.width, box.height))
dpi = min(max(dpi, 72), 1200)
pix = page.get_pixmap(dpi=dpi, colorspace=pymupdf.csGRAY if grey else pymupdf.csRGB, alpha=False)
pix.save(out, output='pnm')
print('OK', dpi)
)PY";

std::string Interpreter(const std::string &python)
{
	if (!python.empty())
		return python;
	const char *env = getenv("CF_PYTHON");
	return env && *env ? env : "python3";
}

std::string TempDir()
{
#ifdef _WIN32
	char buf[MAX_PATH + 1];
	DWORD n = GetTempPathA(sizeof buf, buf);
	return n ? std::string(buf, n) : std::string(".\\");
#else
	const char *t = getenv("TMPDIR");
	return std::string(t && *t ? t : "/tmp") + "/";
#endif
}

// Runs the interpreter with the script and the arguments; its standard
// output and error go to the file 'log'. The exit status, -1 if it did not run.
int RunScript(const std::string &python, const std::vector<std::string> &args, const std::string &log,
	std::string &err)
{
	std::vector<std::string> all = {python, "-c", kScript};
	all.insert(all.end(), args.begin(), args.end());
	std::vector<char *> argv;
	for (std::string &a : all)
		argv.push_back(&a[0]);
	argv.push_back(nullptr);
#ifdef _WIN32
	(void)argv;
	(void)log;
	err = "the PyMuPDF decoder is not available on Windows";
	return -1;
#else
	pid_t pid;
#if defined(__ANDROID__) && __ANDROID_API__ < 28
	// (no posix_spawn before Android 9)
	int rc = 0;
	pid = fork();
	if (pid < 0)
		rc = errno;
	else if (pid == 0) {
		int fd = open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
		if (fd >= 0) {
			dup2(fd, 1);
			dup2(fd, 2);
			close(fd);
		}
		execvp(python.c_str(), argv.data());
		_exit(127);
	}
#else
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 1, log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
	posix_spawn_file_actions_adddup2(&actions, 1, 2);
	int rc = posix_spawnp(&pid, python.c_str(), &actions, nullptr, argv.data(), environ);
	posix_spawn_file_actions_destroy(&actions);
#endif
	if (rc != 0) {
		err = "cannot run " + python + ": " + strerror(rc);
		return -1;
	}
	int status = 0;
	while (waitpid(pid, &status, 0) < 0)
		if (errno != EINTR) {
			err = "lost the " + python + " process";
			return -1;
		}
	if (!WIFEXITED(status)) {
		err = python + " was stopped by a signal";
		return -1;
	}
	return WEXITSTATUS(status);
#endif
}

// A unique name in the temporary folder, the file made empty
std::string TempFile(const char *suffix)
{
#ifdef _WIN32
	char name[MAX_PATH + 1];
	GetTempFileNameA(TempDir().c_str(), "cf", 0, name);
	return std::string(name) + suffix;
#else
	std::string pattern = TempDir() + "cuneiform-XXXXXX" + suffix;
	int fd = mkstemps(&pattern[0], (int)strlen(suffix));
	if (fd < 0)
		return std::string();
	close(fd);
	return pattern;
#endif
}

// The script's result: the value of its "OK" line, or err from its output.
bool Call(const std::string &python, const std::vector<std::string> &args, long &value, std::string &err)
{
	std::string log = TempFile(".log");
	if (log.empty()) {
		err = "cannot make a temporary file";
		return false;
	}
	int rc = RunScript(python, args, log, err);
	Bytes out;
	std::string ignored;
	ReadWholeFile(log, out, ignored);
	remove(log.c_str());
	std::string text(out.begin(), out.end());
	if (rc < 0)
		return false;
	size_t ok = text.rfind("OK ");
	if (rc == 0 && ok != std::string::npos && (ok == 0 || text[ok - 1] == '\n')) {
		value = strtol(text.c_str() + ok + 3, nullptr, 10);
		return true;
	}
	// the last line says why (a Python traceback ends with the error)
	while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
		text.pop_back();
	size_t nl = text.rfind('\n');
	err = text.empty() ? python + " failed" : text.substr(nl == std::string::npos ? 0 : nl + 1);
	if (err.find("No module named") != std::string::npos)
		err = "PyMuPDF is not installed for " + python + " (pip install pymupdf, or set CF_PYTHON)";
	return false;
}

class PyMuPdfPages : public ImageFile
{
public:
	PyMuPdfPages(const std::string &path, const Options &o, std::unique_ptr<ImageFile> own, size_t pages)
		: path_(path), python_(Interpreter(o.python)), dpi_(o.pdfDpi > 0 ? o.pdfDpi : 300),
		  own_(std::move(own)), pages_(pages) {}
	size_t PageCount() const override { return pages_; }
	const char *Format() const override { return own_ ? "pdf" : "pdf (PyMuPDF)"; }
	bool ReadPage(size_t index, Image &image, std::string &err) override
	{
		if (index >= pages_) {
			err = "No such page";
			return false;
		}
		std::string why;
		if (own_ && index < own_->PageCount() && own_->ReadPage(index, image, why))
			return true;
		std::string pnm = TempFile(".pnm");
		if (pnm.empty()) {
			err = "cannot make a temporary file";
			return false;
		}
		long dpi = 0;
		bool ok = Call(python_, {"render", path_, std::to_string(index), pnm, std::to_string(dpi_)}, dpi, err);
		Bytes data;
		if (ok)
			ok = ReadWholeFile(pnm, data, err);
		remove(pnm.c_str());
		if (ok) {
			std::unique_ptr<ImageFile> f = OpenPnm(std::move(data), err);
			ok = f && f->ReadPage(0, image, err);
		}
		if (!ok) {
			if (!why.empty())
				err = why + "; PyMuPDF: " + err;
			return false;
		}
		SetDpi(image, (int)dpi, (int)dpi);
		return true;
	}
private:
	std::string path_, python_;
	int dpi_;
	std::unique_ptr<ImageFile> own_;	// rdoc's reader, tried first
	size_t pages_;
};

} // namespace

bool ImageFile::PyMuPdfAvailable(const std::string &python, std::string &err)
{
	// asked once for each interpreter, by whichever thread comes first
	static std::mutex lock;
	static std::map<std::string, std::string> known;	// interpreter: "" or why not
	std::string py = Interpreter(python);
	std::lock_guard<std::mutex> hold(lock);
	auto it = known.find(py);
	if (it == known.end()) {
		// with no file the script opens an empty document: "OK 0"
		long n = 0;
		std::string why;
		it = known.emplace(py, Call(py, {"count", ""}, n, why) ? std::string() : why).first;
	}
	err = it->second;
	return err.empty();
}

std::unique_ptr<ImageFile> OpenPdfWithPyMuPdf(const std::string &path, const ImageFile::Options &options,
	std::unique_ptr<ImageFile> fallback, std::string &err)
{
	std::string py = Interpreter(options.python);
	if (!ImageFile::PyMuPdfAvailable(py, err)) {
		if (fallback) {
			err.clear();
			return fallback;	// rdoc's reader alone
		}
		return nullptr;
	}
	long pages = 0;
	if (!Call(py, {"count", path}, pages, err) || pages <= 0) {
		if (fallback) {
			err.clear();
			return fallback;
		}
		if (err.empty())
			err = "the PDF file has no pages";
		return nullptr;
	}
	return std::unique_ptr<ImageFile>(new PyMuPdfPages(path, options, std::move(fallback), (size_t)pages));
}

} // namespace rdoc
