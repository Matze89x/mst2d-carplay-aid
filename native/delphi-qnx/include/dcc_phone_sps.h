#ifndef DCC_PHONE_SPS_H
#define DCC_PHONE_SPS_H

#include <stddef.h>
#include <stdint.h>

/* The numbers of the picture stream the phone sends, for the event log (beta.26): profile, constraint flags, level, picture size after the cropping rectangle and
 * the number of reference pictures the sequence may use (max_num_ref_frames). Written from the public standard (ITU-T H.264, 7.3.2.1.1 and 7.4.2.1.1); it only
 * READS bytes the caller already holds (the avcC record of the phone's configuration packet) and changes nothing of any stream.
 *
 * Why: the factory stream of this cluster is measured Baseline, level 3.1, 800 x 480 with one reference picture; what the phone sends depends on what /info offers,
 * and the log has to say what it really is (the earlier numbers of the display offer were never proven on this cluster). Only numbers come out, never picture data.
 *
 * No libc, no allocation, no division: static inline, so the library that includes it needs no extra object. */

#define DCC_PHONE_SPS_MAX 128u   /* bytes of the SPS (after removing emulation prevention bytes) that are looked at */

struct dcc_phone_sps {
    uint32_t profile;        /* profile_idc */
    uint32_t flags;          /* the constraint byte (constraint_set0..5 flags and the two reserved bits, as sent) */
    uint32_t level;          /* level_idc (31 = level 3.1) */
    uint32_t refs;           /* max_num_ref_frames */
    uint32_t frame_mbs_only; /* 1 = frames only */
    uint32_t coded_width;    /* macroblock grid, in pixels, before cropping */
    uint32_t coded_height;
    uint32_t width;          /* what the decoder shows: after the cropping rectangle */
    uint32_t height;
};

struct dcc_phone_bits {
    const uint8_t *data;
    uint32_t bits;      /* number of valid bits */
    uint32_t pos;
    int error;          /* set once a read went past the end or a value was not allowed; every later read returns 0 */
};

static inline uint32_t dcc_phone_bit(struct dcc_phone_bits *b)
{
    uint32_t v;
    if (b->error || b->pos >= b->bits) { b->error = 1; return 0; }
    v = (uint32_t)(b->data[b->pos >> 3] >> (7u - (b->pos & 7u))) & 1u;
    ++b->pos;
    return v;
}

static inline uint32_t dcc_phone_u(struct dcc_phone_bits *b, unsigned count)
{
    uint32_t v = 0;
    while (count--) v = (v << 1) | dcc_phone_bit(b);
    return v;
}

/* Exp-Golomb, unsigned: up to 31 leading zeros (a longer prefix is not a number this reader carries) */
static inline uint32_t dcc_phone_ue(struct dcc_phone_bits *b)
{
    unsigned zeros = 0;
    while (!b->error && !dcc_phone_bit(b)) {
        if (++zeros > 31u) { b->error = 1; return 0; }
    }
    if (b->error) return 0;
    return ((1u << zeros) - 1u) + dcc_phone_u(b, zeros);
}

/* signed Exp-Golomb: the value is only skipped (offsets, scaling list deltas), the sign matters for the scaling list arithmetic */
static inline int32_t dcc_phone_se(struct dcc_phone_bits *b)
{
    uint32_t k = dcc_phone_ue(b);
    return (k & 1u) ? (int32_t)((k >> 1) + 1u) : -(int32_t)(k >> 1);
}

static inline int dcc_phone_has_chroma_fields(uint32_t profile)
{
    return profile == 100u || profile == 110u || profile == 122u || profile == 244u || profile == 44u || profile == 83u || profile == 86u ||
           profile == 118u || profile == 128u || profile == 138u || profile == 139u || profile == 134u || profile == 135u;
}

static inline void dcc_phone_skip_scaling_list(struct dcc_phone_bits *b, unsigned size)
{
    int32_t last = 8, next = 8;
    unsigned j;
    for (j = 0; j < size && !b->error; ++j) {
        if (next != 0) next = (int32_t)(((uint32_t)(last + dcc_phone_se(b) + 256)) & 255u);
        if (next != 0) last = next;
    }
}

/* nal = ONE sequence parameter set NAL unit from its header byte (nal_unit_type 7), emulation prevention bytes (00 00 03) still in.
 * 0 = read, *out is filled; -1 = not an SPS, cut off before the fields that are needed, or a value this reader does not carry (*out is then not written). */
