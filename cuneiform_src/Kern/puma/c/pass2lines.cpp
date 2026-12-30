/*
The second pass over the lines of a page, in several processes at once.

The first pass learns the letters of the page from line to line, so it reads
the lines in their order. The second reads each line with what the first one
learnt, and takes little from the line before: its skew, its boldness, the
language of its last word (RSTR_Pass2State). So the page is cut into parts. The
first is read here; copies of this process (fork), which have all the first
pass learnt, take the others one after another. A copy guesses the state the
lines before leave, reads a few of them to come nearer, and hands over each line with
the state it was read from and the one it left. A line read from the state that
is found here, when its turn comes, is what would have been read here, and is
taken; any other is read here again. So the result does not depend on the
number of processes, on their speed, or on one of them failing.
*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <atomic>
#include <vector>
#ifndef _WIN32
#include <errno.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/prctl.h>
#endif
#endif

#include "puma.h"
#include "mpuma.h"

namespace {

struct Line
{
	CSTR_line in, out;
	int weight;		// letters, about: the time it takes
};

// The lines the second pass reads, in their order.
std::vector<Line> linesToRead()
{
	std::vector<Line> lines;
	const int count = CSTR_GetMaxNumber();
	for(int i = 1; i <= count; i++)
	{
		Line l = {CSTR_GetLineHandle(i, CSTR_LINVERS_MAIN), CSTR_GetLineHandle(i, CSTR_LINVERS_MAINOUT), 0};
		if(!l.in || !l.out)
			continue;
		for(CSTR_rast r = CSTR_GetNext(CSTR_GetFirstRaster(l.out)); r; r = CSTR_GetNext(r))
			l.weight++;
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

#ifndef _WIN32

const int kWorkerWeight = 150;	// letters: for fewer a process does not pay
const int kPartWeight = 60;
const int kPartsPerWorker = 3;	// lines take different times: who is done goes on with the next part
// Lines read for the state they leave: up to one as long as makes its boldness
// count whatever was before it, but not too many.
const int kLongLine = 25;
const size_t kLinesBefore = 4;
const unsigned kWorkerSeconds = 60;	// the recognizer can loop on a line

// A line as a worker hands it over; the bytes of its cells follow.
struct LineRead
{
	RSTR_Pass2State before, after;
	RSTR_Pass2Line used;
	CSTR_attr in, out;
	uint32_t size;
};

struct Part
{
	size_t first, last;	// lines
};

struct Worker
{
	uchar *bytes;	// what it writes and this process reads
	pid_t pid;
};
const size_t kWorkerBytes = sizeof(void *) > 4 ? (size_t)256 << 20 : (size_t)16 << 20;	// (taken as it is filled)

// Shared by all: the next part to take, and where each line read is.
struct Slot
{
	std::atomic<uint32_t> worker;	// + 1; 0: the line is not read
	uint32_t at;	// in its bytes, / 16
};
struct Board
{
	std::atomic<uint32_t> part;
	Slot slots[1];
};

size_t aligned(size_t n) { return (n + 15) & ~(size_t)15; }

template<class T> T *sharedMemory(size_t size)
{
	void *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	return p == MAP_FAILED ? nullptr : (T *)p;	// (zeroes)
}

// In the child: takes parts and reads them while there are any, and ends.
[[noreturn]] void work(const std::vector<Line> &lines, const std::vector<Part> &parts, Board *board,
	uint32_t number, uchar *shared)
{
	RSTR_Pass2State begin;	// as the first pass left it
	RSTR_GetPass2State(&begin);
	size_t used = 0, n = 0;
	std::vector<uchar> bytes;
	for(uint32_t p; (p = board->part++) < parts.size();)
	{
		const Part &part = parts[p];
		if(n != part.first)	// else it goes on
		{
			n = part.first;
			for(size_t k = 0; n > 0 && k < kLinesBefore;)
			{
				n--;
				if(lines[n].weight > 0)
					k++;
				if(lines[n].weight >= kLongLine)
					break;
			}
			RSTR_Pass2State state = begin;
			for(size_t m = 0; m < n; m++)
				if(lines[m].weight > 0)
				{
					CSTR_attr attr;
					CSTR_GetLineAttr(lines[m].in, &attr);
					state.line++;
					state.incline = state.pageIncline = attr.incline;
				}
			RSTR_SetPass2State(&state);
		}
		for(; n < part.last; n++)
		{
			LineRead r;
			memset((void *)&r, 0, sizeof r);
			RSTR_GetPass2State(&r.before);
			if(!RSTR_Recog(lines[n].in, lines[n].out))
				_exit(1);
			if(n < part.first)
				continue;
			RSTR_GetPass2State(&r.after);
			RSTR_GetPass2Line(&r.used);
			CSTR_GetLineAttr(lines[n].in, &r.in);
			CSTR_GetLineAttr(lines[n].out, &r.out);
			bytes.clear();
			if(!r.used.whole || !CSTR_SaveLine(lines[n].out, bytes))
				continue;	// it is read again there
			r.size = (uint32_t)bytes.size();
			if(used + aligned(sizeof r) + aligned(bytes.size()) > kWorkerBytes)
				_exit(1);
			memcpy(shared + used, &r, sizeof r);
			if(!bytes.empty())
				memcpy(shared + used + aligned(sizeof r), bytes.data(), bytes.size());
			board->slots[n].at = (uint32_t)(used / 16);
			board->slots[n].worker.store(number + 1, std::memory_order_release);
			used += aligned(sizeof r) + aligned(bytes.size());
		}
	}
	_exit(0);	// no exit handlers, no flushing
}

bool startWorker(const std::vector<Line> &lines, const std::vector<Part> &parts, Board *board, uint32_t number, Worker &w)
{
	w.bytes = sharedMemory<uchar>(kWorkerBytes);
	if(!w.bytes)
		return false;
	const pid_t parent = getpid();
	w.pid = fork();
	if(w.pid == 0)
	{
#ifdef __linux__
		// it does not outlive the thread that waits for it
		prctl(PR_SET_PDEATHSIG, SIGKILL);
#endif
		if(getppid() != parent)
			_exit(1);
		signal(SIGALRM, SIG_DFL);
		alarm(kWorkerSeconds);
		work(lines, parts, board, number, w.bytes);
	}
	if(w.pid < 0)
	{
		munmap(w.bytes, kWorkerBytes);
		return false;
	}
	return true;
}

void endWorker(const Worker &w, bool atOnce)
{
	if(atOnce)
		kill(w.pid, SIGKILL);
	int status;
	while(waitpid(w.pid, &status, 0) < 0 && errno == EINTR) {}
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

// Takes a line a worker read. False: memory failed.
bool takeLine(const Line &l, const LineRead &r, const uchar *bytes, const RSTR_Pass2State &now)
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
	if(!CSTR_LoadLine(l.out, bytes, r.size))
		return false;
	CSTR_SetLineAttr(l.out, &out);
	CSTR_SetLineAttr(l.in, &in);
	CSTR_PackLine(l.in);
	RSTR_SetPass2State(&after);
	return true;
}

// CF_DEBUG_PASS2=check: reads here a line that fits too, and says where the
// two differ: the lines pass something on that RSTR_Pass2State does not have.
Read checkLine(const Line &l, size_t n, size_t count, const LineRead &r, const uchar *bytes)
{
	const Read read = readHere(l, n, count);
	std::vector<uchar> here;
	CSTR_attr in, out;
	RSTR_Pass2State after;
	CSTR_GetLineAttr(l.in, &in);
	CSTR_GetLineAttr(l.out, &out);
	RSTR_GetPass2State(&after);
	if(!CSTR_SaveLine(l.out, here) || here.size() != r.size)
		fprintf(stderr, "pass 2: line %zu differs in its length\n", n);
	else
		for(size_t k = 0; k < here.size(); k++)
			if(here[k] != bytes[k])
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

// How many processes read the lines, this one with them: 1 if the page is
// small, or its lines take more from one another.
int processesFor(const std::vector<Line> &lines, int total)
{
	if(puma_opt.nWorkers < 2 || total / kWorkerWeight < 2)
		return 1;
	for(const Line &l : lines)
	{
		// in a table the boldness of a cell depends on those above
		// and beside it
		CSTR_attr attr;
		CSTR_GetLineAttr(l.out, &attr);
		if(attr.tab_number > 0 && attr.tab_column > 0)
			return 1;
	}
	return (int)std::min(puma_opt.nWorkers, (uint32_t)std::min(total / kWorkerWeight, 64));
}

// The first part, for this process, is a fair share; the others are smaller.
std::vector<Part> divide(const std::vector<Line> &lines, int total, int processes)
{
	std::vector<Part> parts;
	const int share = total / processes, small = std::max(kPartWeight, share / kPartsPerWorker);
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

#endif

}	// namespace

Bool32 ReadLinesPass2()
{
	const std::vector<Line> lines = linesToRead();
	Read read = Read::Ok;
	size_t n = 0;
#ifndef _WIN32
	int total = 0;
	for(const Line &l : lines)
		total += l.weight;
	const int processes = processesFor(lines, total);
	std::vector<Worker> workers;
	std::vector<Part> parts;
	const size_t boardSize = sizeof(Board) + lines.size() * sizeof(Slot);
	Board *board = processes > 1 ? sharedMemory<Board>(boardSize) : nullptr;
	const char *debug = getenv("CF_DEBUG_PASS2");
	const bool check = debug && strcmp(debug, "check") == 0;
	size_t taken = 0;
	if(board)
	{
		parts = divide(lines, total, processes);
		board->part = 1;
		for(int k = 1; k < processes; k++)
		{
			Worker w;
			if(!startWorker(lines, parts, board, (uint32_t)workers.size(), w))
				break;	// the others, or this process, read the lines
			workers.push_back(w);
		}
		if(!workers.empty())
			for(; n < parts[0].last && read == Read::Ok; n++)
				read = readHere(lines[n], n, lines.size());
		for(const Worker &w : workers)
			endWorker(w, read != Read::Ok);
		for(; !workers.empty() && n < lines.size() && read == Read::Ok; n++)
		{
			const uint32_t who = board->slots[n].worker.load(std::memory_order_acquire);
			const uchar *from = who ? workers[who - 1].bytes + (size_t)board->slots[n].at * 16 : nullptr;
			LineRead r;
			RSTR_Pass2State now;
			RSTR_GetPass2State(&now);
			if(from)
				memcpy((void *)&r, from, sizeof r);
			if(!from || !fits(r, now))
				read = readHere(lines[n], n, lines.size());
			else if(check)
			{
				read = checkLine(lines[n], n, lines.size(), r, from + aligned(sizeof r));
				taken++;
			}
			else if(!ProgressStep(2, NULL, (uint32_t)((n + 1) * 100 / lines.size())))
				read = Read::Stopped;
			else if(takeLine(lines[n], r, from + aligned(sizeof r), now))
				taken++;
			else
			{
				SetReturnCode_puma(CSTR_GetReturnCode());
				read = Read::Failed;
			}
		}
		for(const Worker &w : workers)
			munmap(w.bytes, kWorkerBytes);
		munmap(board, boardSize);
	}
	if(debug)
		fprintf(stderr, "pass 2: %zu lines, %zu here first, %zu workers, %zu lines taken from them\n",
			lines.size(), parts.empty() ? 0 : parts[0].last, workers.size(), taken);
#endif
	for(; n < lines.size() && read == Read::Ok; n++)
		read = readHere(lines[n], n, lines.size());
	return read != Read::Stopped;
}
