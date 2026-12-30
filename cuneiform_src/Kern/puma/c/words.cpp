/*
 * The words of the recognized page as a whole:
 *  - a page read in several languages takes each word from the reading the
 *    dictionary, or else the recognizer, is surer of (PUMA_XTakeWords);
 *  - a page read in a Cyrillic language with English has the letters of a
 *    word in one alphabet: Latin and Cyrillic letters that look the same
 *    (o and о, e and е, ...) are those of the alphabet of the word's other
 *    letters (UnifyScripts);
 *  - a word the dictionaries do not know is mended with the word lists
 *    (MendWords).
 */

#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>

#include "puma.h"
#include "mpuma.h"
#include "ced.h"
#include "crling.h"

namespace {

bool IsLatin(uchar c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

// the letters of the Cyrillic code page (1251)
bool IsCyrillic(uchar c)
{
	static const uchar extra[] = {0x80, 0x81, 0x83, 0x8A, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x9A, 0x9C, 0x9D,
		0x9E, 0x9F, 0xA1, 0xA2, 0xA3, 0xA5, 0xA8, 0xAA, 0xAF, 0xB2, 0xB3, 0xB4, 0xB8, 0xBA, 0xBC, 0xBF};
	return c >= 0xC0 || memchr(extra, c, sizeof extra) != nullptr;
}

// letters of any code page of the recognizer (1250, 1251, 1252, 1254, 1257)
bool IsLetter(uchar c)
{
	if (c < 0x80)
		return IsLatin(c) || (c >= '0' && c <= '9');
	static const uchar extra[] = {0x8A, 0x8C, 0x8D, 0x8E, 0x8F, 0x9A, 0x9C, 0x9D, 0x9E, 0x9F, 0xAA, 0xAF,
		0xB3, 0xB9, 0xBA, 0xBC, 0xBE, 0xBF};
	return c >= 0xC0 || IsCyrillic(c) || memchr(extra, c, sizeof extra) != nullptr;
}

bool IsCyrillicLanguage(long lang)
{
	return lang == PUMA_LANG_RUSSIAN || lang == PUMA_LANG_UKRAINIAN || lang == PUMA_LANG_SERBIAN ||
		lang == PUMA_LANG_BULGAR || lang == PUMA_LANG_RUSENG;
}

// Latin letters and the Cyrillic (1251) ones that look the same
struct Twin { uchar latin, cyrillic; };
const Twin kTwins[] = {
	{'A', 0xC0}, {'B', 0xC2}, {'C', 0xD1}, {'E', 0xC5}, {'H', 0xCD}, {'K', 0xCA}, {'M', 0xCC},
	{'O', 0xCE}, {'P', 0xD0}, {'T', 0xD2}, {'X', 0xD5}, {'Y', 0xD3},
	{'a', 0xE0}, {'c', 0xF1}, {'e', 0xE5}, {'o', 0xEE}, {'p', 0xF0}, {'x', 0xF5}, {'y', 0xF3},
	{'I', 0xB2}, {'i', 0xB3},	// Ukrainian (Belarusian) only
	{'J', 0xA3}, {'j', 0xBC},	// Serbian only
};

bool TwinAllowed(const Twin &t, long cyrLang)
{
	if (t.latin == 'I' || t.latin == 'i')
		return cyrLang == PUMA_LANG_UKRAINIAN;
	if (t.latin == 'J' || t.latin == 'j')
		return cyrLang == PUMA_LANG_SERBIAN;
	return true;
}

// the Cyrillic twin of a Latin letter, the Latin one of a Cyrillic letter; 0 none
uchar CyrillicTwin(uchar c, long cyrLang)
{
	for (const Twin &t : kTwins)
		if (t.latin == c && TwinAllowed(t, cyrLang))
			return t.cyrillic;
	return 0;
}

uchar LatinTwin(uchar c)
{
	for (const Twin &t : kTwins)
		if (t.cyrillic == c)
			return t.latin;
	return 0;
}

bool IsUpper(uchar c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDF);
}

// the letters of a word without the punctuation round it: [begin, end)
void Core(const std::vector<CED_WordLetter> &w, size_t &begin, size_t &end)
{
	begin = 0;
	end = w.size();
	while (begin < end && !IsLetter(w[begin].code))
		begin++;
	while (end > begin && !IsLetter(w[end - 1].code))
		end--;
}

// Gives a word with letters of both alphabets those of the alphabet only
// its other letters are of; and a 0 or a 1 among them the letter it stands
// for. TRUE if it changed.
bool UnifyWord(std::vector<CED_WordLetter> &w, long cyrLang)
{
	size_t b, e;
	Core(w, b, e);
	int cyr = 0, lat = 0, twins = 0, letters = 0, digits = 0, others = 0;
	int cyrLetterLang = -1, latLetterLang = -1;
	for (size_t i = b; i < e; i++) {
		uchar c = w[i].code;
		if (c == '0' || c == '1')
			digits++;
		else if (c >= '0' && c <= '9')
			others++;
		else if (IsLatin(c)) {
			letters++;
			if (CyrillicTwin(c, cyrLang))
				twins++;
			else {
				lat++;
				latLetterLang = w[i].lang;
			}
		} else if (IsCyrillic(c)) {
			letters++;
			if (LatinTwin(c))
				twins++;
			else {
				cyr++;
				cyrLetterLang = w[i].lang;
			}
		}
	}
	if ((cyr > 0) == (lat > 0))
		return false;	// one alphabet only by its look, or a jumble
	bool toCyrillic = cyr > 0;
	int lang = toCyrillic ? cyrLetterLang : latLetterLang;
	// the digits: in a word of letters, of no other digits
	bool digitsToo = digits > 0 && others == 0 && letters >= 2 && digits <= letters;
	bool changed = false;
	for (size_t i = b; i < e; i++) {
		CED_WordLetter &l = w[i];
		uchar c = l.code, to = 0;
		if (toCyrillic && IsLatin(c))
			to = CyrillicTwin(c, cyrLang);
		else if (!toCyrillic && IsCyrillic(c))
			to = LatinTwin(c);
		else if (digitsToo && (c == '0' || c == '1')) {
			// as big as the letters next to it
			bool upper = true;
			for (size_t k = b; k < e; k++)
				if (k != i && IsLetter(w[k].code) && !(w[k].code >= '0' && w[k].code <= '9') && !IsUpper(w[k].code))
					upper = false;
			if (c == '0')
				to = toCyrillic ? (upper ? 0xCE : 0xEE) : (upper ? 'O' : 'o');
			else if (!toCyrillic)
				to = upper ? 'I' : 'l';
			else if (cyrLang == PUMA_LANG_UKRAINIAN)
				to = upper ? 0xB2 : 0xB3;
		}
		if (to && to != c) {
			l.code = to;
			l.lang = lang;
			changed = true;
		}
	}
	return changed;
}

enum class Script { None, Latin, Cyrillic };

// the reading of a word: the dictionary has it, and how sure the
// recognizer is of its letters
struct Score
{
	bool known = false;
	bool mended = false;	// known when mended (MendLetters): less than a word read so
	int letters = 0;
	int probability = 0;	// mean; letters of words not confirmed may get 0
	Script script = Script::None;	// None: no letters, or of both
	bool plain = false;		// looks like a word: letters of one alphabet, no digits or
							// unknown characters among them, lower case after the first
							// letter or all capitals
	bool capitals = false, lower = false;	// all its letters (two at least)
};

Score ScoreOf(const std::vector<CED_WordLetter> &w, bool known)
{
	Score s;
	s.known = known;
	size_t b, e;
	Core(w, b, e);
	long sum = 0;
	int cyr = 0, lat = 0;
	for (size_t i = b; i < e; i++) {
		s.letters++;
		sum += w[i].probability;
		uchar c = w[i].code;
		if (IsCyrillicLanguage(w[i].lang) && IsCyrillic(c))
			cyr++;
		else if (IsLetter(c) && !(c >= '0' && c <= '9'))
			lat++;
	}
	s.probability = s.letters ? (int)(sum / s.letters) : 0;
	s.script = cyr && !lat ? Script::Cyrillic : lat && !cyr ? Script::Latin : Script::None;
	int upper = 0, lowerAfter = 0, upperAfter = 0;
	bool odd = false;
	for (size_t i = b; i < e; i++) {
		uchar c = w[i].code;
		if (!IsLetter(c) || (c >= '0' && c <= '9')) {
			if (c != '\'' && c != '-')
				odd = true;
			continue;
		}
		bool up = IsUpper(c) || c == 0xA8 || c == 0xAA || c == 0xAF || c == 0xB2 || c == 0xA5;
		upper += up;
		if (i > b)
			(up ? upperAfter : lowerAfter)++;
	}
	s.plain = s.script != Script::None && !odd && (upperAfter == 0 || lowerAfter == 0);
	int all = upperAfter + lowerAfter + (s.letters > 0);
	s.capitals = all >= 2 && upper == all;
	s.lower = all >= 2 && upper == 0;
	return s;
}

// Whether the other reading of a word is the better one: the dictionary has
// it, and not this one; else the recognizer is surer of it. In another
// alphabet: of three letters at least, the dictionary has it or it looks
// like a word where this one does not (a word read in the alphabet it is
// not in is a jumble of capitals, digits and the like), or both are words
// and this one is of capitals where the other has small letters; and not on
// a page read in two alphabets (it chose between them already).
bool Better(const Score &mine, const Score &theirs)
{
	if (mine.script != theirs.script && theirs.script != Script::None) {
		bool twoAlphabets = puma_opt.nLanguage == PUMA_LANG_RUSENG || puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH;
		// (capitals where the other reading has small letters: read in the
		// alphabet it is not in)
		if (twoAlphabets || theirs.letters < 3 || !theirs.plain)
			return false;
		if (mine.known)		// both words: capitals where the other has small letters
			return theirs.known && !theirs.mended && mine.capitals && theirs.lower;
		return theirs.known || !mine.plain || (mine.capitals && theirs.lower);
	}
	// a word read beats one mended, which beats one not known
	int rank = mine.known ? (mine.mended ? 1 : 2) : 0;
	int theirRank = theirs.known ? (theirs.mended ? 1 : 2) : 0;
	return theirRank != rank ? theirRank > rank
		: !mine.known && theirs.probability > mine.probability + 10;
}

bool Known(const std::vector<CED_WordLetter> &w)
{
	size_t b, e;
	Core(w, b, e);
	if (e - b < 2 || e - b >= 32)
		return false;
	for (size_t i = b; i < e; i++)
		if (w[i].code >= '0' && w[i].code <= '9')
			return false;
	std::string s;
	for (size_t i = b; i < e; i++)
		s += (char)w[i].code;
	int32_t check = 0;
	std::string buf = s;	// the speller wants a buffer of its own
	if (RLING_CheckWord((pchar)&buf[0], &check) && check > 0)
		return true;
	if (puma_opt.nLanguage == PUMA_LANG_RUSENG || puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH) {
		check = 0;
		buf = s;
		return RLING_CheckSecWord((pchar)&buf[0], &check) && check > 0;
	}
	return false;
}

struct Box
{
	long left = 0, top = 0, right = 0, bottom = 0;
	bool valid = false;
	void Add(long l, long t, long r, long b)
	{
		if (l < 0 || r <= l || b <= t)
			return;
		if (!valid) {
			left = l; top = t; right = r; bottom = b;
			valid = true;
			return;
		}
		left = std::min(left, l); top = std::min(top, t);
		right = std::max(right, r); bottom = std::max(bottom, b);
	}
	long Area() const { return valid ? (right - left) * (bottom - top) : 0; }
};

// the share of the union two boxes have in common
double Overlap(const Box &a, const Box &b)
{
	if (!a.valid || !b.valid)
		return 0;
	long w = std::min(a.right, b.right) - std::max(a.left, b.left);
	long h = std::min(a.bottom, b.bottom) - std::max(a.top, b.top);
	if (w <= 0 || h <= 0)
		return 0;
	double common = (double)w * h;
	return common / (a.Area() + b.Area() - common);
}

// The tables of Cyrillic with Latin letters have no Ukrainian є: a word the
// dictionary has not, with an е where the dictionary has є (at most 4).
bool UkrainianE(std::vector<CED_WordLetter> &w)
{
	size_t b, e;
	Core(w, b, e);
	std::vector<size_t> at;
	for (size_t i = b; i < e; i++) {
		if (!IsCyrillicLanguage(w[i].lang))
			return false;
		if (w[i].code == 0xE5 || w[i].code == 0xC5)
			at.push_back(i);
	}
	if (at.empty() || at.size() > 4 || Known(w))
		return false;
	for (unsigned mask = 1; mask < (1u << at.size()); mask++) {
		std::vector<CED_WordLetter> v = w;
		for (size_t k = 0; k < at.size(); k++)
			if (mask & (1u << k))
				v[at[k]].code = v[at[k]].code == 0xE5 ? 0xBA : 0xAA;
		if (Known(v)) {
			w = v;
			return true;
		}
	}
	return false;
}

}	// namespace

