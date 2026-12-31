/*
The second pass over the lines of a page, in several threads at once.

The first pass learns the letters of the page from line to line, so it reads
the lines in their order. The second reads each line with what the first one
learnt, and takes little from the line before: its skew, its boldness, the
language of its last word (RSTR_Pass2State). So the page is cut into parts. The
first is read here; other threads, each with a recognizer of its own that is
given what the first pass learnt (RSTR_SaveLearnt), take the others one after
another. A thread guesses the state the lines before leave, reads a few of them
to come nearer, and hands over each line with the state it was read from and the
one it left. A line read from the state that is found here, when its turn comes,
is what would have been read here, and is taken; any other is read here again.
So the result does not depend on the number of threads, on their speed, or on
one of them failing. A part no one has begun when its turn comes is read here.

To make a recognizer takes longer than to read a few lines, so the threads are
started before the first pass (Pass2Helpers::prepare), wait for what it learns,
and end while the page goes on.
*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "puma.h"
#include "mpuma.h"

namespace {

struct Line
{
	CSTR_line in, out;
	int weight;		// letters, about: the time it takes
	int number;
};

int lettersOf(CSTR_line l)
{
	int n = 0;
	for(CSTR_rast r = CSTR_GetNext(CSTR_GetFirstRaster(l)); r; r = CSTR_GetNext(r))
		n++;
	return n;
}

// The lines the second pass reads, in their order. Before the first pass (begun:
// false) they have no letters yet, but the pieces the letters are made of.
std::vector<Line> linesToRead(bool begun)
{
	std::vector<Line> lines;
	const int count = CSTR_GetMaxNumber();
	for(int i = 1; i <= count; i++)
	{
		Line l = {CSTR_GetLineHandle(i, CSTR_LINVERS_MAIN), CSTR_GetLineHandle(i, CSTR_LINVERS_MAINOUT), 0, i};
		if(!l.in || (begun && !l.out))
			continue;
		l.weight = lettersOf(begun ? l.out : l.in);
		lines.push_back(l);
	}
	return lines;
}

// Whether the pass goes on. A line that fails ends it, but not the page.
enum class Read { Ok, Failed, Stopped };

Read readHere(const Line &l, size_t n, size_t count)
{
	if(!ProgressStep(2, NULL, (uint32_t)((n + 1) * 100 / count)))
		return Read::Stopped;
	if(!RSTR_Recog(l.in, l.out))
	{
		SetReturnCode_puma(RSTR_GetReturnCode());
		return Read::Failed;
	}
	return Read::Ok;
}

const int kWorkerWeight = 150;	// letters: for fewer a thread does not pay
const int kPartWeight = 60;
const int kPartsPerWorker = 3;	// lines take different times: who is done goes on with the next part
// Lines read for the state they leave: up to one as long as makes its boldness
// count whatever was before it, but not too many.
const int kLongLine = 25;
const size_t kLinesBefore = 4;
const std::chrono::seconds kWorkerTime(60);	// the recognizer can loop on a line
const std::chrono::seconds kLineTime(5);	// to end the line it is at

struct Part
{
	size_t first, last;	// lines
};

// A line of the page as the threads get it.
struct LineGiven
{
	int number = 0;		// 0: it cannot be given
	int weight = 0;
	CSTR_attr in, out;
	std::vector<uchar> inBytes, outBytes;
};

// A line as a thread hands it over.
struct LineRead
{
	enum { kWaited, kRead, kNone } is = kWaited;
	RSTR_Pass2State before, after;
	RSTR_Pass2Line used;
	CSTR_attr in, out;
	std::vector<uchar> bytes;
};

std::atomic<int> abandoned{0};

// All the threads use: one that loops may outlive the page.
struct Work
{
	PumaOptions options;
	std::string userDictionary;	// (options has the caller's pointer)
	PAGEINFO page;
	// what follows is set when the first pass has ended (ready)
	std::vector<uchar> learnt;
	std::vector<LineGiven> given;
	std::vector<Part> parts;

	std::mutex lock;	// of what follows
	std::condition_variable changed;
	std::vector<bool> begun;	// parts
	std::vector<LineRead> lines;
	bool ready = false;
	bool stop = false;
	bool left_behind = false;	// the page went on without its threads
	int wanted = 0;		// threads to start
	int left = 0;		// started ones that have not ended
	std::vector<std::thread> threads;

	// The next part no one has begun; parts.size(): none.
	size_t begin()
	{
		std::lock_guard<std::mutex> hold(lock);
		size_t p = 0;
		while(p < parts.size() && (stop || begun[p]))
			p++;
		if(p < parts.size())
			begun[p] = true;
		return p;
	}
	bool beginThis(size_t p)
	{
		std::lock_guard<std::mutex> hold(lock);
		const bool mine = !begun[p];
		begun[p] = true;
		return mine;
	}
	bool isReady()
	{
		std::lock_guard<std::mutex> hold(lock);
		return ready;
	}
	// Waits for the end of the first pass. False: the thread is not needed.
	bool waitReady()
	{
		std::unique_lock<std::mutex> hold(lock);
		changed.wait(hold, [&] { return ready || stop; });
		return !stop;
	}
	bool stopped()
	{
		std::lock_guard<std::mutex> hold(lock);
		return stop;
	}
	void hand(size_t n, LineRead &&r)
	{
		{
			std::lock_guard<std::mutex> hold(lock);
			lines[n] = std::move(r);
		}
		changed.notify_all();
	}
};

// The lines from first to last are read here again: they were not handed over.
void giveUp(Work &work, size_t first, size_t last)
{
	{
		std::lock_guard<std::mutex> hold(work.lock);
		for(size_t n = first; n < last; n++)
			if(work.lines[n].is == LineRead::kWaited)
				work.lines[n].is = LineRead::kNone;
	}
	work.changed.notify_all();
}

// Makes the recognizer of this thread like that of the page before its first pass.
bool setUp(const Work &work)
{
	puma_opt = work.options;
	puma_opt.pUserDictName = work.userDictionary.c_str();
	return SetupRecognition((int)puma_opt.nLanguage, work.page, NULL);
}

// The line for the recognizer of this thread, made when it is asked for.
bool giveLine(const LineGiven &g, Line &l)
{
	if(l.in)
		return true;
	if(!g.number)
		return false;
	l.in = CSTR_NewLine(g.number, CSTR_LINVERS_MAIN, -1);
	l.out = CSTR_NewLine(g.number, CSTR_LINVERS_MAINOUT, -1);
	CSTR_attr in = g.in, out = g.out;
	return l.in && l.out
		&& CSTR_LoadLine(l.in, g.inBytes.data(), g.inBytes.size())
		&& CSTR_LoadLine(l.out, g.outBytes.data(), g.outBytes.size())
		&& CSTR_SetLineAttr(l.in, &in) && CSTR_SetLineAttr(l.out, &out);
}

// Reads a part. The recognizer is at line 'at' (none: work.given.size()).
bool readPart(Work &work, std::vector<Line> &lines, const RSTR_Pass2State &begin, const Part &part, size_t &at)
{
	size_t n = part.first;
	if(at != n)	// else it goes on
	{
		for(size_t k = 0; n > 0 && k < kLinesBefore;)
		{
			n--;
			if(work.given[n].weight > 0)
				k++;
			if(work.given[n].weight >= kLongLine)
				break;
		}
		RSTR_Pass2State state = begin;
		for(size_t m = 0; m < n; m++)
			if(work.given[m].weight > 0)
			{
				state.line++;
				state.incline = state.pageIncline = work.given[m].in.incline;
			}
		RSTR_SetPass2State(&state);
	}
	for(; n < part.last; n++)
	{
		if(work.stopped())
			return false;
		LineRead r;
		RSTR_GetPass2State(&r.before);
		if(!giveLine(work.given[n], lines[n]) || !RSTR_Recog(lines[n].in, lines[n].out))
			return false;
		at = n + 1;
		if(n < part.first)
			continue;
		RSTR_GetPass2State(&r.after);
		RSTR_GetPass2Line(&r.used);
		CSTR_GetLineAttr(lines[n].in, &r.in);
		CSTR_GetLineAttr(lines[n].out, &r.out);
		r.is = r.used.whole && CSTR_SaveLine(lines[n].out, r.bytes) ? LineRead::kRead : LineRead::kNone;
		work.hand(n, std::move(r));
	}
	return true;
}

void help(std::shared_ptr<Work> work);

// Starts one more thread, if any is wanted. (Each takes a while to make, so they
// start one another, and the page goes on: one by one during the first pass, which
// is slower when all of them are busy beside it, and at once after it.)
void startHelper(const std::shared_ptr<Work> &work)
{
	{
		std::lock_guard<std::mutex> hold(work->lock);
		if(work->wanted == 0 || work->stop)
			return;
		work->wanted--;
		work->left++;
	}
	try
	{
		std::thread t(help, work);
		std::lock_guard<std::mutex> hold(work->lock);
		if(work->left_behind)
			t.detach();
		else
			work->threads.push_back(std::move(t));	// (there is room)
	}
	catch(const std::exception &)	// the others, or the page's thread, read the lines
	{
		std::lock_guard<std::mutex> hold(work->lock);
		work->left--;
	}
}

// A thread: takes parts and reads them while there are any.
void help(std::shared_ptr<Work> work)
{
	const bool late = work->isReady();
	if(late)
	{
		startHelper(work);
		startHelper(work);
	}
	try
	{
		const bool set = PUMA_Init(0, NULL) && setUp(*work);
		if(!late)
		{
			startHelper(work);
			if(work->isReady())
				startHelper(work);
		}
		if(set && work->waitReady()
			&& RSTR_LoadLearnt(work->learnt.data(), work->learnt.size()))
		{
			std::vector<Line> lines(work->given.size(), Line{});
			RSTR_Pass2State begin;	// as the first pass left it
			RSTR_GetPass2State(&begin);
			size_t at = lines.size() + 1;
			for(size_t p; (p = work->begin()) < work->parts.size();)
			{
				const Part &part = work->parts[p];
				bool ok = false;
				try
				{
					ok = readPart(*work, lines, begin, part, at);
				}
				catch(const std::exception &) {}
				if(!ok)
				{
					giveUp(*work, part.first, part.last);
					break;
				}
			}
		}
	}
	catch(const std::exception &) {}
	PUMA_Done();
	{
		std::lock_guard<std::mutex> hold(work->lock);
		work->left--;
	}
	work->changed.notify_all();
}

// Whether the line is what would be read here now.
bool fits(const LineRead &r, const RSTR_Pass2State &now)
{
	return RSTR_SamePass2State(&r.before, &now)
		&& (!r.used.asked || (now.thick == r.before.thick && now.bold == r.before.bold))
		&& (!r.used.askedFont || now.wordFont == r.before.wordFont)
		&& now.letters >= r.used.lettersFrom && now.letters <= r.used.lettersTo
		&& now.acceptLight >= r.used.lightFrom && now.acceptLight <= r.used.lightTo
		&& now.acceptBold >= r.used.boldFrom && now.acceptBold <= r.used.boldTo;
}

// Takes a line another thread read. False: memory failed.
bool takeLine(const Line &l, const LineRead &r, const RSTR_Pass2State &now)
{
	CSTR_attr in = r.in, out = r.out;
	RSTR_Pass2State after = r.after;
	if(!r.used.counts)
	{
		after.thick = now.thick;
		after.bold = now.bold;
		after.letters = now.letters;
	}
	if(!r.used.setsFont)
		after.wordFont = now.wordFont;
	after.acceptLight = std::max(now.acceptLight, r.used.light);
	after.acceptBold = std::min(now.acceptBold, r.used.bold);
	if(!CSTR_LoadLine(l.out, r.bytes.data(), r.bytes.size()))
		return false;
	CSTR_SetLineAttr(l.out, &out);
	CSTR_SetLineAttr(l.in, &in);
	CSTR_PackLine(l.in);
	RSTR_SetPass2State(&after);
	return true;
}

// CF_DEBUG_PASS2=check: reads here a line that fits too, and says where the
// two differ: the lines pass something on that RSTR_Pass2State does not have.
Read checkLine(const Line &l, size_t n, size_t count, const LineRead &r)
{
	const Read read = readHere(l, n, count);
	std::vector<uchar> here;
	CSTR_attr in, out;
	RSTR_Pass2State after;
	CSTR_GetLineAttr(l.in, &in);
	CSTR_GetLineAttr(l.out, &out);
	RSTR_GetPass2State(&after);
	if(!CSTR_SaveLine(l.out, here) || here.size() != r.bytes.size())
		fprintf(stderr, "pass 2: line %zu differs in its length\n", n);
	else
		for(size_t k = 0; k < here.size(); k++)
			if(here[k] != r.bytes[k])
			{
				fprintf(stderr, "pass 2: line %zu differs at byte %zu\n", n, k);
				break;
			}
	if(memcmp(&in, &r.in, sizeof in) != 0 || memcmp(&out, &r.out, sizeof out) != 0)
		fprintf(stderr, "pass 2: line %zu differs in its attributes\n", n);
	if(!RSTR_SamePass2State(&after, &r.after))
		fprintf(stderr, "pass 2: line %zu leaves another state\n", n);
	return read;
}

int weightOf(const std::vector<Line> &lines)
{
	int total = 0;
	for(const Line &l : lines)
		total += l.weight;
	return total;
}

// How many threads read the lines, this one with them: 1 if the page is
// small, or its lines take more from one another.
int threadsFor(const std::vector<Line> &lines, int total)
{
	if(puma_opt.nWorkers < 2 || total / kWorkerWeight < 2)
		return 1;
	for(const Line &l : lines)
	{
		// in a table the boldness of a cell depends on those above
		// and beside it
		CSTR_attr attr;
		CSTR_GetLineAttr(l.out ? l.out : l.in, &attr);
		if(attr.tab_number > 0 && attr.tab_column > 0)
			return 1;
	}
	return (int)std::min(puma_opt.nWorkers, (uint32_t)std::min(total / kWorkerWeight, 64));
}

// The first part, for this thread, is a fair share; the others are smaller.
std::vector<Part> divide(const std::vector<Line> &lines, int total, int threads)
{
	std::vector<Part> parts;
	const int share = total / threads, small = std::max(kPartWeight, share / kPartsPerWorker);
	size_t first = 0;
	int sum = 0;
	for(size_t n = 0; n < lines.size(); n++)
	{
		sum += lines[n].weight;
		if(sum >= (parts.empty() ? share : small) || n + 1 == lines.size())
		{
			parts.push_back({first, n + 1});
			first = n + 1;
			sum = 0;
		}
	}
	return parts;
}

PAGEINFO pageInfo()
{
	PAGEINFO page;
	memset((void *)&page, 0, sizeof page);
	GetPageInfo(puma_pg.hCPAGE, &page);
	return page;
}

}	// namespace

// The threads that help this one with a page.
class Pass2Helpers::Threads
{
public:
	~Threads() { end(); }

	// Starts them. They wait for start().
	void prepare(int threads)
	{
		end();
		work_ = std::make_shared<Work>();
		work_->options = puma_opt;
		work_->userDictionary = puma_opt.pUserDictName ? puma_opt.pUserDictName : "";
		work_->page = pageInfo();
		work_->wanted = threads - 1;
		work_->threads.reserve(threads - 1);
		startHelper(work_);
	}

	// Whether they are set up for the page as it is now.
	bool prepared() const
	{
		if(!work_)
			return false;
		const PAGEINFO page = pageInfo();
		return work_->options.nLanguage == puma_opt.nLanguage && memcmp(&work_->page, &page, sizeof page) == 0;
	}

	// The first pass has ended: gives them the lines.
	void start(const std::vector<Line> &lines, int total, int threads)
	{
		if(!prepared())
			prepare(threads);
		threads = (int)std::min((size_t)threads, work_->threads.capacity() + 1);
		RSTR_SaveLearnt(work_->learnt);
		work_->given.resize(lines.size());
		for(size_t n = 0; n < lines.size(); n++)
		{
			LineGiven &g = work_->given[n];
			g.weight = lines[n].weight;
			CSTR_GetLineAttr(lines[n].in, &g.in);
			CSTR_GetLineAttr(lines[n].out, &g.out);
			if(CSTR_SaveLine(lines[n].in, g.inBytes) && CSTR_SaveLine(lines[n].out, g.outBytes))
				g.number = lines[n].number;
		}
		work_->parts = divide(lines, total, threads);
		work_->begun.assign(work_->parts.size(), false);
		work_->begun[0] = true;
		work_->lines.resize(lines.size());
		until_ = std::chrono::steady_clock::now() + kWorkerTime;
		{
			std::lock_guard<std::mutex> hold(work_->lock);
			work_->ready = true;
		}
		work_->changed.notify_all();
		started_ = true;
		part_ = 0;
		here_ = true;
	}

	size_t threads() const { return started_ ? work_->threads.capacity() : 0; }
	size_t readHereFirst() const { return started_ ? work_->parts[0].last : 0; }

	// The line, waited for if it is being read; nullptr: it is to be read here.
	const LineRead *line(size_t n)
	{
		if(!started_)
			return nullptr;
		while(n >= work_->parts[part_].last)
		{
			part_++;
			here_ = work_->beginThis(part_);
		}
		if(here_)
			return nullptr;
		std::unique_lock<std::mutex> hold(work_->lock);
		const LineRead &r = work_->lines[n];
		if(!work_->changed.wait_until(hold, until_, [&] { return r.is != LineRead::kWaited || work_->left == 0; }))
			work_->stop = true;	// it loops: the rest is read here
		if(work_->stop)
			return nullptr;
		return r.is == LineRead::kRead ? &r : nullptr;	// (no one changes it any more)
	}

	// They are not needed any more, and end while this thread goes on.
	void stop()
	{
		if(!work_)
			return;
		{
			std::lock_guard<std::mutex> hold(work_->lock);
			work_->stop = true;
		}
		work_->changed.notify_all();
	}

	void end()
	{
		if(!work_)
			return;
		stop();
		bool ended;
		{
			std::unique_lock<std::mutex> hold(work_->lock);
			ended = work_->changed.wait_until(hold, std::chrono::steady_clock::now() + kLineTime,
				[&] { return work_->left == 0; });
			if(!ended)	// (which of them loops is not known)
			{
				abandoned += work_->left;
				work_->left_behind = true;
			}
		}
		// (a thread that ends has given those it started to the list)
		std::vector<std::thread> all;
		{
			std::lock_guard<std::mutex> hold(work_->lock);
			all.swap(work_->threads);
		}
		for(std::thread &t : all)
			if(ended)
				t.join();
			else
				t.detach();
		work_.reset();
		started_ = false;
	}

private:
	std::shared_ptr<Work> work_;
	bool started_ = false;	// they have the lines
	std::chrono::steady_clock::time_point until_;
	size_t part_ = 0;	// the one the page is at
	bool here_ = true;	// it is read here
};

Pass2Helpers::Pass2Helpers() : threads_(new Threads) {}
Pass2Helpers::~Pass2Helpers() {}

void Pass2Helpers::prepare()
{
	if(puma_opt.nWorkers < 2)
		return;
	const std::vector<Line> lines = linesToRead(false);
	const int threads = threadsFor(lines, weightOf(lines));
	if(threads > 1)
		threads_->prepare(threads);
}

PUMA_FUNC(int32_t) PUMA_GetAbandonedThreads()
{
	return abandoned;
}

Bool32 Pass2Helpers::readLines()
{
	const std::vector<Line> lines = linesToRead(true);
	const int total = weightOf(lines);
	const int threads = threadsFor(lines, total);
	const char *debug = getenv("CF_DEBUG_PASS2");
	const bool check = debug && strcmp(debug, "check") == 0;
	Threads &helpers = *threads_;
	if(threads > 1)
		helpers.start(lines, total, threads);
	Read read = Read::Ok;
	size_t taken = 0;
	for(size_t n = 0; n < lines.size() && read == Read::Ok; n++)
	{
		const LineRead *r = helpers.line(n);
		RSTR_Pass2State now;
		RSTR_GetPass2State(&now);
		if(!r || !fits(*r, now))
			read = readHere(lines[n], n, lines.size());
		else if(check)
		{
			read = checkLine(lines[n], n, lines.size(), *r);
			taken++;
		}
		else if(!ProgressStep(2, NULL, (uint32_t)((n + 1) * 100 / lines.size())))
			read = Read::Stopped;
		else if(takeLine(lines[n], *r, now))
			taken++;
		else
		{
			SetReturnCode_puma(CSTR_GetReturnCode());
			read = Read::Failed;
		}
	}
	if(debug)
		fprintf(stderr, "pass 2: %zu lines, %zu here first, %zu workers, %zu lines taken from them\n",
			lines.size(), helpers.readHereFirst(), helpers.threads(), taken);
	helpers.stop();
	return read != Read::Stopped;
}
