/* convert.c - a row of a decoded picture into blue, green, red and opaque, sixteen points at a time with the processor's vector unit
 * (NEON; the kernel of a 3.2 keeps all of its registers for every thread). BT.601, 16 to 235, within two steps of the exact values. */
#include <arm_neon.h>
#include "unit.h"

void row_to_bgra(u32 *to, const u8 *y, const u8 *u, const u8 *v, int n)      /* n: a multiple of 16; one u and v for two points */
{
  const uint8x8_t black = vdup_n_u8(16), gain = vdup_n_u8(149);
  const int16x8_t middle = vdupq_n_s16(128);
  uint8x16x4_t out;
  out.val[3] = vdupq_n_u8(255);
  for (; n >= 16; n -= 16, to += 16, y += 16, u += 8, v += 8) {
    const uint8x16_t l = vld1q_u8(y);
    const int16x8_t a = vreinterpretq_s16_u16(vshrq_n_u16(vmull_u8(vqsub_u8(vget_low_u8(l), black), gain), 1));      /* in 1/64 */
    const int16x8_t b = vreinterpretq_s16_u16(vshrq_n_u16(vmull_u8(vqsub_u8(vget_high_u8(l), black), gain), 1));
    const int16x8_t cb = vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(vld1_u8(u))), middle), cr = vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(vld1_u8(v))), middle);
    const int16x8_t blue = vmulq_n_s16(cb, 129), red = vmulq_n_s16(cr, 102), green = vmlaq_n_s16(vmulq_n_s16(cb, -25), cr, -52);
    const int16x8x2_t bb = vzipq_s16(blue, blue), rr = vzipq_s16(red, red), gg = vzipq_s16(green, green);
    out.val[0] = vcombine_u8(vqrshrun_n_s16(vqaddq_s16(a, bb.val[0]), 6), vqrshrun_n_s16(vqaddq_s16(b, bb.val[1]), 6));
    out.val[1] = vcombine_u8(vqrshrun_n_s16(vqaddq_s16(a, gg.val[0]), 6), vqrshrun_n_s16(vqaddq_s16(b, gg.val[1]), 6));
    out.val[2] = vcombine_u8(vqrshrun_n_s16(vqaddq_s16(a, rr.val[0]), 6), vqrshrun_n_s16(vqaddq_s16(b, rr.val[1]), 6));
    vst4q_u8((u8 *)to, out);
  }
}

/* Which sixteen points of a row are not as they were: one bit for each, the first is the lowest. n: a multiple of 16, 1024 at most. */
u64 row_differs(const u32 *a, const u32 *b, int n)
{
  u64 r = 0;
  for (int i = 0; i < n; i += 16, a += 16, b += 16) {
    const uint32x4x4_t p = { { vld1q_u32(a), vld1q_u32(a + 4), vld1q_u32(a + 8), vld1q_u32(a + 12) } }, q = { { vld1q_u32(b), vld1q_u32(b + 4), vld1q_u32(b + 8), vld1q_u32(b + 12) } };
    const uint32x4_t x = vorrq_u32(vorrq_u32(veorq_u32(p.val[0], q.val[0]), veorq_u32(p.val[1], q.val[1])), vorrq_u32(veorq_u32(p.val[2], q.val[2]), veorq_u32(p.val[3], q.val[3])));
    const uint32x2_t y = vorr_u32(vget_low_u32(x), vget_high_u32(x));
    if (vget_lane_u32(y, 0) | vget_lane_u32(y, 1)) r |= 1ull << (i >> 4);
  }
  return r;
}
