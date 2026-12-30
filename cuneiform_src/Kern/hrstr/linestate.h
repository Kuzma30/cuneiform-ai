#ifndef __LINESTATE_H
#define __LINESTATE_H

#include "cttypes.h"
#include "struct.h"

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

thread_local extern LineState cur_line;

// What recognition measured on the current line; defined in rcm.cpp.
// Unlike LineState it is not reset between attributes.
struct LineMeasures
{
    int16_t erection_inc = 0;           // average erection incline
    int16_t pitchsize = 0;              // pitch of a monospaced line, 0 otherwise
    int16_t small_size = SMALL_SIZE;    // the highest dust
    Bool TM_check_active = FALSE;
    int16_t digital_string_penalty = 0;
};
thread_local extern LineMeasures line_ms;

#endif
