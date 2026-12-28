/* signs.h - the arrows that the car's own navigation shows on the driver display, for our card there */
#pragma once
#include "unit.h"

enum { CAR_SIGN = 60 };                                /* the side of a picture */
const u8 *car_sign(int sign);                          /* CAR_SIGN x CAR_SIGN bytes, how much of each point is covered; 0: there is none for this aa_sign. One thread only. */