// Called with the page formatted, when it was read in a Cyrillic language
// with English.
void UnifyScripts(CED_page page)
{
	long cyrLang = puma_opt.nLanguage == PUMA_LANG_RUSENG ? PUMA_LANG_RUSSIAN : (long)puma_opt.nLanguage;
	if (!page || !IsCyrillicLanguage(cyrLang))
		return;
	std::vector<CED_Word> words;
	CED_GetWords(page, words);
	std::vector<std::vector<CED_WordLetter>> letters(words.size());
	std::vector<bool> changed(words.size(), false);
	std::vector<Script> script(words.size());
	for (size_t i = 0; i < words.size(); i++) {
		letters[i] = words[i].letters;
		changed[i] = UnifyWord(letters[i], cyrLang);
		script[i] = ScoreOf(letters[i], false).script;
	}
	// a word of letters that look the same in both alphabets (і, о, а, ...)
	// in the alphabet of the words round it in the line
	for (size_t i = 0; i < words.size(); i++) {
		size_t b, e;
		Core(letters[i], b, e);
		bool twins = b < e, cyr = false;
		int lang = -1;
		for (size_t k = b; k < e && twins; k++) {
			uchar c = letters[i][k].code;
			twins = IsLatin(c) ? CyrillicTwin(c, cyrLang) != 0 : IsCyrillic(c) && LatinTwin(c);
			cyr = IsCyrillic(c);
		}
		bool before = i > 0 && words[i - 1].line == words[i].line;
		bool after = i + 1 < words.size() && words[i + 1].line == words[i].line;
		if (!twins || !(before || after))
			continue;
		Script near = before ? script[i - 1] : script[i + 1];
		if (near == Script::None || (before && after && script[i + 1] != near) ||
			(near == Script::Cyrillic) == cyr)
			continue;
		// the language of a letter of that alphabet nearby
		const std::vector<CED_WordLetter> &n = before ? letters[i - 1] : letters[i + 1];
		for (const CED_WordLetter &l : n)
			if (IsLetter(l.code) && !(l.code >= '0' && l.code <= '9'))
				lang = l.lang;
		for (size_t k = b; k < e; k++) {
			CED_WordLetter &l = letters[i][k];
			l.code = cyr ? LatinTwin(l.code) : CyrillicTwin(l.code, cyrLang);
			l.lang = lang;
		}
		changed[i] = true;
	}
	// from the end: a word changed does not move those before it
	for (size_t i = words.size(); i-- > 0;) {
		if (cyrLang == PUMA_LANG_UKRAINIAN && UkrainianE(letters[i]))
			changed[i] = true;
		if (changed[i])
			CED_ReplaceWord(words[i], letters[i]);
	}
}

