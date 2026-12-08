#ifndef DCC_TSCONF_H
#define DCC_TSCONF_H

#include "dcc_tsf.h"

/* Reader of the optional stream settings file (beta.15): /sdc1/mst2d-carplay-aid/mst2-eu-ts.conf (or /sdc0/...).
 *
 * Why: the numbers of the factory stream of THIS radio and cluster come out of the capture (beta.13, test D). With this file they can be tried
 * in the car without a new build: tools/diagnose.cjs prints a ready-made file from the capture. No file = the defaults of dcc_tsf_default_cfg().
 * A file with ANY error is refused as a whole (defaults stay, the error and its line are logged), never half applied.
 *
 * Format: one "key=value" per line, "#" starts a comment, blanks around key and value are ignored, keys are lower case:
 *   profile=w | u        w = factory-like (dcc_tsf), u = the earlier profile of beta.5 to beta.14 (dcc_ts)
 *   pat_pid, pmt_pid, pcr_pid, video_pid     hexadecimal, with or without 0x
 *   block_packets, block_ms, psi_repeat      decimal
 *   lead_ms                                  decimal milliseconds (stored in 90 kHz ticks)
 *   pes_dts, key_rai, pmt_descriptors        0 or 1
 *   pat_hex, pmt_hex                         376 hexadecimal characters each = one complete 188-byte packet; both or none
 * Unknown keys are counted and ignored (a newer file with an older build still works).
 * No libc: a loop over the bytes only. */

#define DCC_TSCONF_MAX_BYTES 3072u

#define DCC_TSCONF_OK 0
#define DCC_TSCONF_BAD_VALUE 1      /* a known key with a value that is not valid */
#define DCC_TSCONF_BAD_LINE 2       /* a line without "=" or a key that is too long */
#define DCC_TSCONF_BAD_TABLE 3      /* pat_hex / pmt_hex not 376 hex characters, or only one of them */
#define DCC_TSCONF_BAD_CONFIG 4     /* the combination fails dcc_tsf_check_cfg() */
#define DCC_TSCONF_TOO_BIG 5

struct dcc_tsconf_result {
    int status;               /* DCC_TSCONF_* */
    unsigned error_line;      /* 1-based line of the first error, 0 when none */
    unsigned keys;            /* known keys applied */
    unsigned unknown;         /* unknown keys ignored */
    int profile_u;            /* 1: profile=u */
};

static inline int dcc_tsconf_hex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static inline int dcc_tsconf_is(const char *a, size_t an, const char *b)
{
    size_t i;
    for (i = 0; i < an; ++i) if (!b[i] || a[i] != b[i]) return 0;
    return b[an] == 0;
}

/* number in base 10 or 16 (hex digits, optional 0x), up to 0xffffffff; 0 = bad */
static inline int dcc_tsconf_number(const char *v, size_t n, int hex, uint32_t *out)
{
    uint32_t value = 0;
    size_t i = 0;
    if (hex && n > 2 && v[0] == '0' && (v[1] == 'x' || v[1] == 'X')) i = 2;
    if (i >= n) return 0;
    for (; i < n; ++i) {
        int d = dcc_tsconf_hex(v[i]);
        if (hex ? d < 0 : (d < 0 || d > 9)) return 0;
        if (value > (hex ? 0x0fffffffu : 429496729u)) return 0;
        value = hex ? (value << 4) | (uint32_t)d : value * 10u + (uint32_t)d;
    }
    *out = value;
    return 1;
}

