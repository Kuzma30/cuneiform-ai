#ifndef __STICKSTATE_H
#define __STICKSTATE_H

#include "cttypes.h"

// Modes and limits of the stick analysis (st_tools.cpp, stic_*.cpp).
struct StickState
{
    uint16_t N_eq_Neck;         // for sign_neck
    uint16_t left_mode_EEM;
    int inc_num_EEM;            // formed in stic_mak.cpp
    uchar inc_char_EEM;         // formed in stic_mak.cpp, for snap only
    int dis_LIMIT_EEM;
    int mk_dis_for_liga_exm;
    uchar left_letter_EEM;
};

thread_local extern StickState sticks_st;

#endif
