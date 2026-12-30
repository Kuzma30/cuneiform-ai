/*
 * Word lists: the words of a Hunspell dictionary next to the recognizer's
 * own dictionary (rec7*.dat).
 *
 * datafiles/words/words<lang>.dawg, built by tools/build_wordlists.py, is a
 * minimal automaton of every form of every word, in the recognizer's codes
 * for the language and in lower case (the file's own fold table says what a
 * code's lower case is). findstat() asks it when the old dictionary does not
 * know a word, and xdict_mend() mends a word it does not know with the
 * letters the recognizer mistakes for others. CF_NO_WORDLISTS=1 leaves the
 * lists out.
 *
 * Names (Hunspell's roots with a capital letter) are a list of their own, for
 * a word read with a capital and small letters only: "Київ", not "БОСХ".
 *
 * File: "CFWORDS1", uint32 edge count, uint32 root of the words, uint32 root
 * of the names (0: none), uchar fold[256], uchar base[256] (a letter with a
 * diacritic to the letter without: ł l, й и), then uint32 edges: bits 0-7
 * the letter, bit 8 a word ends after it, bit 9 the last edge of its list,
 * bits 10-31 the list of the next letters (0: none).
 */

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "spelmode.h"
#include "speldefs.h"
#include "spelfunc.h"
#include "compat_defs.h"
#include "cfcompat.h"
#include <fcntl.h>
#include <unistd.h>

thread_local extern uchar language;
void append_by_lang(int16_t lang, pchar src, pchar dst);

namespace {

const char kSign[8] = { 'C', 'F', 'W', 'O', 'R', 'D', 'S', '1' };

struct WordList {
	int lang = -2;                  // the language loaded, -2 none tried
	std::vector<uint32_t> edges;    // empty: no list
	uint32_t root = 0, names = 0;
	uchar fold[256] = {};
	uchar base[256] = {};
	uchar upper[256] = {};          // a small letter to its capital
	bool cyrillic = false;
	std::vector<uchar> variants[256];   // a small letter to the others of its base
	std::vector<uchar> alphabet;    // the small letters of the words
};

thread_local WordList list;

bool ReadAll(int fd, void *buf, size_t n) {
	char *p = static_cast<char *>(buf);
	while (n) {
		ssize_t r = read(fd, p, n);
		if (r <= 0)
			return false;
		p += r;
		n -= (size_t) r;
	}
	return true;
}

void AddOnce(std::vector<uchar> &v, uchar x) {
	for (uchar y : v)
		if (y == x)
			return;
	v.push_back(x);
}

// the small letter without a diacritic of a letter, 0 for none
uchar BaseOf(int c) {
	uchar b = list.base[c];
	return b ? list.fold[b] : 0;
}

void Prepare() {
	for (int c = 0; c < 256; c++) {
		list.upper[c] = 0;
		list.variants[c].clear();
	}
	list.alphabet.clear();
	for (int c = 1; c < 256; c++) {
		uchar f = list.fold[c];
		if (f && f != c && !list.upper[f])
			list.upper[f] = (uchar) c;
	}
	bool used[256] = {};
	for (uint32_t e : list.edges)
		used[e & 0xff] = true;
	used[0] = used[(uchar) '\''] = false;
	for (int c = 1; c < 256; c++)
		if (used[c])
			list.alphabet.push_back((uchar) c);
	// the small letters of one base: the base and the letters with a
	// diacritic on it
	for (int c = 1; c < 256; c++) {
		if (!used[c])
			continue;
		uchar b = BaseOf(c);
		for (int d = 1; d < 256; d++) {
			if (d == c || !used[d])
				continue;
			uchar bd = BaseOf(d);
			if ((b && (d == b || bd == b)) || (bd && bd == c))
				AddOnce(list.variants[c], (uchar) d);
		}
	}
}

}

