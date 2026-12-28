/* fingers.h - the fingers on the screen, put right before the phone hears of them.
 *
 * A touch screen of this kind does not always know which of two fingers is which. Seen in cars (by others, with the same panel):
 *   - one axis exchanged between the two fingers for a sample or more: the angle between them is mirrored and the map turns the other way;
 *   - the two numbers of the fingers crossed;
 *   - a finger that is let go and found again under a new number in the middle of a gesture, which begins the gesture anew on the phone;
 *   - a finger that jumps far in one sample while the other stands still: the map zooms wildly. (Held back with two fingers down only.)
 * So every sample is laid against where the fingers were and where they were going, and the reading that moves them least is taken.
 * A finger that goes is held for a moment before the phone is told; if one comes down near it in that time, it is the same finger.
 * Not so a lone finger that never left its place: that was a tap, told at once, and the next one is the next tap. And when a finger comes down elsewhere,
 * the one that went is told first, so that quick taps with two thumbs stay one finger after the other.
 * No more than two fingers are passed on: the phone's apps use no more, and a third contact is mostly a palm.
 *
 * Nothing of the unit is used here. One thread at a time. */
#pragma once

enum { FINGERS_MOST = 10, FINGERS_SENT = 2, FINGERS_HOLD_MS = 80 };
typedef struct { unsigned id; int x, y; } finger_seen;          /* one contact as the screen reports it; id: the screen's own number for it */
typedef struct { int id, x, y; } finger_told;                   /* one finger as the phone knows it; id 0 or 1 */

/* what the phone is to hear: action 0 down, 1 up, 2 moved, 5 one more down, 6 one of them up (Android's numbers); which of `all`; all that
 * are down, the one going up still among them */
typedef void (*fingers_tell)(void *ctx, int action, int which, const finger_told *all, int n);

typedef struct { unsigned samples, moves, crossed, mirrored, found_again, jumps, left_out; } fingers_count;     /* since fingers_reset, for the log */

void fingers_reset(int wide);                                   /* wide: the width of the area in its own units; the distances below follow it */
void fingers_sample(const finger_seen *seen, int n, unsigned now_ms, fingers_tell tell, void *ctx);      /* all contacts that are down now */
void fingers_tick(unsigned now_ms, fingers_tell tell, void *ctx);          /* now and then without a sample: those that went are told */
void fingers_let_go(fingers_tell tell, void *ctx);              /* all up, at once */
int  fingers_down(void);                                        /* how many the phone knows of */
const fingers_count *fingers_counted(void);
