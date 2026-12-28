/* lanes.c - see lanes.h */
#include "lanes.h"

/* the arrows to the right as strokes, in hundredths of their square, y down; those to the left are mirrored */
static const u8 strokes[5][5][4] = {
  { { 50, 94, 50, 14 }, { 50, 14, 34, 30 }, { 50, 14, 66, 30 } },                                              /* straight */
  { { 50, 94, 50, 58 }, { 50, 58, 78, 30 }, { 78, 30, 56, 30 }, { 78, 30, 78, 52 } },                          /* slight */
  { { 50, 94, 50, 44 }, { 50, 44, 88, 44 }, { 88, 44, 72, 28 }, { 88, 44, 72, 60 } },                          /* normal */
  { { 50, 94, 50, 30 }, { 50, 30, 80, 60 }, { 80, 60, 58, 60 }, { 80, 60, 80, 38 } },                          /* sharp */
  { { 40, 94, 40, 24 }, { 40, 24, 76, 24 }, { 76, 24, 76, 62 }, { 76, 62, 60, 46 }, { 76, 62, 92, 46 } } };    /* U-turn */

static int on_arrow(int shape, int x, int y, int w, int h)     /* x, y in 1/400 of a point, in an arrow of w x h points */
{
  if (shape < 1 || shape > 9) return 0;
  int thick = w * 44 < 1536 ? w * 44 : 1536;           /* half of a stroke: many lanes make the arrows narrow, not thin */
  if (shape > 1 && shape % 2 == 0) x = 400 * w - x;
  for (int i = 0; i < 5; i++) {
    const u8 *k = strokes[shape / 2][i];
    if (!k[1]) break;
    int ax = k[0] * 4 * w, ay = k[1] * 4 * h, vx = k[2] * 4 * w - ax, vy = k[3] * 4 * h - ay, px = x - ax, py = y - ay, length = vx * vx + vy * vy, along = px * vx + py * vy;
    if (along < 0) { if (px * px + py * py <= thick * thick) return 1; continue; }
    if (along > length) { px -= vx; py -= vy; if (px * px + py * py <= thick * thick) return 1; continue; }
    int64_t off = (int64_t)px * vy - (int64_t)py * vx;
    if (off * off <= (int64_t)(thick * thick) * length) return 1;
  }
  return 0;
}

void lane_point(const char *lane, int x, int y, int wide, int high, u32 *take, u32 *other)
{
  *take = *other = 0;
  for (int k = 0; k < 16; k++) {                       /* 4 x 4 parts of each */
    int gx = (x * 4 + k % 4) * 100, gy = (y * 4 + k / 4) * 100, hit = 0;
    for (const char *c = lane; *c && *c != ' '; c++) if (hit < 2 && on_arrow(*c >= 'A' ? *c - 'A' : *c - '0', gx, gy, wide, high)) hit = *c >= 'A' ? 2 : 1;
    *take += hit == 2; *other += hit == 1;
  }
}