namespace {

// Mends a word the dictionaries do not know: the word of the word lists it
// is read for (rling's MendWord: letters the recognizer mistakes for others,
// as 1 for і, l for ł, rn for m), if there is just one. On a page read in
// two alphabets a Latin word is mended with the English list. TRUE if it
// changed.
bool MendLetters(std::vector<CED_WordLetter> &w)
{
	size_t b, e;
	Core(w, b, e);
	// with the signs it reads for a letter it does not know at its ends
	while (b > 0 && (w[b - 1].code == '~' || w[b - 1].code == '>') && b < e)
		b--;
	while (e < w.size() && (w[e].code == '~' || w[e].code == '>') && b < e)
		e++;
	if (e - b < 3 || e - b >= 31 || Known(w))
		return false;
	const bool twoAlphabets = puma_opt.nLanguage == PUMA_LANG_RUSENG || puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH;
	bool latin = false, cyrillic = false;
	std::string s;
	for (size_t k = b; k < e; k++) {
		uchar c = w[k].code;
		if (IsCyrillicLanguage(w[k].lang) && IsCyrillic(c))
			cyrillic = true;
		else if (IsLatin(c))
			latin = true;
		s += (char)c;
	}
	char out[64];
	int32_t from[32];
	Bool32 ok = twoAlphabets && latin && !cyrillic ? RLING_MendSecWord(&s[0], out, from)
		: RLING_MendWord(&s[0], out, from);
	if (!ok)
		return false;
	std::vector<CED_WordLetter> mended(w.begin(), w.begin() + b);
	for (size_t k = 0; out[k]; k++) {
		CED_WordLetter l = w[b + from[k]];
		l.code = (uchar)out[k];
		mended.push_back(l);
	}
	mended.insert(mended.end(), w.begin() + e, w.end());
	if (getenv("CF_DEBUG_WORDS"))
		fprintf(stderr, "mend %s -> %s\n", s.c_str(), out);
	w.swap(mended);
	return true;
}

}	// namespace

