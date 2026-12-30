#ifndef __RSTRMEM_H
#define __RSTRMEM_H

#include "cttypes.h"

// RSTR's working memory, set up by RSTRInit and released by RSTRDone
// (rcm.cpp): one block cut into the cells page, the second cut-points
// buffer, a raster buffer and the ED-file area; the kit stack; the BOX
// tables at the start of the memory pool.
struct RstrMemory
{
    uchar *cells, *cells_end;           // cells page
    uchar *cut_points2;                 // second cut-points buffer
    uchar *raster1;                     // raster buffer (R_S bytes)
    uchar *ed_bound, *ed_end;           // ED-file area
    puchar kit_start, kit_curr, kit_end; // kit stack
    puchar box_table;                   // BOX tables
};

thread_local extern RstrMemory rmem;

#endif