/* Load the word list of the language (once per language). */
void xdict_load(int16_t lang) {
	if (list.lang == lang)
		return;
	list.lang = lang;
	list.edges.clear();
	const char *off = getenv("CF_NO_WORDLISTS");
	if (off && *off && *off != '0')
		return;

	char base[64], name[80];
	append_by_lang(lang, (pchar) "", base);
	if (!strcmp(base, "r&e"))   // Russian with English: the Russian list
		strcpy(base, "rus");
	if (!*base)                 // English has no suffix
		strcpy(base, "eng");
	snprintf(name, sizeof name, "words/words%s.dawg", base);
	list.cyrillic = !strcmp(base, "rus") || !strcmp(base, "ukr") || !strcmp(base, "ser")
			|| !strcmp(base, "bul");

	int fd = open_data_file(name, O_RDONLY | O_BINARY);
	if (fd < 0)
		return;
	char sign[8];
	uint32_t head[3];
	bool ok = ReadAll(fd, sign, sizeof sign) && !memcmp(sign, kSign, sizeof sign)
			&& ReadAll(fd, head, sizeof head) && head[0] > 1 && head[0] < (1u << 22)
			&& head[1] < head[0] && head[2] < head[0] && ReadAll(fd, list.fold, sizeof list.fold)
			&& ReadAll(fd, list.base, sizeof list.base);
	if (ok) {
		list.edges.resize(head[0]);
		ok = ReadAll(fd, list.edges.data(), head[0] * sizeof(uint32_t));
	}
	close(fd);
	if (ok) {   // every list must stay inside the file
		for (uint32_t e : list.edges)
			if ((e >> 10) >= head[0])
				ok = false;
	}
	if (!ok) {
		list.edges.clear();
		return;
	}
	list.root = head[1];
	list.names = head[2];
	Prepare();
}

/* Is the word of n codes in the list? *depth is how far it matches: the
   position of the first letter no word of the list has there, the last
   position when every letter does (as search() of the dictionary). */
static bool Find(uint32_t at, const uchar *codes, int n, int16_t *depth) {
	bool final = false;
	for (int i = 0; i < n; i++) {
		uchar c = list.fold[codes[i]];
		if (!c || !at) {
			*depth = (int16_t) i;
			return false;
		}
		for (;; at++) {
			uint32_t e = list.edges[at];
			if ((e & 0xff) == c) {
				final = (e & 0x100) != 0;
				at = e >> 10;
				break;
			}
			if (e & 0x200) {
				*depth = (int16_t) i;
				return false;
			}
		}
	}
	*depth = (int16_t)(n - 1);
	return final;
}

bool xdict_find(const uchar *codes, int n, int16_t *depth) {
	*depth = 0;
	if (list.edges.empty() || n <= 0 || n > MAX_WORD_SIZE)
		return false;
	// the cases Hunspell knows a word in: small letters, a capital first, all
	// capitals ("MoBy" is no word)
	int upper = 0, lower = 0;
	for (int i = 1; i < n; i++) {
		uchar f = codes[i] == '\'' ? 0 : list.fold[codes[i]];
		if (f && f != codes[i])
			upper++;
		else if (f)
			lower++;
	}
	if (upper && lower)
		return false;
	int16_t d = 0;
	if (Find(list.root, codes, n, &d))
		return true;
	// a capital, then small letters: a name too
	bool name = list.names && !upper && list.fold[codes[0]] && list.fold[codes[0]] != codes[0];
	if (name) {
		int16_t d2 = 0;
		if (Find(list.names, codes, n, &d2))
			return true;
		if (d2 > d)
			d = d2;
	}
	*depth = d;
	return false;
}

bool xdict_loaded(void) {
	return !list.edges.empty();
}

/* --- Mending a word ---------------------------------------------------------

   What the recognizer reads for a letter, as it reads it and what the letter
   may be (small letters, in the recognizer's codes). */