namespace {

// the places of the words another reading has (PUMA_XTakeWords): not the
// first language's to mend
thread_local std::vector<Box> known_elsewhere;

// A piece of a word: at the end of a line with a hyphen (or the ~ of a
// letter not known, as where the picture cuts the line), or the start of
// the next line after one. Its letters are no word to mend.
bool Piece(const std::vector<CED_Word> &words, size_t i)
{
	auto broken = [&](size_t k) {
		if (k + 1 < words.size() && words[k + 1].line == words[k].line)
			return false;
		const std::vector<CED_WordLetter> &w = words[k].letters;
		if (words[k].hyphen)
			return true;
		if (w.empty())
			return false;
		uchar c = w.back().code;
		return c == '-' || c == '~' || c == 0xAD || c == 0x96;
	};
	return broken(i) || (i > 0 && words[i - 1].line != words[i].line && broken(i - 1));
}

Box BoxOf(const std::vector<CED_WordLetter> &w)
{
	Box box;
	for (const CED_WordLetter &l : w)
		box.Add(l.layout.left, l.layout.top, l.layout.right, l.layout.bottom);
	return box;
}

}	// namespace

// Called with the page formatted (and by PUMA_XMendWords): the words the
// dictionaries do not know mended (MendLetters).
void MendWords(CED_page page)
{
	if (!page)
		return;
	std::vector<CED_Word> words;
	CED_GetWords(page, words);
	// from the end: a word changed does not move those before it
	for (size_t i = words.size(); i-- > 0;) {
		std::vector<CED_WordLetter> w = words[i].letters;
		Box box = BoxOf(w);
		bool elsewhere = false;
		for (const Box &k : known_elsewhere)
			if (Overlap(box, k) >= 0.6)
				elsewhere = true;
		if (!elsewhere && !Piece(words, i) && MendLetters(w))
			CED_ReplaceWord(words[i], w);
	}
	known_elsewhere.clear();
}

