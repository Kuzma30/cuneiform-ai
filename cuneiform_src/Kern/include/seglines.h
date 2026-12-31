// Black and white segments of raster lines, and the walk over two neighbouring
// lines of them: shared by the component searches of exc, evn32 and loc.

#ifndef SEGLINES_H_
#define SEGLINES_H_

#include <stdint.h>

// White width after the last black segment of a line. Counting it in makes the
// position negative: that is how the end of a line is noticed.
constexpr int16_t SEG_DELIM = -0x7000;

namespace seglines_detail {

// A byte of a raster as runs: white, then n pairs of black and white.
struct ByteRuns
{
  uint8_t white = 0, n = 0;
  uint8_t b[4] = {}, w[4] = {};
};

struct ByteRunsTable
{
  ByteRuns of[256];
  constexpr ByteRunsTable() : of{}
  {
    for (int byte = 0; byte < 256; byte++)
    {
      ByteRuns &r = of[byte];
      bool black = false;
      for (int bit = 0x80; bit; bit >>= 1)
      {
        if (byte & bit)
        {
          if (!black) r.n++;
          r.b[r.n - 1]++;
          black = true;
        }
        else
        {
          if (r.n) r.w[r.n - 1]++;
          else r.white++;
          black = false;
        }
      }
    }
  }
};

inline constexpr ByteRunsTable byte_runs;

} // namespace seglines_detail

// Writes the segments of a line of width bytes from p on: b black pixels, then
// w white ones; b of the first is 0 if the line starts with white.
// Returns the place after the last segment, or nullptr if a byte would start
// at limit or later. Up to 4 segments from limit on may be written.
template <class Seg>
Seg *segments_of_line(const uint8_t *raster, int width, Seg *p, const Seg *limit)
{
  p->b = p->w = 0;
  while (width-- > 0)
  {
    if (p >= limit) return nullptr;
    const seglines_detail::ByteRuns &r = seglines_detail::byte_runs.of[*raster++];
    p->w += r.white;
    for (int i = 0; i < r.n; i++)
    {
      if (p->w)         // white before it: a new segment
      {
        ++p;
        p->b = p->w = 0;
      }
      p->b += r.b[i];
      p->w += r.w[i];
    }
  }
  p->w = SEG_DELIM;
  return p + 1;
}

// Follows the black segments of the old line (op) and the new one (np) from
// left to right; ol and nl are the positions in them. When an action is called,
// op or np is at the segment it is about and ol or nl is at its right end.
// Actions:
//   simple_cont()    the new segment continues the old one
//   new_line_cont()  one more new segment touches the same old one
//   merge_line()     one more old segment touches the same new one
//   new_line()       the new segment touches no old one
//   dead_line()      the old segment touches no new one
template <class Seg, class Actions>
class LinePairWalk
{
  Seg *&op, *&np;
  int16_t &ol, &nl;
  const Actions &act;

  void next_old() { ol += (op++)->w; }
  void next_new() { nl += (np++)->w; }

  // the old line is over, the new one stands at a segment (or is over too)
  void rest_of_new()
  {
    if (nl < 0) return;
    do
    {
      nl += np->b; act.new_line();
      next_new();
    } while (nl > 0);
  }

  void rest_of_old()
  {
    if (ol < 0) return;
    do
    {
      ol += op->b; act.dead_line();
      next_old();
    } while (ol > 0);
  }

  // Two touching segments are passed: goes on until neither touches the next
  // one of the other line. false: a line is over, and the other one is done.
  bool touching()
  {
    for (;;)
    {
      if (nl == ol)
      {
        next_new(); if (nl < 0) { next_old(); if (ol > 0) rest_of_old(); return false; }
        next_old(); if (ol > 0) return true;
        rest_of_new(); return false;
      }
      if (ol < nl)
      {
        next_old(); if (ol < 0) { next_new(); if (nl > 0) rest_of_new(); return false; }
        if (ol > nl)
        {
          next_new(); if (nl > 0) return true;
          rest_of_old(); return false;
        }
        ol += op->b; act.merge_line();
      }
      else
      {
        next_new(); if (nl < 0) { next_old(); if (ol > 0) rest_of_old(); return false; }
        if (nl > ol)
        {
          next_old(); if (ol > 0) return true;
          rest_of_new(); return false;
        }
        act.new_line_cont();
      }
    }
  }

public:
  LinePairWalk(Seg *&old_seg, Seg *&new_seg, int16_t &old_pos, int16_t &new_pos, const Actions &actions)
    : op(old_seg), np(new_seg), ol(old_pos), nl(new_pos), act(actions) {}

  void run(int16_t left)
  {
    ol = nl = left;
    if (op->b == 0) next_old();
    if (np->b == 0) next_new();
    if (ol < 0) { rest_of_new(); return; }
    if (nl < 0) { rest_of_old(); return; }

    for (;;)            // both lines stand at the start of a segment
    {
      if (ol < nl)
      {
        ol += op->b;
        if (ol < nl)
        {
          act.dead_line();
          next_old(); if (ol > 0) continue;
          rest_of_new(); return;
        }
        nl += np->b;
      }
      else if (nl < ol)
      {
        nl += np->b;
        if (nl < ol)
        {
          act.new_line();
          next_new(); if (nl > 0) continue;
          rest_of_old(); return;
        }
        ol += op->b;
      }
      else
      {
        ol += op->b; nl += np->b;
      }
      act.simple_cont();
      if (!touching()) return;
    }
  }
};

#endif // SEGLINES_H_
