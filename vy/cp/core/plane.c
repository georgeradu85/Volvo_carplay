/* plane.c - the way of an IHU 3.0 for the middle screen's pictures: the unit's own filters decode them and show them on its video plane, which lies
 * under the window (graph30.c). No picture comes back to the program; video_pictures counts those that the plane has shown.
 *
 *   carplay.c -> the queue in graph30.c -> [graph thread] -> the unit's filters
 *
 * Joining the filters can take seconds, so it is done on a thread of its own. The queue takes pictures from start() on. */
#include "internal.h"
#include "graph30.h"

static lock lk;
static HANDLE work, shut_event;
static struct { int w, h, x, cw; } want;
static volatile int asked, wanted, shut_for;           /* asked: counts start and stop. shut_for: up to which of them the filters have been let go */
static volatile int joining, joined;
static unsigned seen;

static void round_(int looked)                         /* counts the pictures, and sees whether the filters still work */
{
  if (looked) graph30_tidy();
  if (!joined) return;
  lock_in(&lk);
  if (joined) {
    unsigned shown = graph30_shown();
    int state = graph30_state();
    video_pictures += shown - seen; seen = shown;
    if ((state == G30_FAILED || state == G30_HUNG) && !video_failed) { video_failed = 1; LOGE("[plane] there will be no picture: %s", graph30_error()); }
  }
  lock_out(&lk);
}

static void let_go(void)
{
  if (!joined) return;
  round_(0);                                           /* the last ones count too */
  lock_in(&lk); joined = 0; lock_out(&lk);
  if (!graph30_close()) { LOGE("[plane] the unit's filters do not let go: %s", graph30_error()); video_failed = 1; }
}

static int join(void)                                  /* 0: not now, as the car has a picture of its own up, the camera's for one */
{
  u32 t = GetTickCount();
  lock_in(&lk); int w = want.w, h = want.h, x = want.x, cw = want.cw; lock_out(&lk);
  joining = 1;
  int r = graph30_open(w, h, x, cw, FULL_W, FULL_H);
  lock_in(&lk); seen = 0; joined = r > 0; lock_out(&lk);
  joining = 0;
  if (r > 0) LOG("[plane] joining the unit's filters took %u ms; %d pictures wait", GetTickCount() - t, graph30_waiting());
  if (!r) { LOGE("[plane] the unit's filters do not join: %s", graph30_error()); graph30_close(); video_failed = 1; }      /* what was made of them goes */
  return r >= 0;
}

static DWORD plane(void *unused)
{
  int done = 0, later = 0;
  (void)unused;
  touch_stack(8);
  for (;;) {
    WaitForSingleObject(work, later ? 1000 : 0xFFFFFFFFu);
    later = 0;
    if (done != asked) {
      done = asked;
      let_go();
      shut_for = done; SetEvent(shut_event);
    }
    if (wanted && done == asked && !joined && !video_failed && graph30_waiting()) later = !join();
    if (done != asked) SetEvent(work);
  }
  return 0;
}

static void start(int w, int h, int x, int y, int cw, int ch)
{
  (void)y; (void)ch;
  if (!work) {
    lock_init(&lk);
    shut_event = CreateEventW(0, 0, 0, 0); work = CreateEventW(0, 0, 0, 0);
    thread_start("plane", plane, 0, 256 * 1024, 246);
  }
  lock_in(&lk);
  want.w = w; want.h = h; want.x = x; want.cw = cw;
  graph30_expect(w, h);
  video_failed = 0; wanted = 1; asked++;
  lock_out(&lk);
  SetEvent(work);
}
static void push(const u8 *p, u32 n, u32 ts, int config) { (void)ts; (void)config; if (wanted) { graph30_give(p, n); if (!joined) SetEvent(work); } }
static void stop(void)
{
  if (!work) return;
  lock_in(&lk); wanted = 0; asked++; graph30_expect(0, 0); lock_out(&lk);
  SetEvent(work);
}
static void closed(void)
{
  enum { MOST_MS = 11000 };                            /* joining is not broken off, and has ten seconds itself */
  u32 t = GetTickCount();
  if (work) {
    stop();
    while (shut_for != asked && GetTickCount() - t < MOST_MS) WaitForSingleObject(shut_event, 50);
    if (shut_for != asked) LOGE("[plane] the filters are not let go");
  }
  if (!graph30_end()) LOGE("[plane] the display may not be as it was: %s", graph30_error());
  LOG("[plane] closed, waited for %u ms", GetTickCount() - t);
}
static int is_joining(void) { return joining; }
static unsigned shown(void) { return video_pictures; }

const picture_way plane_way = { 1, 0, 8000, 100, 550, start, push, graph30_room, stop, closed, shown, graph30_check, round_, graph30_anew, graph30_place, is_joining, graph30_covered, graph30_wants_key, graph30_alone };