// A new page: no words of other readings.
void ForgetOtherWords()
{
	known_elsewhere.clear();
}

PUMA_FUNC(Bool32) PUMA_XMendWords()
{
	if (!puma_pg.hEdPage) {
		SetReturnCode_puma(IDS_ERR_PARAM);
		return FALSE;
	}
	MendWords(puma_pg.hEdPage);
	return TRUE;
}

PUMA_FUNC(Bool32) PUMA_XGetWords(std::vector<PUMA_Word> &out)
{
	out.clear();
	if (!puma_pg.hEdPage) {
		SetReturnCode_puma(IDS_ERR_PARAM);
		return FALSE;
	}
	std::vector<CED_Word> words;
	CED_GetWords(puma_pg.hEdPage, words);
	for (size_t i = 0; i < words.size(); i++) {
		PUMA_Word p;
		std::vector<CED_WordLetter> letters = words[i].letters;
		p.known = Known(letters);
		if (!p.known && !Piece(words, i) && MendLetters(letters))	// the page itself is not changed
			p.known = p.mended = true;
		for (const CED_WordLetter &l : letters)
			p.letters.push_back({l.layout.left, l.layout.top, l.layout.right, l.layout.bottom,
				l.code, l.probability, l.lang});
		out.push_back(p);
	}
	return TRUE;
}

