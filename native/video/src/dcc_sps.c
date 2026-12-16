#include "dcc_sps.h"

/* The reader of the bits of the RBSP (the NAL unit without its header byte and without the emulation prevention bytes). */
struct bits {
    uint8_t bytes[DCC_SPS_MAX_BYTES];
    unsigned used;      /* bytes in bytes[] */
    unsigned pos;       /* next bit */
    int bad;            /* a read went past the end or a code was not valid: everything after it is 0 and the verdict is "no" */
};

static uint32_t read_bit(struct bits *b)
{
    uint32_t v;
    if (b->pos >= b->used * 8u) { b->bad = 1; return 0u; }
    v = (uint32_t)((b->bytes[b->pos >> 3] >> (7u - (b->pos & 7u))) & 1u);
    ++b->pos;
    return v;
}

static uint32_t read_bits(struct bits *b, unsigned n)
{
    uint32_t v = 0;
    while (n--) v = (v << 1) | read_bit(b);
    return v;
}

/* ue(v): k zeros, a 1, k more bits give 2^k - 1 + those bits. k up to 31 (a code that long cannot belong to a sensible SPS and is refused above 31). */
static uint32_t read_ue(struct bits *b)
{
    unsigned zeros = 0;
    uint32_t tail;
    while (!read_bit(b)) {
        if (b->bad) return 0u;
        if (++zeros > 31u) { b->bad = 1; return 0u; }
    }
    if (b->bad) return 0u;
    tail = zeros ? read_bits(b, zeros) : 0u;
    return ((uint32_t)1u << zeros) - 1u + tail;
}

/* se(v) is only skipped over (offsets and scaling deltas): its size is that of the matching ue(v) */
static void skip_se(struct bits *b) { (void)read_ue(b); }

/* scaling_list(): up to 64 deltas; the list ends early when nextScale becomes 0 */
static void skip_scaling_list(struct bits *b, unsigned size)
{
    int last = 8, next = 8;
    unsigned j;
    for (j = 0; j < size && !b->bad; ++j) {
        if (next != 0) {
            uint32_t code = read_ue(b);
            int delta = (code & 1u) ? (int)((code + 1u) >> 1) : -(int)(code >> 1);   /* se(v): 1 -> +1, 2 -> -1, 3 -> +2 ... */
            next = (int)(((uint32_t)last + (uint32_t)delta + 256u) & 255u);   /* unsigned: a garbage delta (the standard allows -128..127) wraps instead of overflowing an int */
        }
        if (next != 0) last = next;
    }
}

static int has_chroma_fields(unsigned profile)
{
    return profile == 100 || profile == 110 || profile == 122 || profile == 244 || profile == 44 || profile == 83 || profile == 86 ||
           profile == 118 || profile == 128 || profile == 138 || profile == 139 || profile == 134 || profile == 135;
}

