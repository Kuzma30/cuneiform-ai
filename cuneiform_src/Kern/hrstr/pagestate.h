#ifndef __PAGESTATE_H
#define __PAGESTATE_H

#include "struct.h"

inline constexpr auto MAX_LINE_COUNT = 5000;

// What RSTR keeps about the page being recognized (rcm.cpp).
struct PageState
{
    int16_t line_number;                // number of the current line
    int32_t num_of_lines;               // lines stored in page_lines
    STRLN page_lines[MAX_LINE_COUNT];
    int16_t current_fragment;           // set in RSTR_SetOptions
    int16_t nIncline;                   // incline of the current line (2048 scale)
    int16_t nPageIncline = 0;           // page skew from RSTR_SetOptions
    uint16_t actual_resolution = 300;   // set in RSTR_SetOptions
    int32_t Flag_Courier = FALSE;
};

thread_local extern PageState page_st;

#endif
