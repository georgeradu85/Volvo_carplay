/* words.h - a line of the driver display's card in writing that letters.h lacks (Arabic, Hebrew, Thai, Chinese ...), drawn by the unit's Qt in Volvo's
 * own font, which has them. Two threads: the one that draws the map asks, the page's draws. */
#pragma once
#include "unit.h"

enum { WORDS_W = 440, WORDS_H = 40, WORDS_SOON = 1, WORDS_DONE, WORDS_NEVER };
int  words_ask(int line, const char *text, int size, int stands, int wide);     /* line 0 to 3; size of the letters, the row they stand on, and how wide it may be. NEVER: the unit cannot */
const u8 *words_shade(int line, const char **of);      /* the last one that was drawn, and its text ("": none yet): WORDS_H rows of WORDS_W, 0 to 255. It stays as it is until the next words_ask for this line, also while another is drawn */
void words_beat(void);                                 /* on the page's thread, often */
