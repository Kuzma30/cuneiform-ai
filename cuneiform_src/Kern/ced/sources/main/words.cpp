/*
 * The words of a page, read and changed as a whole: a page read in one
 * language takes words of the same page read in another.
 */

#include "stdafx.h"
#include "ced_struct.h"
#include "cedint.h"

static bool IsSeparator(const CEDChar *c)
{
	return c->alternatives.empty() || c->alternatives[0].alternative == ' ' ||
		(c->fontNum >= ED_PICT_BASE && c->fontNum != (int)0xffffffff && c->fontNum != (int)0xfffffffe) ||
		(c->fontAttribs & ED_HIDDEN);
}

CED_FUNC(void) CED_GetWords(CED_page hEdPage, std::vector<CED_Word> &words)
{
	words.clear();
	if (!hEdPage)
		return;
	CEDParagraph *p = hEdPage->GetParagraph(0);
	while (p && !p->lines)
		p = p->next;
	for (CEDLine *l = p ? p->lines : nullptr; l; l = l->next) {
		CED_Word w;
		w.line = l;
		w.first = 0;
		auto end = [&] {
			if (!w.letters.empty())
				words.push_back(w);
			w.letters.clear();
			w.hyphen = false;
		};
		CEDChar *c = l->chars;
		for (int i = 0; i < l->numOfChars && c; i++, c = c->next) {
			if (IsSeparator(c)) {
				uchar code = c->alternatives.empty() ? 0 : c->alternatives[0].alternative;
				if (!w.letters.empty() && (c->fontAttribs & ED_HIDDEN) &&
						(code == '-' || code == 0xAD || code == 0x96))
					w.hyphen = true;
				end();
				continue;
			}
			if (w.letters.empty())
				w.first = i;
			CED_WordLetter letter;
			letter.layout = c->layout;
			letter.code = c->alternatives[0].alternative;
			letter.probability = c->alternatives[0].probability;
			letter.lang = c->fontLang;
			w.letters.push_back(letter);
		}
		end();
	}
}

static void SetLetter(CEDChar *c, const CED_WordLetter &letter)
{
	c->alternatives.assign(1, LETTER{letter.code, letter.probability});
	c->fontLang = letter.lang;
	const EDRECT &r = letter.layout;
	if (r.left >= 0 && r.right > r.left && r.bottom > r.top)
		c->layout = r;
}

CED_FUNC(Bool32) CED_ReplaceWord(const CED_Word &word, const std::vector<CED_WordLetter> &letters)
{
	CEDLine *l = word.line;
	size_t n = word.letters.size();
	if (!l || letters.empty() || n == 0 || word.first < 0 || word.first + (int)n > l->numOfChars)
		return FALSE;
	CEDChar *first = l->GetChar(word.first);
	CEDChar *c = first;
	for (size_t i = 0; i < n; i++, c = c->next)
		if (!c || IsSeparator(c) || c->alternatives[0].alternative != word.letters[i].code)
			return FALSE;
	// the letters in common, then the rest put in or taken away
	CEDChar *last = first;
	c = first;
	size_t common = std::min(n, letters.size());
	for (size_t i = 0; i < common; i++) {
		SetLetter(c, letters[i]);
		last = c;
		c = c->next;
	}
	if (letters.size() > n) {
		CEDChar *keep = l->curChar;
		l->SetCurChar(last);
		for (size_t i = n; i < letters.size(); i++) {
			CEDChar *added = l->InsertChar();
			added->CopyFormat(*first);
			SetLetter(added, letters[i]);
		}
		l->SetCurChar(keep);
	} else {
		for (size_t i = letters.size(); i < n; i++) {
			CEDChar *gone = last->next;
			last->next = gone->next;
			if (gone->next)
				gone->next->prev = last;
			if (l->curChar == gone)
				l->curChar = last;
			delete gone;
			l->numOfChars--;
		}
	}
	return TRUE;
}
