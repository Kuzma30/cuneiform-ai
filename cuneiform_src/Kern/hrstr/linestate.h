#ifndef __LINESTATE_H
#define __LINESTATE_H

#include "cttypes.h"

// What RSTR knows about the line being recognized: taken from the line's
// CSTR attributes and from the recognition itself, handed to the second
// pass in P2GLOBALS and written back into the line's attributes.
struct LineState
{
    uchar scale = 0;        // raster scale shift of the line
    uchar alphabet = 0;     // 0, ALPHA_DIGITAL or ALPHA_DIGITAL_TRUE
    uchar minus = 0;        // plus-minus line
    uchar pointsusp = 0;    // point-suspension (dotted leader) line
    Bool readyBL = FALSE;   // base lines given with the line
    Bool BL = FALSE;        // base lines computed
    Bool handfragment = FALSE;
    Bool rerecog = FALSE;   // the line is recognized again (digital retry)
    uchar tabcell = 0;      // table cell number, 0 outside tables

    // Forget what was learned from the previous line's attributes and
    // recognition; BL and rerecog live across a re-recognition.
    void ResetAttributes()
    {
        const Bool bl = BL, again = rerecog;
        *this = LineState();
        BL = bl;
        rerecog = again;
    }
};

extern LineState cur_line;

#endif