static inline int dcc_tsconf_packet(const char *v, size_t n, uint8_t *out)
{
    size_t i;
    if (n != 2u * DCC_TSF_PACKET) return 0;
    for (i = 0; i < DCC_TSF_PACKET; ++i) {
        int hi = dcc_tsconf_hex(v[2 * i]), lo = dcc_tsconf_hex(v[2 * i + 1]);
        if (hi < 0 || lo < 0) return 0;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return 1;
}

/* Parses text into *cfg (which must hold the defaults on entry). On any error *cfg is left as it was and result->profile_u must be ignored. */
static inline void dcc_tsconf_parse(const char *text, size_t length, struct dcc_tsf_cfg *cfg, struct dcc_tsconf_result *result)
{
    struct dcc_tsf_cfg c = *cfg;
    size_t pos = 0;
    unsigned line = 0;
    int have_pat = 0, have_pmt = 0;
    result->status = DCC_TSCONF_OK; result->error_line = 0; result->keys = 0; result->unknown = 0; result->profile_u = 0;
    if (length > DCC_TSCONF_MAX_BYTES) { result->status = DCC_TSCONF_TOO_BIG; return; }
    while (pos < length) {
        size_t start = pos, end, k0, k1, v0, v1, eq;
        uint32_t n;
        ++line;
        while (pos < length && text[pos] != '\n') ++pos;
        end = pos;
        if (pos < length) ++pos;
        while (start < end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r')) ++start;
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) --end;
        if (start == end || text[start] == '#') continue;
        for (eq = start; eq < end && text[eq] != '='; ++eq) {}
        if (eq == end || eq == start) { result->status = DCC_TSCONF_BAD_LINE; result->error_line = line; return; }
        k0 = start; k1 = eq;
        while (k1 > k0 && (text[k1 - 1] == ' ' || text[k1 - 1] == '\t')) --k1;
        v0 = eq + 1; v1 = end;
        while (v0 < v1 && (text[v0] == ' ' || text[v0] == '\t')) ++v0;
        if (k1 - k0 > 24u) { result->status = DCC_TSCONF_BAD_LINE; result->error_line = line; return; }
#define KEY(name) dcc_tsconf_is(text + k0, k1 - k0, name)
#define BAD() do { result->status = DCC_TSCONF_BAD_VALUE; result->error_line = line; return; } while (0)
        if (KEY("profile")) {
            if (dcc_tsconf_is(text + v0, v1 - v0, "w")) result->profile_u = 0;
            else if (dcc_tsconf_is(text + v0, v1 - v0, "u")) result->profile_u = 1;
            else BAD();
        } else if (KEY("pat_pid"))   { if (!dcc_tsconf_number(text + v0, v1 - v0, 1, &n) || n > 0x1fffu) BAD(); c.pat_pid = (uint16_t)n; }
        else if (KEY("pmt_pid"))     { if (!dcc_tsconf_number(text + v0, v1 - v0, 1, &n) || n > 0x1fffu) BAD(); c.pmt_pid = (uint16_t)n; }
        else if (KEY("pcr_pid"))     { if (!dcc_tsconf_number(text + v0, v1 - v0, 1, &n) || n > 0x1fffu) BAD(); c.pcr_pid = (uint16_t)n; }
        else if (KEY("video_pid"))   { if (!dcc_tsconf_number(text + v0, v1 - v0, 1, &n) || n > 0x1fffu) BAD(); c.video_pid = (uint16_t)n; }
        else if (KEY("block_packets")) { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 255u) BAD(); c.block_packets = (uint8_t)n; }
        else if (KEY("block_ms"))    { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 1000u) BAD(); c.block_ms = (uint16_t)n; }
        else if (KEY("psi_repeat"))  { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 255u) BAD(); c.psi_repeat = (uint8_t)n; }
        else if (KEY("lead_ms"))     { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 5000u) BAD(); c.lead_90k = n * 90u; }
        else if (KEY("pes_dts"))     { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 1u) BAD(); c.pes_dts = (uint8_t)n; }
        else if (KEY("key_rai"))     { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 1u) BAD(); c.key_rai = (uint8_t)n; }
        else if (KEY("pmt_descriptors")) { if (!dcc_tsconf_number(text + v0, v1 - v0, 0, &n) || n > 1u) BAD(); c.pmt_descriptors = (uint8_t)n; }
        else if (KEY("pat_hex")) {
            if (!dcc_tsconf_packet(text + v0, v1 - v0, c.pat)) { result->status = DCC_TSCONF_BAD_TABLE; result->error_line = line; return; }
            have_pat = 1;
        } else if (KEY("pmt_hex")) {
            if (!dcc_tsconf_packet(text + v0, v1 - v0, c.pmt)) { result->status = DCC_TSCONF_BAD_TABLE; result->error_line = line; return; }
            have_pmt = 1;
        } else { ++result->unknown; continue; }
#undef KEY
#undef BAD
        ++result->keys;
    }
    if (have_pat != have_pmt) { result->status = DCC_TSCONF_BAD_TABLE; result->error_line = line; return; }
    c.have_tables = (uint8_t)(have_pat && have_pmt);
    if (dcc_tsf_check_cfg(&c)) { result->status = DCC_TSCONF_BAD_CONFIG; result->error_line = 0; return; }
    *cfg = c;
}

#endif
