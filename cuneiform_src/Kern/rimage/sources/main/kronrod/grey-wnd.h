// Grey to black and white by M. Kronrod's method, line by line
#pragma once

#include "globus.h"

void grey_open(uint16_t height, uint16_t width);
uint16_t grey_to(const uchar *line);	// returns how many lines are ready
void grey_from(uchar *line);		// 1 bit a point; takes a ready line
void grey_close();
