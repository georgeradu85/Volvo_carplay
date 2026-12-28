/* round.c - see round.h. All lengths below are in sixths of a point, so three-by-three points are sampled for a smooth edge
 * without any floating point (the unit has no libm). The sine table is a quarter circle, the rest by symmetry.
 * Coordinates stay in 32-bit ints (the unit has no 64-bit divide either); only the distance test below multiplies in 64 bits,
 * and it never divides there - the "point to segment" compare is cross-multiplied instead. */
#include "round.h"

static const short SIN_Q[91] = {
  0,18,36,54,71,89,107,125,143,160,178,195,213,
  230,248,265,282,299,316,333,350,367,384,400,416,433,
  449,465,481,496,512,527,543,558,573,587,602,616,630,
  644,658,672,685,698,711,724,737,749,761,773,784,796,
  807,818,828,839,849,859,868,878,887,896,904,912,920,
  928,935,943,949,956,962,968,974,979,984,989,994,998,
  1002,1005,1008,1011,1014,1016,1018,1020,1022,1023,1023,1024,1024,
};
static int isin(int d) { d %= 360; if (d < 0) d += 360; if (d <= 90) return SIN_Q[d]; if (d <= 180) return SIN_Q[180 - d]; if (d <= 270) return -SIN_Q[d - 180]; return -SIN_Q[360 - d]; }
static int icos(int d) { return isin(d + 90); }

int round_bearing(int cw, int angle)
{
  if (angle < 1 || angle > 360) return -1;
  int b = cw ? angle - 180 : 180 - angle;
  b %= 360; if (b < 0) b += 360;
  return b;
}

#define SS 6                                           /* the span sampled, in sixths of a point */
typedef long long ll;

/* Is the point (px,py) within the half-width whose square is hs2 of the segment a-b? All in sixths; no division. */
static int on_seg(int px, int py, int ax, int ay, int bx, int by, ll hs2)
{
  int abx = bx - ax, aby = by - ay, apx = px - ax, apy = py - ay;
  ll t = (ll)apx * abx + (ll)apy * aby;
  ll ap2 = (ll)apx * apx + (ll)apy * apy;
  if (t <= 0) return ap2 <= hs2;
  ll ab2 = (ll)abx * abx + (ll)aby * aby;
  if (t >= ab2) { int bpx = px - bx, bpy = py - by; return (ll)bpx * bpx + (ll)bpy * bpy <= hs2; }
  /* the perpendicular part: ap2 - t*t/ab2 <= hs2, cross-multiplied by ab2 so nothing is divided */
  return ap2 * ab2 - t * t <= hs2 * ab2;
}

/* Is the point inside the triangle t (three x,y pairs)? */
static int in_tri(int px, int py, const int *t)
{
  ll d1 = (ll)(t[2] - t[0]) * (py - t[1]) - (ll)(t[3] - t[1]) * (px - t[0]);
  ll d2 = (ll)(t[4] - t[2]) * (py - t[3]) - (ll)(t[5] - t[3]) * (px - t[2]);
  ll d3 = (ll)(t[0] - t[4]) * (py - t[5]) - (ll)(t[1] - t[5]) * (px - t[4]);
  int neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
  return !(neg && pos);
}

/* A roundabout seen from above, heading up: a ring, the way in from the bottom, and the exit road leaving the ring at
 * `bearing` with a clean arrowhead. cw mirrors it (clockwise ring, as where one drives on the left). */
void round_icon(unsigned char *to, int side, int cw, int bearing)
{
  int N = side;
  int cx = (N / 2) * SS + SS / 2, cy = (N / 2) * SS;
  int R = N * SS * 8 / 48, hs = N * SS * 7 / 100;                      /* ring radius, half the line's width. Ring, shaft and arrowhead together reach 20/48 of the side from the middle: the
                                                                          driver display cuts a little off the edge of a picture, and at 23/48 an arrow straight up lost its tip (seen in a car) */
  if (hs < SS * 3 / 2) hs = SS * 3 / 2;
  (void)cw;                                                            /* the exit side already shows which way the ring goes */
  int known = bearing >= 0;                                            /* else the ring and the way in alone */
  int dx = isin(known ? bearing : 0), dy = -icos(known ? bearing : 0);                        /* out of the ring at the exit; the screen's y goes down */

  int seg[2][4], k = 0;
  seg[k][0] = cx; seg[k][1] = N * SS - 1; seg[k][2] = cx; seg[k][3] = cy + R + hs; k++;         /* the way in, from the bottom edge to the ring */
  int base = R + N * SS * 4 / 48;                                     /* where the arrowhead begins, out from the centre */
  int rx = cx + R * dx / 1024, ry = cy + R * dy / 1024;               /* the shaft starts in the middle of the ring's line, so its round end does not show in the hole */
  int bx = cx + base * dx / 1024, by = cy + base * dy / 1024;         /* the base of the arrowhead */
  seg[k][0] = rx; seg[k][1] = ry; seg[k][2] = bx; seg[k][3] = by; k++;/* the exit shaft */
  int tip = base + N * SS * 8 / 48, hw = N * SS * 6 / 48;             /* the arrowhead: tip further out, this half-wide at its base */
  int tri[6] = { cx + tip * dx / 1024, cy + tip * dy / 1024,          /* the tip */
                 bx - dy * hw / 1024, by + dx * hw / 1024,            /* one corner, to the side of the shaft */
                 bx + dy * hw / 1024, by - dx * hw / 1024 };          /* the other */

  ll in2 = (ll)(R - hs) * (R - hs), out2 = (ll)(R + hs) * (R + hs), hs2 = (ll)hs * hs;
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    int hit = 0;
    for (int sy = 1; sy < SS; sy += 2) for (int sx = 1; sx < SS; sx += 2) {
      int px = x * SS + sx, py = y * SS + sy;
      ll dc = (ll)(px - cx) * (px - cx) + (ll)(py - cy) * (py - cy);
      int on = (dc >= in2 && dc <= out2)                              /* the ring */
        || on_seg(px, py, seg[0][0], seg[0][1], seg[0][2], seg[0][3], hs2)   /* the way in */
        || (known && (on_seg(px, py, seg[1][0], seg[1][1], seg[1][2], seg[1][3], hs2) || in_tri(px, py, tri)));     /* the exit: shaft and arrowhead */
      if (on) hit++;
    }
    to[y * N + x] = (unsigned char)(hit * 255 / 9);
  }
}
