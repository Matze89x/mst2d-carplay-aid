/* Host test of the SPS size reader (src/dcc_sps.c, beta.25).
 *  - REAL parameter sets: the vectors are the ones of test/h264probe.test.cjs (libx264 streams, checked against ffprobe: size with cropping, interlaced, 4:2:2, 4:4:4,
 *    10 bit, 4:0:0, HRD in the VUI), the hand-built one with a scaling matrix (cross-checked against the header trace of ffmpeg there), and the SPS of the avcC that the
 *    iPhone sent in the car (the 41-byte record of native/video/tests/avc_test.c).
 *  - SPS built here bit by bit: the cropping units of every chroma format and of fields, poc type 1, sizes that must be refused.
 *  - every cut-off of every vector: never a crash, never another size. */
#include "dcc_sps.h"
#include "dcc_directfit.h"
#include <stdio.h>
#include <string.h>

#define CHECK(cond, text) do { if (!(cond)) { fprintf(stderr, "FAILED: %s (line %d)\n", (text), __LINE__); return 1; } } while (0)

struct vector { const char *name, *hex; unsigned profile, level, chroma, frame_mbs_only, width, height; };

static const struct vector vectors[] = {
    { "base31", "6742c01fda0320f6c044000003000400000300c83c60ca80", 66, 31, 1, 1, 800, 480 },
    { "main40", "674d4028eca02807b60220000003002000000781e30632c0", 77, 40, 1, 1, 1280, 480 },
    { "high41b", "67640029acd9407805bb0110000003001000000303c0f1831960", 100, 41, 1, 1, 1920, 720 },
    { "high31", "6764001facb605a1ed8088000003000800000300f078c197", 100, 31, 1, 1, 720, 480 },
    { "crop1080", "6742c028da01e0089f97011000000300100000030320f1832a", 66, 40, 1, 1, 1920, 1080 },   /* coded 1088 rows, cropped to 1080 */
    { "interl", "6764001eacd940a063f3e022000003000200000300643e28532c", 100, 30, 1, 0, 640, 360 },
    { "y422", "677a001ebcd940a02ff89c0440000003004000000c83c58b6580", 122, 30, 2, 1, 640, 360 },
    { "y444", "67f4001e919b281405ff1380880000030008000003019078b16cb0", 244, 30, 3, 1, 640, 360 },
    { "y10", "676e001ea6cd940a02ff97011000000300100000030320f162d960", 110, 30, 1, 1, 640, 360 },
    { "gray", "6764001ef3650280bfe27016c80000030008000003019078b16cb0", 100, 30, 0, 1, 640, 360 },
    { "hd60", "67640020acb200a00b760220000003002000000f0c90001e848003d09c9a700f183248", 100, 32, 1, 1, 1280, 720 },
    { "cqm", "6764001eacd940a02ff97011000003000100000300320f162d96", 100, 30, 1, 1, 640, 360 },
    { "scaling matrix in the SPS", "6764001fad846549249249249049fffffffffffffffd6c05005b90", 100, 31, 1, 1, 1280, 720 },
    /* the SPS of the 41-byte avcC the iPhone sent in the car: High, level 3.0, 1010 x 376 after cropping (coded 1024 x 384: crop right 7 and bottom 4, both in units of 2) */
    { "iPhone avcC of the car", "2764001eac13145010031e2259b808683036822119" "60", 100, 30, 1, 1, 1010, 376 },
};

static unsigned hexval(char c) { return (unsigned)(c <= '9' ? c - '0' : c - 'a' + 10); }
static size_t from_hex(const char *hex, uint8_t *out)
{
    size_t n = 0;
    while (hex[0] && hex[1]) { out[n++] = (uint8_t)((hexval(hex[0]) << 4) | hexval(hex[1])); hex += 2; }
    return n;
}

/* a bit writer for SPS built here */
struct bw { uint8_t b[160]; unsigned bits; };
static void put_bit(struct bw *w, unsigned v) { if (v) w->b[w->bits >> 3] |= (uint8_t)(0x80u >> (w->bits & 7u)); ++w->bits; }
static void put_bits(struct bw *w, uint32_t v, unsigned n) { while (n--) put_bit(w, (v >> n) & 1u); }
static void put_ue(struct bw *w, uint32_t v)
{
    unsigned zeros = 0;
    uint32_t x = v + 1u;
    while ((x >> (zeros + 1u)) != 0u) ++zeros;
    put_bits(w, 0, zeros);
    put_bits(w, x, zeros + 1u);
}
static void put_se(struct bw *w, int v) { put_ue(w, v > 0 ? (uint32_t)(2 * v - 1) : (uint32_t)(-2 * v)); }
/* the NAL unit: header 0x67, the bits, the stop bit, padding; no emulation prevention needed unless the caller made 00 00 0x */
static size_t finish(struct bw *w, uint8_t *nal)
{
    size_t n;
    put_bit(w, 1);
    nal[0] = 0x67;
    n = (w->bits + 7u) >> 3;
    memcpy(nal + 1, w->b, n);
    return n + 1u;
}

