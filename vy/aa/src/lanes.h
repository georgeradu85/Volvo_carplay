/* lanes.h - the arrows of a lane, as strokes: for the picture of dim.c and the card of strip.c */
#pragma once
#include "unit.h"

/* The point x, y of a lane drawn wide x high. lane: its arrows as in AA_EV_LANES, up to a space or the end. take and other: how many of 16 parts of the
 * point are covered by an arrow to take, and by one that is not. */
void lane_point(const char *lane, int x, int y, int wide, int high, u32 *take, u32 *other);
