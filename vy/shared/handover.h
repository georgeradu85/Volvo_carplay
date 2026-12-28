/* handover.h - VY-CarPlay and VY-AA come in one VBF, but only one of them may run: both lead the driver display's map
 * to memory of their own, and both want the unit's video decoder. The one that is opened asks the other to leave in good
 * order, and touches nothing before that one has ended.
 *
 * Two named events for each app, which the unit takes back when the program ends, however it does:
 *   VYOn-<app>     set for as long as the program runs. If nobody has it, it is made here anew, and is not set
 *   VYLeave-<app>  set by the other one: please leave
 * No mutex is held while waiting, and nothing is ended by force: if the other one does not go, the new one does not start. */
#pragma once
#include <ihu/ihu.h>

#define VY_WAIT_MS 10000
static HANDLE vy_on, vy_leave;

/* somebody has asked this program to leave */
static inline int vy_told_to_leave(void) { return vy_leave && WaitForSingleObject(vy_leave, 0) == WAIT_OBJECT_0; }

static inline int vy_runs(const wchar_t *on)
{
  HANDLE h = CreateEventW(0, 1, 0, on);
  int r = h && WaitForSingleObject(h, 0) == WAIT_OBJECT_0;
  if (h) CloseHandle(h);
  return r;
}

/* First of all, before the car or a phone is touched. 1: the display and the decoder are ours. 0: do not start */
static inline int vy_take_over(const wchar_t *me, const wchar_t *other)
{
  wchar_t w[40], on[40];
  DWORD since = GetTickCount(), asked = 0;
  int first = 1;
  wsprintfW(w, L"VYLeave-%s", me);
  vy_leave = CreateEventW(0, 0, 0, w);
  wsprintfW(w, L"VYOn-%s", me);
  vy_on = CreateEventW(0, 1, 0, w);
  if (!vy_leave || !vy_on) return 0;
  ResetEvent(vy_leave);                                /* meant for a run before this one */
  SetEvent(vy_on);                                     /* before looking for the other: of two that start at once, none can miss the other */
  wsprintfW(on, L"VYOn-%s", other);
  wsprintfW(w, L"VYLeave-%s", other);
  while (vy_runs(on)) {
    DWORD now = GetTickCount();
    if (now - since >= VY_WAIT_MS || vy_told_to_leave()) return 0;      /* told to: the user has gone back to the other one meanwhile */
    if (first || now - asked >= 500) {                 /* again and again: it may still be starting */
      HANDLE h = CreateEventW(0, 0, 0, w);
      if (h) { SetEvent(h); CloseHandle(h); }
      asked = now; first = 0;
    }
    Sleep(50);
  }
  return 1;
}
