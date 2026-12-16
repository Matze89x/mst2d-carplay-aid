/* Host test (hosted libc, no radio): the reader of the sequence parameter set of the phone's stream (include/dcc_phone_sps.h): profile, constraint flags, level,
 * picture size after cropping, number of reference pictures. The vectors are the two streams measured on this cluster's radio (the factory stream: Baseline,
 * level 3.1, 800 x 480, one reference picture; the phone's stream as offered until beta.25: High, level 3.1, 1010 x 376, four reference pictures) and
 * hand-built sets for every branch of the syntax (cropping units, field coding, chroma formats, scaling lists, picture order count types, emulation prevention).
 * Nothing here is a picture; the bytes are parameter sets only. */
#include <stddef.h>
#include "../include/dcc_phone_sps.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

/* the avcC record of the phone's configuration packet (41 bytes), in two pieces */
#define AVCC_PHONE "0164001fffe100162764001fac13145010" "031e2259b8086830368221196001000428ee3cb002000000"

/* a bit writer to build sets by hand */
struct w { uint8_t b[160]; unsigned bits; };
static void put(struct w *w, uint32_t v, unsigned n) { while (n--) { unsigned bit = (v >> n) & 1u; if (!(w->bits & 7u)) w->b[w->bits >> 3] = 0; if (bit) w->b[w->bits >> 3] |= (uint8_t)(0x80u >> (w->bits & 7u)); ++w->bits; } }
static void ue(struct w *w, uint32_t v) { uint32_t x = v + 1u; unsigned len = 0; while ((x >> len) > 1u) ++len; put(w, 0, len); put(w, x, len + 1u); }
static void se(struct w *w, int32_t v) { ue(w, v > 0 ? (uint32_t)(2 * v - 1) : (uint32_t)(-2 * v)); }
static unsigned finish(struct w *w) { put(w, 1, 1); while (w->bits & 7u) put(w, 0, 1); return w->bits >> 3; }   /* rbsp trailing bits */

struct opt { uint32_t profile, flags, level, chroma, separate, scaling, poc_type, refs, mbs_w, map_h, fmo, crop, cl, cr, ct, cb, lsb; };
static struct opt base(void)
{
    struct opt o = { 100, 0, 31, 1, 0, 0, 0, 4, 64, 24, 1, 0, 0, 0, 0, 0, 4 };
    return o;
}
/* header byte 0x67 and the set; returns the length */
static unsigned build(uint8_t *nal, const struct opt *o)
{
    struct w w;
    unsigned n, i;
    w.bits = 0;
    put(&w, o->profile, 8); put(&w, o->flags, 8); put(&w, o->level, 8);
    ue(&w, 0);
    if (dcc_phone_has_chroma_fields(o->profile)) {
        ue(&w, o->chroma);
        if (o->chroma == 3u) put(&w, o->separate, 1);
        ue(&w, 0); ue(&w, 0); put(&w, 0, 1);
        put(&w, o->scaling ? 1u : 0u, 1);
        if (o->scaling) {
            unsigned lists = o->chroma != 3u ? 8u : 12u, k, j;
            for (k = 0; k < lists; ++k) {
                if (k == 1u || k == 6u) { put(&w, 1, 1); for (j = 0; j < (k < 6u ? 16u : 64u); ++j) se(&w, j == 0u ? 5 : (j == 1u ? -3 : 0)); }   /* a list with changing values, the rest repeat the last: delta 0 */
                else put(&w, 0, 1);
            }
        }
    }
    ue(&w, 0);
    ue(&w, o->poc_type);
    if (o->poc_type == 0u) ue(&w, o->lsb);
    else if (o->poc_type == 1u) { put(&w, 0, 1); se(&w, -1); se(&w, 2); ue(&w, 3); se(&w, 1); se(&w, -2); se(&w, 7); }
    ue(&w, o->refs);
    put(&w, 0, 1);
    ue(&w, o->mbs_w - 1u); ue(&w, o->map_h - 1u);
    put(&w, o->fmo, 1);
    if (!o->fmo) put(&w, 1, 1);
    put(&w, 1, 1);
    put(&w, o->crop ? 1u : 0u, 1);
    if (o->crop) { ue(&w, o->cl); ue(&w, o->cr); ue(&w, o->ct); ue(&w, o->cb); }
    put(&w, 0, 1);   /* vui_parameters_present_flag */
    n = finish(&w);
    nal[0] = 0x67;
    for (i = 0; i < n; ++i) nal[1 + i] = w.b[i];
    return n + 1u;
}
static int hex(char c) { return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10; }
static unsigned bytes(const char *h, uint8_t *o) { unsigned n = 0; while (h[0] && h[1]) { o[n++] = (uint8_t)(hex(h[0]) * 16 + hex(h[1])); h += 2; } return n; }