int dcc_sps_parse(const uint8_t *nal, size_t length, struct dcc_sps_info *out)
{
    struct bits b;
    struct dcc_sps_info s;
    unsigned zeros = 0, i;
    uint32_t chroma = 1u, separate = 0u, frame_mbs_only, w_mbs, h_units, crop[4] = {0u, 0u, 0u, 0u};
    uint32_t crop_x, crop_y, coded_w, coded_h, cut_x, cut_y, ref_frames;
    size_t k;
    if (!nal || !out || length < 5u || (nal[0] & 0x1fu) != 7u) return -1;
    b.used = 0; b.pos = 0; b.bad = 0;
    for (k = 1; k < length && b.used < DCC_SPS_MAX_BYTES; ++k) {   /* RBSP: the emulation prevention byte (a 03 after two zeros) is not data */
        uint8_t c = nal[k];
        if (zeros >= 2u && c == 3u) { zeros = 0u; continue; }
        zeros = c == 0u ? zeros + 1u : 0u;
        b.bytes[b.used++] = c;
    }
    for (i = b.used; i < DCC_SPS_MAX_BYTES; ++i) b.bytes[i] = 0;
    s.profile_idc = (uint8_t)read_bits(&b, 8);
    s.constraint_flags = (uint8_t)read_bits(&b, 8);
    s.level_idc = (uint8_t)read_bits(&b, 8);
    (void)read_ue(&b);                                             /* seq_parameter_set_id */
    if (has_chroma_fields(s.profile_idc)) {
        unsigned lists;
        chroma = read_ue(&b);                                      /* chroma_format_idc */
        if (chroma > 3u) return -1;
        if (chroma == 3u) separate = read_bit(&b);                 /* separate_colour_plane_flag */
        (void)read_ue(&b);                                         /* bit_depth_luma_minus8 */
        (void)read_ue(&b);                                         /* bit_depth_chroma_minus8 */
        (void)read_bit(&b);                                        /* qpprime_y_zero_transform_bypass_flag */
        if (read_bit(&b)) {                                        /* seq_scaling_matrix_present_flag */
            lists = chroma != 3u ? 8u : 12u;
            for (i = 0; i < lists && !b.bad; ++i)
                if (read_bit(&b)) skip_scaling_list(&b, i < 6u ? 16u : 64u);
        }
    }
    (void)read_ue(&b);                                             /* log2_max_frame_num_minus4 */
    switch (read_ue(&b)) {                                         /* pic_order_cnt_type */
    case 0:
        (void)read_ue(&b);                                         /* log2_max_pic_order_cnt_lsb_minus4 */
        break;
    case 1: {
        uint32_t cycle;
        (void)read_bit(&b);                                        /* delta_pic_order_always_zero_flag */
        skip_se(&b);                                               /* offset_for_non_ref_pic */
        skip_se(&b);                                               /* offset_for_top_to_bottom_field */
        cycle = read_ue(&b);                                       /* num_ref_frames_in_pic_order_cnt_cycle */
        if (cycle > 255u) return -1;
        while (cycle-- && !b.bad) skip_se(&b);                     /* offset_for_ref_frame[i] */
        break;
    }
    case 2:
        break;
    default:
        return -1;
    }
    ref_frames = read_ue(&b);                                      /* max_num_ref_frames */
    (void)read_bit(&b);                                            /* gaps_in_frame_num_value_allowed_flag */
    w_mbs = read_ue(&b);                                           /* pic_width_in_mbs_minus1 */
    h_units = read_ue(&b);                                         /* pic_height_in_map_units_minus1 */
    frame_mbs_only = read_bit(&b);
    if (!frame_mbs_only) (void)read_bit(&b);                       /* mb_adaptive_frame_field_flag */
    (void)read_bit(&b);                                            /* direct_8x8_inference_flag */
    if (read_bit(&b)) {                                            /* frame_cropping_flag */
        for (i = 0; i < 4u; ++i) crop[i] = read_ue(&b);            /* left, right, top, bottom (in crop units) */
    }
    if (b.bad) return -1;
    if (w_mbs >= 1024u || h_units >= 1024u) return -1;             /* above 16384 pixels: no stream of this project, and no room for a wrong guess */
    coded_w = (w_mbs + 1u) * 16u;
    coded_h = (2u - frame_mbs_only) * (h_units + 1u) * 16u;
    /* crop units (7.4.2.1.1): ChromaArrayType 0 (4:0:0, or three separate planes): 1 x (2 - frame_mbs_only); 4:2:0: 2 x 2*(2 - frame_mbs_only); 4:2:2: 2 x (2 - frame_mbs_only);
     * 4:4:4 (together): 1 x (2 - frame_mbs_only) */
    crop_x = (chroma == 1u || chroma == 2u) && !separate ? 2u : 1u;
    crop_y = (2u - frame_mbs_only) * ((chroma == 1u && !separate) ? 2u : 1u);
    if (crop[0] >= 16384u || crop[1] >= 16384u || crop[2] >= 16384u || crop[3] >= 16384u) return -1;
    cut_x = (crop[0] + crop[1]) * crop_x;
    cut_y = (crop[2] + crop[3]) * crop_y;
    if (cut_x >= coded_w || cut_y >= coded_h) return -1;           /* a cropping rectangle that leaves nothing */
    s.max_num_ref_frames = (uint8_t)(ref_frames > 255u ? 255u : ref_frames);
    for (i = 0; i < 4u; ++i) s.crop[i] = (uint16_t)crop[i];
    s.chroma_format_idc = (uint8_t)chroma;
    s.frame_mbs_only = (uint8_t)frame_mbs_only;
    s.coded_width = coded_w;
    s.coded_height = coded_h;
    s.width = coded_w - cut_x;
    s.height = coded_h - cut_y;
    *out = s;
    return 0;
}
