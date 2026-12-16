#ifndef DCC_TESTPIC_H
#define DCC_TESTPIC_H

#include <stddef.h>
#include <stdint.h>

/* A fixed test picture in the video format of the factory map, measured on the radio: H.264 Baseline 3.1, 800x480, one reference picture, CAVLC.
 * SPS and PPS are the factory encoder's own bytes. A key unit is one row of uncompressed macroblocks (colour bars and one marker stripe that moves with
 * every key unit) and vertical prediction below it, so the whole picture is coloured columns; the units in between are skipped P pictures. */

#define DCC_TESTPIC_PERIOD 10u      /* every 10th unit is a key unit */
#define DCC_TESTPIC_MAX 24000u

struct dcc_testpic_bits { uint8_t *p; size_t cap, n; uint32_t acc; unsigned bits, zeros; int overflow; };

static inline void dcc_testpic_byte(struct dcc_testpic_bits *w, uint8_t b)
{
    if (w->zeros >= 2u && b <= 3u) { if (w->n < w->cap) w->p[w->n++] = 3u; else w->overflow = 1; w->zeros = 0; }
    if (w->n < w->cap) w->p[w->n++] = b; else w->overflow = 1;
    w->zeros = b ? 0u : w->zeros + 1u;
}

static inline void dcc_testpic_put(struct dcc_testpic_bits *w, uint32_t value, unsigned count)
{
    while (count--) {
        w->acc = (w->acc << 1) | ((value >> count) & 1u);
        if (++w->bits == 8u) { dcc_testpic_byte(w, (uint8_t)w->acc); w->acc = 0; w->bits = 0; }
    }
}

static inline void dcc_testpic_ue(struct dcc_testpic_bits *w, uint32_t v)
{
    unsigned len = 0;
    uint32_t x = v + 1u;
    while (x >> len) ++len;
    dcc_testpic_put(w, 0, len - 1u);
    dcc_testpic_put(w, x, len);
}

static inline void dcc_testpic_raw(struct dcc_testpic_bits *w, const uint8_t *data, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i) { if (w->n < w->cap) w->p[w->n++] = data[i]; else w->overflow = 1; }
    w->zeros = 0;
}

static inline void dcc_testpic_trail(struct dcc_testpic_bits *w)
{
    dcc_testpic_put(w, 1u, 1u);
    while (w->bits) dcc_testpic_put(w, 0, 1u);
}

/* Writes unit number n (0 = key unit) as Annex B and returns its length, 0 when it does not fit. *key is set for a key unit. */
static inline size_t dcc_testpic_unit(uint8_t *out, size_t cap, uint32_t n, int *key)
{
    static const uint8_t head[] = { 0,0,0,1, 0x27,0x42,0x80,0x1f,0x8b,0x95,0x01,0x90,0x7b,0x20,
                                    0,0,0,1, 0x28,0xde,0x01,0xae,0x20 };
    static const uint8_t idr_start[] = { 0,0,0,1, 0x25 }, p_start[] = { 0,0,0,1, 0x21 };
    static const uint8_t bars[8][3] = { {235,128,128}, {210,16,146}, {170,166,16}, {145,54,34}, {106,202,222}, {81,90,240}, {41,240,110}, {16,128,128} };
    struct dcc_testpic_bits w;
    uint32_t in_period = n % DCC_TESTPIC_PERIOD, mbx, mby, i;
    w.p = out; w.cap = cap; w.n = 0; w.acc = 0; w.bits = 0; w.zeros = 0; w.overflow = 0;
    *key = in_period == 0;
    if (*key) {
        uint32_t period = n / DCC_TESTPIC_PERIOD, marker = period % 50u;
        dcc_testpic_raw(&w, head, sizeof(head));
        dcc_testpic_raw(&w, idr_start, sizeof(idr_start));
        dcc_testpic_ue(&w, 0);                  /* first_mb_in_slice */
        dcc_testpic_ue(&w, 7);                  /* slice_type: all I */
        dcc_testpic_ue(&w, 0);                  /* pps id */
        dcc_testpic_put(&w, 0, 14);             /* frame_num */
        dcc_testpic_ue(&w, period & 1u);        /* idr_pic_id */
        dcc_testpic_put(&w, 0, 8);              /* pic_order_cnt_lsb */
        dcc_testpic_ue(&w, 0);                  /* delta_pic_order_cnt_bottom */
        dcc_testpic_put(&w, 0, 2);              /* no_output_of_prior_pics, long_term_reference */
        dcc_testpic_ue(&w, 0);                  /* slice_qp_delta */
        for (mby = 0; mby < 30u; ++mby) {
            for (mbx = 0; mbx < 50u; ++mbx) {
                if (mby == 0) {
                    const uint8_t *c = bars[mbx * 8u / 50u];
                    uint8_t y = c[0], cb = c[1], cr = c[2];
                    if (mbx == marker) { y = c[0] > 120u ? 16u : 235u; cb = 128u; cr = 128u; }
                    dcc_testpic_ue(&w, 25);     /* I_PCM */
                    while (w.bits) dcc_testpic_put(&w, 0, 1);
                    for (i = 0; i < 256u; ++i) dcc_testpic_byte(&w, y);
                    for (i = 0; i < 64u; ++i) dcc_testpic_byte(&w, cb);
                    for (i = 0; i < 64u; ++i) dcc_testpic_byte(&w, cr);
                } else {
                    dcc_testpic_ue(&w, 1);      /* I_16x16, vertical, no coefficients */
                    dcc_testpic_ue(&w, 2);      /* chroma: vertical */
                    dcc_testpic_ue(&w, 0);      /* mb_qp_delta */
                    /* coeff_token "no coefficients" of the luma DC block: its table depends on the neighbours, an I_PCM neighbour counts as 16 */
                    if (mby == 1u) dcc_testpic_put(&w, 3u, 6);
                    else dcc_testpic_put(&w, 1u, 1);
                }
            }
        }
    } else {
        dcc_testpic_raw(&w, p_start, sizeof(p_start));
        dcc_testpic_ue(&w, 0);
        dcc_testpic_ue(&w, 5);                  /* slice_type: all P */
        dcc_testpic_ue(&w, 0);
        dcc_testpic_put(&w, in_period, 14);
        dcc_testpic_put(&w, (2u * in_period) & 255u, 8);
        dcc_testpic_ue(&w, 0);                  /* delta_pic_order_cnt_bottom */
        dcc_testpic_put(&w, 0, 3);              /* no override, no list modification, sliding window marking */
        dcc_testpic_ue(&w, 0);                  /* slice_qp_delta */
        dcc_testpic_ue(&w, 1500);               /* every macroblock skipped */
    }
    dcc_testpic_trail(&w);
    return w.overflow ? 0 : w.n;
}

#endif