int main(void)
{
    uint8_t buf[200], nal[160];
    struct dcc_phone_sps s;
    struct opt o;
    unsigned n;

    /* the factory stream of this cluster (SPS of its capture, structure only): Baseline, constraint byte 0x80, level 3.1, 800 x 480, one reference picture */
    n = bytes("2742801f8b9501907b20", buf);
    CHECK(n == 10u && dcc_phone_sps_parse(buf, n, &s) == 0, "factory SPS is read");
    CHECK(s.profile == 66u && s.flags == 0x80u && s.level == 31u, "factory: Baseline (66), constraint byte 0x80, level 3.1");
    CHECK(s.width == 800u && s.height == 480u && s.refs == 1u && s.frame_mbs_only == 1u, "factory: 800 x 480, one reference picture, frames only");
    CHECK(s.coded_width == 800u && s.coded_height == 480u, "factory: no cropping, the coded size is the picture");

    /* the phone's stream as it was offered until beta.25: the avcC record of its configuration packet (n = 41 in the capture) */
    n = bytes(AVCC_PHONE, buf);
    CHECK(n == 41u && dcc_phone_sps_from_avcc(buf, n, &s) == 0, "phone avcC is read");
    CHECK(s.profile == 100u && s.flags == 0u && s.level == 31u, "phone: High (100), no constraint flags, level 3.1");
    CHECK(s.width == 1010u && s.height == 376u && s.refs == 4u, "phone: 1010 x 376 after cropping, four reference pictures");
    CHECK(s.coded_width == 1024u && s.coded_height == 384u && s.frame_mbs_only == 1u, "phone: coded 1024 x 384 (the cropping takes 14 and 8)");

    /* the avcC wrapper */
    n = bytes(AVCC_PHONE, buf);
    CHECK(dcc_phone_sps_from_avcc(buf, 8u + 22u, &s) == 0, "avcC: exactly the first SPS is enough");
    CHECK(dcc_phone_sps_from_avcc(buf, 8u + 21u, &s) == -1, "avcC: an SPS cut off by the caller's length is unreadable");
    CHECK(dcc_phone_sps_from_avcc(buf, 8u, &s) == -1 && dcc_phone_sps_from_avcc(buf, 0u, &s) == -1 && dcc_phone_sps_from_avcc(NULL, 41u, &s) == -1, "avcC: too short, empty, NULL");
    buf[0] = 2;
    CHECK(dcc_phone_sps_from_avcc(buf, 41u, &s) == -1, "avcC: another version is refused");
    buf[0] = 1; buf[5] = 0xe0;
    CHECK(dcc_phone_sps_from_avcc(buf, 41u, &s) == -1, "avcC: no SPS counted");
    buf[5] = 0xe1; buf[6] = 0xff; buf[7] = 0xff;
    CHECK(dcc_phone_sps_from_avcc(buf, 41u, &s) == -1, "avcC: a length that runs past the data");
    buf[6] = 0; buf[7] = 3;
    CHECK(dcc_phone_sps_from_avcc(buf, 41u, &s) == -1, "avcC: an SPS of 3 bytes is no SPS");
    s.width = 77u;
    CHECK(dcc_phone_sps_parse(NULL, 10u, &s) == -1 && dcc_phone_sps_parse(buf, 10u, NULL) == -1, "NULL arguments");
    n = bytes("2842801f8b9501907b20", buf);
    CHECK(dcc_phone_sps_parse(buf, n, &s) == -1 && s.width == 77u, "not NAL type 7: refused, the result is not written");

    /* hand-built sets: the syntax branches */
    o = base();
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.profile == 100u && s.level == 31u && s.refs == 4u && s.width == 1024u && s.height == 384u, "built: High, 64 x 24 macroblocks, no cropping, 4 references");
    o = base(); o.crop = 1; o.cr = 7; o.cb = 4;   /* 4:2:0 frames: the units are 2 and 2 */
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1010u && s.height == 376u, "cropping in 4:2:0 frame mode: units of 2 pixels (right 7 -> 14, bottom 4 -> 8)");
    o = base(); o.crop = 1; o.cl = 3; o.ct = 2; o.cr = 1; o.cb = 1;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1024u - 8u && s.height == 384u - 6u, "cropping on all four sides");
    o = base(); o.fmo = 0; o.map_h = 12; o.crop = 1; o.cb = 2;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.frame_mbs_only == 0u && s.coded_height == 384u && s.height == 384u - 8u, "field coding: the height map is in macroblock pairs, the vertical crop unit is 4 in 4:2:0");
    o = base(); o.chroma = 3; o.crop = 1; o.cr = 5; o.cb = 3;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1024u - 5u && s.height == 384u - 3u, "4:4:4: the crop unit is 1");
    o = base(); o.chroma = 3; o.separate = 1; o.crop = 1; o.cr = 6;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1024u - 6u, "4:4:4 with separate colour planes: monochrome units");
    o = base(); o.chroma = 2; o.crop = 1; o.cr = 2; o.cb = 2;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1024u - 4u && s.height == 384u - 2u, "4:2:2: horizontal unit 2, vertical unit 1");
    o = base(); o.chroma = 0; o.crop = 1; o.cr = 5; o.cb = 3;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1024u - 5u && s.height == 384u - 3u, "monochrome: unit 1");
    o = base(); o.scaling = 1; o.crop = 1; o.cr = 7; o.cb = 4;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1010u && s.height == 376u && s.refs == 4u, "scaling lists in the set are skipped correctly (the fields after them are still right)");
    o = base(); o.chroma = 3; o.scaling = 1; o.crop = 1; o.cr = 7;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1024u - 7u && s.refs == 4u, "twelve scaling lists in 4:4:4");
    o = base(); o.poc_type = 1; o.crop = 1; o.cr = 7; o.cb = 4;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.width == 1010u && s.height == 376u && s.refs == 4u, "picture order count type 1 with an offset cycle");
    o = base(); o.poc_type = 2; o.refs = 1;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.refs == 1u, "picture order count type 2");
    o = base(); o.profile = 66; o.flags = 0xc0; o.level = 40; o.refs = 3; o.mbs_w = 120; o.map_h = 68;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.profile == 66u && s.flags == 0xc0u && s.level == 40u && s.width == 1920u && s.height == 1088u && s.refs == 3u, "a profile without chroma fields: Baseline 1920 x 1088, flags 0xc0, level 4.0");
    o = base(); o.refs = 16;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && s.refs == 16u, "16 references is the largest value");
    o = base(); o.refs = 17;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == -1, "17 references is not allowed");

    /* values that are not allowed */
    o = base(); o.crop = 1; o.cr = 600;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == -1, "a cropping rectangle that takes more than the picture");
    o = base(); o.crop = 1; o.cr = 256; o.cl = 256;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == -1, "a cropping rectangle that takes the whole width");
    o = base(); o.poc_type = 3;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == -1, "picture order count type 3 does not exist");
    o = base(); o.chroma = 4;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == -1, "chroma format 4 does not exist");
    o = base(); o.mbs_w = 1025;
    n = build(nal, &o);
    CHECK(dcc_phone_sps_parse(nal, n, &s) == -1, "a width of more than 1024 macroblocks is not carried");

    /* cut off at every length: never a crash, never a wrong read of a set that is cut before its end; the complete one is read */
    o = base(); o.crop = 1; o.cr = 7; o.cb = 4;
    n = build(nal, &o);
    {
        unsigned len, ok = 0, bad = 0;
        for (len = 0; len <= n; ++len) { if (dcc_phone_sps_parse(nal, len, &s) == 0) { ++ok; if (s.width != 1010u || s.height != 376u) ++bad; } }
        CHECK(bad == 0, "cut off at any length: whatever is read is right");
        CHECK(dcc_phone_sps_parse(nal, n, &s) == 0 && ok >= 1u, "the complete set is read");
        CHECK(dcc_phone_sps_parse(nal, 8u, &s) == -1, "a set cut off before the cropping fields is unreadable");
    }
    /* emulation prevention bytes: a set whose bits contain two zero bytes in a row (a very long log2_max_pic_order_cnt_lsb prefix) is sent with 00 00 03 */
    {
        unsigned tries, found = 0;
        for (tries = 0; tries < 4000u && !found; ++tries) {
            uint8_t esc[200]; unsigned i, m = 0, zeros = 0;
            o = base(); o.profile = (tries & 1u) ? 66u : 100u; o.chroma = (tries >> 1) & 3u; o.flags = 0; o.level = 31; o.refs = 2; o.mbs_w = 50; o.map_h = 30; o.lsb = (0x400000u << ((tries >> 3) % 3u)) - 1u - ((tries >> 6) % 7u); o.refs = (tries >> 9) % 16u; if (o.refs < 2u) o.refs = 2u;
            n = build(nal, &o);
            for (i = 0; i < n; ++i) {
                if (i >= 1u && zeros >= 2u && nal[i] <= 3u) { esc[m++] = 3; zeros = 0; }
                esc[m++] = nal[i];
                zeros = nal[i] == 0u ? zeros + 1u : 0u;
            }
            if (m == n) continue;
            found = 1;
            CHECK(dcc_phone_sps_parse(esc, m, &s) == 0 && s.refs == o.refs && s.width == 800u && s.height == 480u, "emulation prevention bytes are removed before reading");
            CHECK(m > n, "the escaped form is longer than the set itself");
        }
        CHECK(found, "a set that needs an escape byte was built");
    }

    /* the exp-Golomb reader on its own: the longest prefix it carries, and a prefix that is too long */
    {
        struct dcc_phone_bits b;
        static const uint8_t z[8] = { 0, 0, 0, 0, 0, 0, 0, 0x80 };
        static const uint8_t ok31[10] = { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 };
        b.data = z; b.bits = 64; b.pos = 0; b.error = 0;
        (void)dcc_phone_ue(&b);
        CHECK(b.error, "56 zero bits before the one: not a number this reader carries");
        b.data = ok31; b.bits = 80; b.pos = 0; b.error = 0;
        CHECK(dcc_phone_ue(&b) == 0x7fffffffu && !b.error, "a prefix of 31 zero bits (the longest) is read");
        b.pos = 0; b.bits = 10; b.error = 0;
        (void)dcc_phone_ue(&b);
        CHECK(b.error, "a prefix that runs past the end of the data is an error");
        b.error = 0; b.pos = 0; b.bits = 0;
        CHECK(dcc_phone_u(&b, 8) == 0 && b.error, "reading past the end sets the error and returns 0");
    }

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "PHONE SPS HOST TEST FAILED\n" : "PHONE SPS HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