static inline int dcc_phone_sps_parse(const uint8_t *nal, size_t length, struct dcc_phone_sps *out)
{
    uint8_t raw[DCC_PHONE_SPS_MAX];
    struct dcc_phone_bits b;
    struct dcc_phone_sps s;
    uint32_t chroma = 1u, separate = 0u, mbs_w, map_h, crop_l = 0, crop_r = 0, crop_t = 0, crop_b = 0, i, n = 0, zeros = 0, poc;
    if (!nal || !out || length < 5u || (nal[0] & 0x1fu) != 7u) return -1;
    for (i = 1; i < length && n < DCC_PHONE_SPS_MAX; ++i) {   /* remove the emulation prevention bytes: 00 00 03 -> 00 00 */
        uint8_t c = nal[i];
        if (zeros >= 2u && c == 3u) { zeros = 0; continue; }
        zeros = c == 0u ? zeros + 1u : 0u;
        raw[n++] = c;
    }
    b.data = raw; b.bits = n * 8u; b.pos = 0; b.error = 0;
    s.profile = dcc_phone_u(&b, 8);
    s.flags = dcc_phone_u(&b, 8);
    s.level = dcc_phone_u(&b, 8);
    (void)dcc_phone_ue(&b);   /* seq_parameter_set_id */
    if (dcc_phone_has_chroma_fields(s.profile)) {
        chroma = dcc_phone_ue(&b);
        if (chroma > 3u) return -1;
        if (chroma == 3u) separate = dcc_phone_u(&b, 1);
        (void)dcc_phone_ue(&b);   /* bit_depth_luma_minus8 */
        (void)dcc_phone_ue(&b);   /* bit_depth_chroma_minus8 */
        (void)dcc_phone_u(&b, 1); /* qpprime_y_zero_transform_bypass_flag */
        if (dcc_phone_u(&b, 1)) {   /* seq_scaling_matrix_present_flag */
            unsigned lists = chroma != 3u ? 8u : 12u, k;
            for (k = 0; k < lists && !b.error; ++k)
                if (dcc_phone_u(&b, 1)) dcc_phone_skip_scaling_list(&b, k < 6u ? 16u : 64u);
        }
    }
    (void)dcc_phone_ue(&b);   /* log2_max_frame_num_minus4 */
    poc = dcc_phone_ue(&b);
    if (poc > 2u) return -1;
    if (poc == 0u) {
        (void)dcc_phone_ue(&b);   /* log2_max_pic_order_cnt_lsb_minus4 */
    } else if (poc == 1u) {
        uint32_t cycle, k;
        (void)dcc_phone_u(&b, 1);   /* delta_pic_order_always_zero_flag */
        (void)dcc_phone_se(&b);     /* offset_for_non_ref_pic */
        (void)dcc_phone_se(&b);     /* offset_for_top_to_bottom_field */
        cycle = dcc_phone_ue(&b);
        if (cycle > 255u) return -1;
        for (k = 0; k < cycle && !b.error; ++k) (void)dcc_phone_se(&b);
    }
    s.refs = dcc_phone_ue(&b);
    (void)dcc_phone_u(&b, 1);   /* gaps_in_frame_num_value_allowed_flag */
    mbs_w = dcc_phone_ue(&b) + 1u;
    map_h = dcc_phone_ue(&b) + 1u;
    s.frame_mbs_only = dcc_phone_u(&b, 1);
    if (!s.frame_mbs_only) (void)dcc_phone_u(&b, 1);   /* mb_adaptive_frame_field_flag */
    (void)dcc_phone_u(&b, 1);   /* direct_8x8_inference_flag */
    if (dcc_phone_u(&b, 1)) {   /* frame_cropping_flag */
        crop_l = dcc_phone_ue(&b); crop_r = dcc_phone_ue(&b); crop_t = dcc_phone_ue(&b); crop_b = dcc_phone_ue(&b);
    }
    if (b.error || mbs_w == 0u || mbs_w > 1024u || map_h == 0u || map_h > 1024u || s.refs > 16u) return -1;
    s.coded_width = mbs_w * 16u;
    s.coded_height = (s.frame_mbs_only ? 1u : 2u) * map_h * 16u;
    {
        uint32_t cat = separate ? 0u : chroma;
        uint32_t unit_x = cat == 0u ? 1u : (cat == 3u ? 1u : 2u);
        uint32_t unit_y = (cat == 0u ? 1u : (cat == 1u ? 2u : 1u)) * (s.frame_mbs_only ? 1u : 2u);
        uint32_t cut_x, cut_y;
        if (crop_l > s.coded_width || crop_r > s.coded_width || crop_t > s.coded_height || crop_b > s.coded_height) return -1;
        cut_x = (crop_l + crop_r) * unit_x;
        cut_y = (crop_t + crop_b) * unit_y;
        if (cut_x >= s.coded_width || cut_y >= s.coded_height) return -1;
        s.width = s.coded_width - cut_x;
        s.height = s.coded_height - cut_y;
    }
    *out = s;
    return 0;
}

/* The avcC record of a configuration packet (version 1, profile, compatibility, level, length size, number of SPS, then the first SPS with its 16-bit length).
 * length = the bytes the caller holds (may be less than the record: the first SPS must be inside them). Same return values as dcc_phone_sps_parse(). */
static inline int dcc_phone_sps_from_avcc(const uint8_t *avcc, size_t length, struct dcc_phone_sps *out)
{
    size_t sps_length;
    if (!avcc || length < 9u || avcc[0] != 1u || (avcc[5] & 0x1fu) < 1u) return -1;
    sps_length = ((size_t)avcc[6] << 8) | avcc[7];
    if (sps_length < 5u || 8u + sps_length > length) return -1;
    return dcc_phone_sps_parse(avcc + 8, sps_length, out);
}

#endif