/* a baseline-style SPS: profile 66 has no chroma fields (4:2:0); high = 1 writes profile 100 with the chroma fields chroma/separate/scaling */
struct spec { unsigned profile, chroma, separate, scaling, frame_mbs_only, w_mbs_minus1, h_units_minus1, poc_type, crop_flag, crop[4]; };
static size_t build(const struct spec *s, uint8_t *nal)
{
    struct bw w;
    unsigned i;
    memset(&w, 0, sizeof(w));
    put_bits(&w, s->profile, 8); put_bits(&w, 0, 8); put_bits(&w, 30, 8);
    put_ue(&w, 0);                                              /* seq_parameter_set_id */
    if (s->profile >= 100) {
        put_ue(&w, s->chroma);
        if (s->chroma == 3) put_bit(&w, s->separate);
        put_ue(&w, 0); put_ue(&w, 0); put_bit(&w, 0);           /* bit depths, qpprime */
        put_bit(&w, s->scaling);
        if (s->scaling) {
            unsigned lists = s->chroma != 3 ? 8u : 12u;
            for (i = 0; i < lists; ++i) {
                if (i == 0) { put_bit(&w, 1); put_se(&w, -8); }                         /* list 0: nextScale 0 at once = default list, ends after one delta */
                else if (i == 1) { unsigned j; put_bit(&w, 1); for (j = 0; j < 16; ++j) put_se(&w, j == 0 ? 3 : 0); }   /* 16 deltas: scale 11 all the way */
                else if (i == 6) { unsigned j; put_bit(&w, 1); for (j = 0; j < 64; ++j) put_se(&w, j == 0 ? -2 : 0); } /* 64 deltas */
                else put_bit(&w, 0);
            }
        }
    }
    put_ue(&w, 4);                                              /* log2_max_frame_num_minus4 */
    put_ue(&w, s->poc_type);
    if (s->poc_type == 0) put_ue(&w, 4);
    else if (s->poc_type == 1) {
        put_bit(&w, 0); put_se(&w, -3); put_se(&w, 2); put_ue(&w, 3);
        put_se(&w, 1); put_se(&w, -1); put_se(&w, 5);
    }
    put_ue(&w, 2);                                              /* max_num_ref_frames */
    put_bit(&w, 0);
    put_ue(&w, s->w_mbs_minus1);
    put_ue(&w, s->h_units_minus1);
    put_bit(&w, s->frame_mbs_only);
    if (!s->frame_mbs_only) put_bit(&w, 0);
    put_bit(&w, 1);                                             /* direct_8x8_inference_flag */
    put_bit(&w, s->crop_flag);
    if (s->crop_flag) for (i = 0; i < 4; ++i) put_ue(&w, s->crop[i]);
    put_bit(&w, 0);                                             /* vui_parameters_present_flag */
    return finish(&w, nal);
}

static int expect(const char *what, const struct spec *s, unsigned width, unsigned height)
{
    uint8_t nal[200];
    struct dcc_sps_info info;
    size_t n = build(s, nal);
    if (dcc_sps_parse(nal, n, &info)) { fprintf(stderr, "FAILED: %s: refused\n", what); return 1; }
    if (info.width != width || info.height != height) { fprintf(stderr, "FAILED: %s: %ux%u, expected %ux%u\n", what, info.width, info.height, width, height); return 1; }
    return 0;
}
static int refused(const char *what, const struct spec *s)
{
    uint8_t nal[200];
    struct dcc_sps_info info;
    size_t n = build(s, nal);
    memset(&info, 0x77, sizeof(info));
    if (dcc_sps_parse(nal, n, &info) == 0) { fprintf(stderr, "FAILED: %s: accepted (%ux%u)\n", what, info.width, info.height); return 1; }
    if (info.width != 0x77777777u) { fprintf(stderr, "FAILED: %s: the result was written although the SPS was refused\n", what); return 1; }
    return 0;
}

