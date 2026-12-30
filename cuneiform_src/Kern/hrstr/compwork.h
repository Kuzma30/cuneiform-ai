#ifndef __COMPWORK_H
#define __COMPWORK_H

#include "struct.h"

// The component being worked on: its c_comp header and line pool, its
// recognition versions, the boxes made of it, its rasters (rcm.cpp).
struct CompWork
{
    c_comp wcomp;
    uchar lpool[LPOOL_SIZE];
    uint16_t lpool_lth;
    version *start_rec, *rec_ptr;
    MN *main_number_ptr;
    BOX *boxchain, *dl_last_in_chain;
    uchar work_raster[2048 * 4], work_raster_1[2048 * 4];
};

thread_local extern CompWork cwork;

#endif