PUMA_FUNC(int32_t) PUMA_XTakeWords(const std::vector<PUMA_Word> &other)
{
	if (!puma_pg.hEdPage)
		return 0;
	std::vector<Box> boxes(other.size());
	std::vector<Score> scores(other.size());
	std::vector<std::vector<CED_WordLetter>> theirLetters(other.size());
	for (size_t k = 0; k < other.size(); k++) {
		for (const PUMA_Letter &l : other[k].letters) {
			boxes[k].Add(l.left, l.top, l.right, l.bottom);
			theirLetters[k].push_back({{l.left, l.top, l.right, l.bottom}, l.code, l.probability, l.lang});
		}
		scores[k] = ScoreOf(theirLetters[k], other[k].known);
		scores[k].mended = other[k].mended;
	}
	std::vector<CED_Word> words;
	CED_GetWords(puma_pg.hEdPage, words);
	// each word: the one word of the other reading in its place, and which is better
	std::vector<long> found(words.size(), -1);
	std::vector<Score> mine(words.size());
	std::vector<bool> take(words.size(), false);
	std::vector<Script> script(words.size());
	for (size_t i = 0; i < words.size(); i++) {
		const CED_Word &w = words[i];
		mine[i] = ScoreOf(w.letters, Known(w.letters));
		script[i] = mine[i].script;
		Box box;
		for (const CED_WordLetter &l : w.letters)
			box.Add(l.layout.left, l.layout.top, l.layout.right, l.layout.bottom);
		int count = 0;
		for (size_t k = 0; k < other.size(); k++)
			if (Overlap(box, boxes[k]) >= 0.6) {
				found[i] = (long)k;
				count++;
			}
		if (count != 1 || !scores[found[i]].letters || !mine[i].letters) {
			found[i] = -1;
			continue;
		}
		if (scores[found[i]].known)
			known_elsewhere.push_back(boxes[found[i]]);
		take[i] = Better(mine[i], scores[found[i]]);
		if (take[i])
			script[i] = scores[found[i]].script;
	}
	// a word in the other alphabet, between words of that alphabet (in the
	// line: or one, at its end), if the dictionary has it as well as this one
	// or this one not
	bool twoAlphabets = puma_opt.nLanguage == PUMA_LANG_RUSENG || puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH;
	for (bool more = !twoAlphabets; more;) {
		more = false;
		for (size_t i = 0; i < words.size(); i++) {
			if (found[i] < 0 || take[i])
				continue;
			const Score &theirs = scores[found[i]];
			if (mine[i].known && !theirs.known)	// both known: the alphabet round it
				continue;
			if (!theirs.plain || theirs.script == mine[i].script || theirs.script == Script::None)
				continue;
			bool before = i > 0 && words[i - 1].line == words[i].line;
			bool after = i + 1 < words.size() && words[i + 1].line == words[i].line;
			if ((before || after) && (!before || script[i - 1] == theirs.script) &&
				(!after || script[i + 1] == theirs.script)) {
				take[i] = true;
				script[i] = theirs.script;
				more = true;	// its neighbours may follow
			}
		}
	}
	int32_t taken = 0;
	const bool debug = getenv("CF_DEBUG_WORDS") != nullptr;
	// from the end: a word changed does not move those before it
	for (size_t i = words.size(); i-- > 0;) {
		if (found[i] < 0)
			continue;
		if (debug) {
			std::string a, b;
			for (const CED_WordLetter &l : words[i].letters)
				a += (char)l.code;
			for (const CED_WordLetter &l : theirLetters[found[i]])
				b += (char)l.code;
			fprintf(stderr, "word %s (%d %d) %s %s (%d %d)\n", a.c_str(), mine[i].known, mine[i].probability,
				take[i] ? "<-" : "  ", b.c_str(), scores[found[i]].known, scores[found[i]].probability);
		}
		if (take[i] && CED_ReplaceWord(words[i], theirLetters[found[i]]))
			taken++;
	}
	return taken;
}