int main(void)
{
    uint8_t nal[300];
    struct dcc_sps_info info;
    size_t i, n, cut;
    struct spec base = { 66, 1, 0, 0, 1, 49, 29, 2, 0, {0, 0, 0, 0} };   /* 800 x 480 baseline */

    /* ---- the real vectors ---- */
    for (i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i) {
        const struct vector *v = &vectors[i];
        n = from_hex(v->hex, nal);
        memset(&info, 0, sizeof(info));
        if (dcc_sps_parse(nal, n, &info)) { fprintf(stderr, "FAILED: %s: refused\n", v->name); return 1; }
        if (info.width != v->width || info.height != v->height) { fprintf(stderr, "FAILED: %s: %ux%u, expected %ux%u\n", v->name, info.width, info.height, v->width, v->height); return 1; }
        if (info.profile_idc != v->profile || info.level_idc != v->level || info.chroma_format_idc != v->chroma || info.frame_mbs_only != v->frame_mbs_only) {
            fprintf(stderr, "FAILED: %s: profile/level/chroma/frame_mbs_only read as %u/%u/%u/%u\n", v->name, info.profile_idc, info.level_idc, info.chroma_format_idc, info.frame_mbs_only); return 1; }
        if (info.coded_width < info.width || info.coded_height < info.height || (info.coded_width & 15u) || (info.coded_height & 15u)) { fprintf(stderr, "FAILED: %s: coded size %ux%u\n", v->name, info.coded_width, info.coded_height); return 1; }
        /* the same SPS cut off anywhere: never a crash, and when it is accepted, never another size (a VUI after the cropping fields may be missing) */
        for (cut = 0; cut <= n; ++cut) {
            struct dcc_sps_info part;
            memset(&part, 0, sizeof(part));
            if (dcc_sps_parse(nal, cut, &part) == 0 && (part.width != v->width || part.height != v->height)) {
                fprintf(stderr, "FAILED: %s cut to %zu bytes: read as %ux%u\n", v->name, cut, part.width, part.height); return 1; }
            if (cut < 8u) CHECK(dcc_sps_parse(nal, cut, &part) != 0, "an SPS cut inside its first fields is refused");
        }
    }
    {   /* the iPhone: 1024 x 384 coded, the crop of 14 x 8 pixels leaves 1010 x 376 */
        n = from_hex("2764001eac13145010031e2259b80868303682211960", nal);
        CHECK(dcc_sps_parse(nal, n, &info) == 0 && info.coded_width == 1024u && info.coded_height == 384u && info.width == 1010u && info.height == 376u, "the iPhone's SPS: coded 1024 x 384, shown 1010 x 376");
        CHECK(info.profile_idc == 100u && info.level_idc == 30u && info.constraint_flags == 0u, "profile High, level 3.0");
        CHECK(info.max_num_ref_frames == 4u && info.crop[0] == 0u && info.crop[1] == 7u && info.crop[2] == 0u && info.crop[3] == 4u, "beta.26: 4 reference pictures, cropping rectangle 0 / 7 / 0 / 4 (right 7, bottom 4, in units of 2)");
    }

    /* ---- built here: cropping units (7.4.2.1.1) ---- */
    CHECK(expect("baseline 800 x 480, no cropping", &base, 800, 480) == 0, "baseline");
    base.crop_flag = 1; base.crop[1] = 3; base.crop[3] = 4;                  /* 4:2:0 frame: x unit 2, y unit 2: 6 and 8 pixels */
    CHECK(expect("4:2:0 frame, crop right 3 bottom 4", &base, 794, 472) == 0, "420 frame crop");
    {   uint8_t nal2[200];
        struct dcc_sps_info cinfo;
        size_t cn = build(&base, nal2);
        CHECK(dcc_sps_parse(nal2, cn, &cinfo) == 0 && cinfo.max_num_ref_frames == 2u && cinfo.crop[0] == 0u && cinfo.crop[1] == 3u && cinfo.crop[2] == 0u && cinfo.crop[3] == 4u,
              "beta.26: the built SPS: 2 reference pictures, the cropping fields as written");
    }
    base.crop[0] = 1; base.crop[2] = 1;                                      /* left and top as well */
    CHECK(expect("4:2:0 frame, crop on all four sides", &base, 792, 470) == 0, "420 all sides");
    {   struct spec f = { 66, 1, 0, 0, 0, 39, 11, 2, 1, {0, 5, 0, 2} };      /* fields: 12 map units are 24 macroblock rows = 384; x unit 2, y unit 4 */
        CHECK(expect("4:2:0 interlaced", &f, 630, 376) == 0, "420 fields");
    }
    {   struct spec s422 = { 122, 2, 0, 0, 1, 39, 22, 2, 1, {0, 1, 0, 3} };  /* 4:2:2 frame: x unit 2, y unit 1 */
        CHECK(expect("4:2:2 frame", &s422, 638, 365) == 0, "422 frame");
        s422.frame_mbs_only = 0; s422.h_units_minus1 = 11;                   /* 4:2:2 fields: y unit 2 */
        CHECK(expect("4:2:2 fields", &s422, 638, 378) == 0, "422 fields");
    }
    {   struct spec s444 = { 244, 3, 0, 0, 1, 39, 22, 2, 1, {2, 3, 4, 5} };  /* 4:4:4: both units 1 */
        CHECK(expect("4:4:4 frame", &s444, 640 - 5, 368 - 9) == 0, "444 frame");
        s444.separate = 1; s444.frame_mbs_only = 0; s444.h_units_minus1 = 11;   /* three separate planes = ChromaArrayType 0: x unit 1, y unit 2 for fields */
        CHECK(expect("4:4:4 separate planes, fields", &s444, 635, 384 - 18) == 0, "444 separate fields");
    }
    {   struct spec s400 = { 100, 0, 0, 0, 1, 39, 22, 2, 1, {1, 1, 1, 1} };  /* 4:0:0: units 1 and 1 */
        CHECK(expect("4:0:0 frame", &s400, 638, 366) == 0, "400 frame");
        s400.frame_mbs_only = 0; s400.h_units_minus1 = 11;
        CHECK(expect("4:0:0 fields", &s400, 638, 384 - 4) == 0, "400 fields");
    }
    /* ---- built here: other syntax in front of the size ---- */
    {   struct spec poc1 = { 66, 1, 0, 0, 1, 79, 44, 1, 0, {0, 0, 0, 0} };   /* poc type 1 with a 3-entry cycle: its offsets have to be skipped bit-exact */
        CHECK(expect("poc type 1", &poc1, 1280, 720) == 0, "poc type 1");
    }
    {   struct spec sm = { 100, 1, 0, 1, 1, 79, 44, 0, 0, {0, 0, 0, 0} };    /* a scaling matrix of 8 lists: default, 16 deltas, absent, 64 deltas, absent */
        CHECK(expect("High with a scaling matrix", &sm, 1280, 720) == 0, "scaling matrix");
        sm.chroma = 3; sm.profile = 244;                                      /* 12 lists */
        CHECK(expect("High 4:4:4 with a scaling matrix (12 lists)", &sm, 1280, 720) == 0, "scaling matrix 12 lists");
    }
    /* ---- what must be refused ---- */
    {   struct spec s = base;
        s.crop_flag = 0;
        s.w_mbs_minus1 = 1024;                       CHECK(refused("1025 macroblocks wide", &s) == 0, "too wide");
        s.w_mbs_minus1 = 49; s.h_units_minus1 = 1024; CHECK(refused("1025 macroblock rows", &s) == 0, "too high");
        s.h_units_minus1 = 29; s.poc_type = 3;       CHECK(refused("poc type 3 does not exist", &s) == 0, "poc type 3");
        s.poc_type = 2; s.crop_flag = 1; s.crop[0] = 200; s.crop[1] = 200; s.crop[2] = 0; s.crop[3] = 0;
        CHECK(refused("cropping that takes the whole width", &s) == 0, "crop all");
        s.crop[0] = 0; s.crop[1] = 399; CHECK(expect("cropping that leaves 2 pixels", &s, 2, 480) == 0, "crop to 2");
        s.crop[1] = 400; CHECK(refused("cropping that leaves none", &s) == 0, "crop to none");
        s.crop[1] = 0; s.crop[3] = 240; CHECK(refused("cropping that takes the whole height", &s) == 0, "crop all rows");
        s.crop[3] = 0xffffffu; CHECK(refused("an absurd crop value", &s) == 0, "absurd crop");
    }
    {   struct spec s = { 100, 4, 0, 0, 1, 49, 29, 2, 0, {0, 0, 0, 0} };       /* chroma_format_idc 4 does not exist */
        CHECK(refused("chroma_format_idc 4", &s) == 0, "chroma 4");
    }
    n = from_hex("68ebe3cb20", nal);
    CHECK(dcc_sps_parse(nal, n, &info) != 0, "a PPS (NAL type 8) is not an SPS");
    n = from_hex("6764001f", nal);
    CHECK(dcc_sps_parse(nal, n, &info) != 0, "four bytes are not enough");
    CHECK(dcc_sps_parse(NULL, 30, &info) != 0 && dcc_sps_parse(nal, 30, NULL) != 0 && dcc_sps_parse(nal, 0, &info) != 0, "no pointer, no data");
    {   uint8_t zeros[64];                       /* garbage: only zeros (an ue that never ends) */
        memset(zeros, 0, sizeof(zeros)); zeros[0] = 0x67;
        CHECK(dcc_sps_parse(zeros, sizeof(zeros), &info) != 0, "zeros: refused");
    }
    {   /* beta.38: does the stream of the phone have the size of the window of this car's cluster (dcc_directfit.h, asked before the direct way is used) */
        static const uint8_t pps[] = { 0, 0, 0, 1, 0x68, 0xeb, 0xe3, 0xcb, 0x20, 0, 0, 0, 1, 0x65, 0x88, 0x84 };
        uint8_t au[400];
        struct spec big = { 66, 1, 0, 0, 1, 49, 29, 2, 0, {0, 0, 0, 0} };      /* 800 x 480 */
        size_t len, m;
        au[0] = 0; au[1] = 0; au[2] = 0; au[3] = 1;
        len = 4u + build(&big, au + 4); memcpy(au + len, pps, sizeof(pps)); m = len + sizeof(pps);
        CHECK(dcc_directfit(au, m, 1u) == 1, "800 x 480 stream, 12.3 inch cluster: fits");
        CHECK(dcc_directfit(au, m, 2u) == 0, "800 x 480 stream, 10.25 inch cluster: does not fit");
        CHECK(dcc_directfit(au, m, 0u) == -1 && dcc_directfit(au, m, 3u) == -1, "cluster not known: cannot tell");
        CHECK(dcc_directfit(au, len, 1u) == 1, "the SPS is the last thing in the unit: still read");
        CHECK(dcc_directfit(au + 1, m - 1u, 2u) == 0, "three byte start code: the same");
        len = 4u + from_hex("2764001eac13145010031e2259b808683036822119" "60", au + 4); memcpy(au + len, pps, sizeof(pps)); m = len + sizeof(pps);
        CHECK(dcc_directfit(au, m, 2u) == 1, "the iPhone's 1010 x 376 stream, 10.25 inch cluster: fits");
        CHECK(dcc_directfit(au, m, 1u) == 0, "the iPhone's 1010 x 376 stream, 12.3 inch cluster: does not fit");
        CHECK(dcc_directfit(pps, sizeof(pps), 1u) == -1, "a unit without an SPS: cannot tell");
        CHECK(dcc_directfit(NULL, 40u, 1u) == -1 && dcc_directfit(au, 0u, 1u) == -1 && dcc_directfit(au, 3u, 1u) == -1, "no data: cannot tell");
        au[4] = 0x67; au[5] = 0; au[6] = 0; au[7] = 0; au[8] = 0; au[9] = 0;
        CHECK(dcc_directfit(au, 10u, 1u) == -1, "an SPS that cannot be read: cannot tell");
        {   uint32_t w = 7u, h = 9u;      /* the two steps apart: the size is kept from a key unit, the cluster may be known later */
            CHECK(dcc_directfit_size(au, 10u, &w, &h) == 0 && w == 7u && h == 9u, "unreadable: the kept size is not touched");
            CHECK(dcc_directfit_size(pps, sizeof(pps), &w, &h) == 0 && w == 7u, "no SPS: the kept size is not touched");
            au[0] = 0; au[1] = 0; au[2] = 0; au[3] = 1; len = 4u + build(&big, au + 4);
            CHECK(dcc_directfit_size(au, len, &w, &h) == 1 && w == 800u && h == 480u, "size read from the key unit");
            CHECK(dcc_directfit_match(0u, w, h) == -1 && dcc_directfit_match(1u, w, h) == 1 && dcc_directfit_match(2u, w, h) == 0, "the same size against no cluster, the 12.3 and the 10.25 inch one");
            CHECK(dcc_directfit_match(1u, 0u, 0u) == -1 && dcc_directfit_match(2u, 1010u, 0u) == -1, "no size yet: cannot tell");
            CHECK(dcc_directfit_match(2u, 1010u, 376u) == 1 && dcc_directfit_match(2u, 1024u, 384u) == 0 && dcc_directfit_match(1u, 800u, 376u) == 0, "only the exact window fits");
        }
    }
    puts("SPS size reader checks passed");
    return 0;
}
