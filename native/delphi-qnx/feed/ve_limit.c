/* AID2 build: the phone picture that already has the size of the window, full range to limited range and I420 to NV12 in one go, with the vector unit of the processor (used only when the
 * decoder uses it too). The same numbers as the tables in ve_program.c: 16 + round(v * 219 / 255) and 16 + round(v * 224 / 255). Only byte elements are loaded and stored, so no address
 * can be a wrong one for a system that refuses unaligned accesses. */
#include <stddef.h>
#include <stdint.h>
#include <arm_neon.h>
#include "ve_limit.h"

static inline uint8x8_t scale(uint8x8_t v, uint8x8_t factor)
{
    uint16x8_t t = vmull_u8(v, factor);
    return vadd_u8(vraddhn_u16(t, vrshrq_n_u16(t, 8)), vdup_n_u8(16));      /* round(t / 255), exact for every t of 16 bits that occurs here */
}

void dcc_limit_y(uint8_t *to, const uint8_t *from, uint32_t n, const uint8_t *table)
{
    const uint8x8_t f = vdup_n_u8(219);
    for (; n >= 16u; n -= 16u, from += 16, to += 16) {
        uint8x16_t v = vld1q_u8(from);
        vst1q_u8(to, vcombine_u8(scale(vget_low_u8(v), f), scale(vget_high_u8(v), f)));
    }
    for (; n; --n) *to++ = table[*from++];
}

void dcc_limit_uv(uint8_t *to, const uint8_t *u, const uint8_t *v, uint32_t n, const uint8_t *table)
{
    const uint8x8_t f = vdup_n_u8(224);
    for (; n >= 8u; n -= 8u, u += 8, v += 8, to += 16) {
        uint8x8x2_t p;
        p.val[0] = scale(vld1_u8(u), f);
        p.val[1] = scale(vld1_u8(v), f);
        vst2_u8(to, p);
    }
    for (; n; --n, to += 2) { to[0] = table[*u++]; to[1] = table[*v++]; }
}