namespace {

struct Rule {
	const char *seen;
	const char *meant;
};

// a sign in a word of letters, for a letter it looks like (one costs one)
thread_local const Rule kSignsLatin[] = {
	{ "1", "il" }, { "|", "il" }, { "!", "il" }, { ">", "irltf" }, { "0", "o" },
	{ "5", "s" }, { "6", "b" }, { "8", "b" }, { "}", "j" },
};
thread_local const Rule kSignsCyrillic[] = {     // cp1251
	{ "1", "\xB3" },        // і
	{ "|", "\xB3" },
	{ "!", "\xB3" },
	{ "0", "\xEE" },        // о
	{ "3", "\xE7" },        // з
	{ "6", "\xE1" },        // б
	{ "8", "\xE2" },        // в
	{ "4", "\xF7" },        // ч
};

// letters for letters (one costs two)
thread_local const Rule kLatin[] = {
	{ "n>", "m" }, { "l>", "b" }, { "rn", "m" }, { "m", "rn" }, { "nu", "m" },
	{ "ni", "m" }, { "in", "m" }, { "ml", "nd" }, { "cl", "d" }, { "d", "cl" },
	{ "li", "h" }, { "h", "li" }, { "lh", "th" }, { "ri", "n" }, { "u", "n" },
	{ "n", "u" }, { "c", "e" }, { "e", "c" }, { "f", "t" }, { "t", "f" },
	{ "l", "i" }, { "i", "l" }, { "l", "t" }, { "t", "l" }, { "vv", "w" },
	{ "o", "a" }, { "a", "o" }, { "s", "e" }, { "y", "v" },
};
thread_local const Rule kCyrillic[] = {   // cp1251
	{ "\xED", "\xE8" },     // н и
	{ "\xE8", "\xED" },     // и н
	{ "\xEF", "\xEB" },     // п л
	{ "\xEB", "\xEF" },     // л п
	{ "\xF8", "\xF9" },     // ш щ
	{ "\xF9", "\xF8" },     // щ ш
	{ "\xF6", "\xF9" },     // ц щ
	{ "\xFB\xEF", "\xFC\xF8" },     // ып ьш
	{ "\xFC\xB3", "\xFB" }, // ьі ы
	{ "\xE5", "\xF1" },     // е с
	{ "\xF1", "\xE5" },     // с е
	{ "\xEE", "\xE0" },     // о а
	{ "\xE0", "\xEE" },     // а о
	{ "\xE3", "\xF2" },     // г т
	{ "\xF2", "\xE3" },     // т г
	{ "\xE2", "\xE5" },     // в е
};

const long kSteps = 200000;     // the most a word may cost to mend

struct Mend {
	const uchar *in;        // the word as read
	int n;
	int budget;
	int best;               // the least cost found
	int found;              // words of that cost
	std::vector<uchar> out, outFrom, bestOut, bestFrom;
	long steps;
};

bool IsLetter(uchar c) {
	return c != '\'' && list.fold[c] != 0;
}

// the list after the letter c from the list at, or ~0u
uint32_t Next(uint32_t at, uchar c, bool *final) {
	if (!at)
		return ~0u;
	for (;; at++) {
		uint32_t e = list.edges[at];
		if ((e & 0xff) == c) {
			*final = (e & 0x100) != 0;
			return e >> 10;
		}
		if (e & 0x200)
			return ~0u;
	}
}

void Walk(Mend &m, uint32_t at, int i, int cost, bool final);

// the letters s (small) for the k letters read from i on
void Take(Mend &m, uint32_t at, int i, int k, const char *s, int cost) {
	uint32_t to = at;
	bool final = false;
	size_t len = strlen(s);
	for (size_t j = 0; j < len; j++) {
		to = Next(to, (uchar) s[j], &final);
		if (to == ~0u)
			return;
	}
	for (size_t j = 0; j < len; j++) {
		m.out.push_back((uchar) s[j]);
		m.outFrom.push_back((uchar) i);
	}
	Walk(m, to, i + k, cost, final);
	m.out.resize(m.out.size() - len);
	m.outFrom.resize(m.outFrom.size() - len);
}

void Walk(Mend &m, uint32_t at, int i, int cost, bool final) {
	if (cost > m.budget || cost > m.best || ++m.steps > kSteps)
		return;
	if (i == m.n) {
		if (!final)
			return;
		if (cost < m.best) {
			m.best = cost;
			m.found = 0;
		}
		if (m.found && m.out == m.bestOut)
			return;     // the same word another way
		if (m.found++ == 0) {
			m.bestOut = m.out;
			m.bestFrom = m.outFrom;
		}
		return;
	}
	uchar c = m.in[i];
	uchar lc = c == '\'' ? c : list.fold[c];
	char one[2] = { 0, 0 };
	if (lc) {   // the letter itself, then its letters of one base
		one[0] = (char) lc;
		Take(m, at, i, 1, one, cost);
		if (lc != '\'')
			for (uchar v : list.variants[lc]) {
				one[0] = (char) v;
				Take(m, at, i, 1, one, cost + 1);
			}
	} else if (c == '~') {  // a letter not known: any
		for (uchar v : list.alphabet) {
			one[0] = (char) v;
			Take(m, at, i, 1, one, cost + 1);
		}
	} else {    // a sign: the letters that look like it
		const Rule *signs = list.cyrillic ? kSignsCyrillic : kSignsLatin;
		size_t count = list.cyrillic ? sizeof kSignsCyrillic / sizeof *kSignsCyrillic
				: sizeof kSignsLatin / sizeof *kSignsLatin;
		for (size_t r = 0; r < count; r++)
			if (signs[r].seen[0] == (char) c)
				for (const char *p = signs[r].meant; *p; p++) {
					one[0] = *p;
					Take(m, at, i, 1, one, cost + 1);
				}
	}
	const Rule *rules = list.cyrillic ? kCyrillic : kLatin;
	size_t count = list.cyrillic ? sizeof kCyrillic / sizeof *kCyrillic : sizeof kLatin / sizeof *kLatin;
	for (size_t r = 0; r < count; r++) {
		size_t k = strlen(rules[r].seen);
		if ((int) k > m.n - i)
			continue;
		bool match = true;
		for (size_t j = 0; j < k && match; j++) {
			uchar x = m.in[i + j];
			match = (list.fold[x] ? list.fold[x] : x) == (uchar) rules[r].seen[j];
		}
		if (match)
			Take(m, at, i, (int) k, rules[r].meant, cost + 2);
	}
}

}

/* Mend a word of n codes the dictionaries do not know: the one word of the
   list with the fewest letters changed for letters the recognizer mistakes
   for them, if there is one; out gets it (in the case of the word), from[k]
   the position in the word of the letter out[k] came from. */
bool xdict_mend(const uchar *in, int n, uchar *out, int *outn, int *from) {
	if (list.edges.empty() || n < 3 || n > MAX_WORD_SIZE - 1)
		return false;
	int letters = 0, signs = 0, upper = 0;
	for (int i = 0; i < n; i++) {
		if (IsLetter(in[i])) {
			letters++;
			upper += list.fold[in[i]] != in[i];
		} else if (in[i] != '\'')
			signs++;
	}
	// a sign among two letters is too little to tell the word ("~si" of
	// "~si ned" is no "psi")
	if (letters < 2 || (signs && letters < 3) || signs * 2 > n)
		return false;
	Mend m;
	m.in = in;
	m.n = n;
	m.budget = n >= 5 ? 3 : 2;
	if (signs + 1 > m.budget)
		m.budget = signs + 1 > 4 ? 4 : signs + 1;
	m.best = m.budget + 1;
	m.found = 0;
	m.steps = 0;
	Walk(m, list.root, 0, 0, false);
	if (m.found != 1 || m.best == 0 || m.steps > kSteps)
		return false;
	// the case: as the letter read; for a sign, a capital in a word of capitals
	bool capitals = letters >= 2 && upper == letters;
	size_t len = m.bestOut.size();
	for (size_t k = 0; k < len; k++) {
		uchar c = m.bestOut[k];
		uchar seen = in[m.bestFrom[k]];
		bool up = IsLetter(seen) ? list.fold[seen] != seen : capitals;
		out[k] = up && list.upper[c] ? list.upper[c] : c;
		from[k] = m.bestFrom[k];
	}
	*outn = (int) len;
	return true;
}
