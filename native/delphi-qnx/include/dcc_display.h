#ifndef DCC_DISPLAY_H
#define DCC_DISPLAY_H

#include <stddef.h>
#include <stdint.h>

/* The numbers of the display entry the radio writes into its /info answer for the cluster (beta.26): the size in pixels, the physical size in millimetres, the
 * safe area, and the frame rate offered to the phone. The phone chooses the profile, level, picture size and number of reference pictures of its stream from them,
 * so they decide whether the stream is one the cluster can show.
 *
 * Without a file (from beta.36) the numbers of the cluster in this car apply (dcc_display_for): 12.3" 800 x 480, 193 x 116 mm, safe area 127/60/546/318 (0.5.1.10, was 127/52/546/346; beta.48 to 0.5.2.7 moved the upper edge to 108 with the speed limit sign on, gone in 0.5.2.8),
 * 20 frames/s; 10.25" 1010 x 376, 244 x 91 mm, safe area 0/38/1010/262, 12 frames/s through the factory encoder and 15 with the picture directly.
 * dcc_display_default() holds the reference values of the time before (1010 x 376, safe area 365/46/280/280, 20 frames/s) and is used by the tests only.
 * The numbers offered until beta.25 (safe area 0/58/1010/248) stay possible with a file (dcc_display_earlier()).
 *
 * The file mst2-eu-display.conf, looked for in this order, the FIRST one that exists decides (even when it is refused: then the standard applies):
 *   DCC_DISPLAY_FILE_RAM      /dev/shmem/mst2-eu-display.conf             (for trying over Telnet, gone after switch-off)
 *   DCC_DISPLAY_FILE_SD1/_SD0 /sdc1|0/mst2d-carplay-aid/mst2-eu-display.conf   (the same folder as mst2-eu-ts.conf)
 *   DCC_DISPLAY_FILE_KEEP     /extbin/apps/mst2-eu-carplay-maps/display.conf    (stays in the radio)
 * read at every /info request (the start of a connection).
 *
 * Format, like mst2-eu-ts.conf: one "key=value" per line, "#" starts a comment, blanks around key and value are ignored, keys are lower case, values are
 * plain decimal numbers:
 *   width, height     pixels, 160 to 2048 each
 *   mm_w, mm_h        millimetres, 20 to 1000 each; left out = from the pixels at the density above (193 x 116 mm for 800 x 480)
 *   safe_x, safe_y, safe_w, safe_h    the safe area inside the display; all four or none (none = the standard one; the whole display if width or height are given)
 *   fps               1 to 20
 *   view              0 to 5 (beta.38, written by the menu): 0 = normal, 1 = middle part only for the vehicle, 2 = a larger display in millimetres (more map),
 *                     3 = both; 0.5.1: 4 = a still larger display (most map), 5 = that with the middle part. Bit 0 = middle, the rest = the size. It names no size: the numbers come from the cluster of this car (dcc_display_view), so a file written before the cluster
 *                     was recognised cannot carry the size of the other one. Keys given beside it count after it.
 * The upper edge of the safe area is a choice of the menu as well (beta.49, its own RAM file, dcc_display_top()).
 * The WHOLE file is refused when any line is wrong (an unknown key, a repeated key, a value that is not a plain number or outside its range, a safe area that
 * leaves the display, more than DCC_DISPLAY_MAX_BYTES bytes): the standard stays, the status and the line are logged. Never applied half.
 * No libc: a loop over the bytes only; no division by a variable. */

#define DCC_DISPLAY_MAX_BYTES 1024u

#define DCC_DISPLAY_FILE_RAM "/dev/shmem/mst2-eu-display.conf"
#define DCC_DISPLAY_FILE_SD1 "/sdc1/mst2d-carplay-aid/mst2-eu-display.conf"
#define DCC_DISPLAY_FILE_SD0 "/sdc0/mst2d-carplay-aid/mst2-eu-display.conf"
#define DCC_DISPLAY_FILE_KEEP "/extbin/apps/mst2-eu-carplay-maps/display.conf"

#define DCC_DISPLAY_OK 0
#define DCC_DISPLAY_BAD_VALUE 1     /* a known key with a value that is not a plain number or is outside its range */
#define DCC_DISPLAY_BAD_LINE 2      /* a line without "=" or a key that is too long */
#define DCC_DISPLAY_UNKNOWN_KEY 3
#define DCC_DISPLAY_DUPLICATE 4     /* the same key twice */
#define DCC_DISPLAY_BAD_SAFE 5      /* only some of the four safe_* keys, or the safe area is not inside the display */
#define DCC_DISPLAY_TOO_BIG 6

struct dcc_display {
    uint32_t width, height;         /* pixels */
    uint32_t mm_w, mm_h;            /* millimetres */
    uint32_t safe_x, safe_y, safe_w, safe_h;
    uint32_t fps;                   /* the ceiling offered to the phone (1..20) */
};

struct dcc_display_result {
    int status;                     /* DCC_DISPLAY_* */
    unsigned error_line;            /* 1-based line of the first error, 0 when none (or the error is not tied to a line) */
    unsigned keys;                  /* keys applied */
    unsigned safe;                  /* 1 = the file names the four safe_* keys itself (the upper edge of the menu then does not count) */
};

/* a plain decimal number of n digits (n checked by the caller) */
static inline int dcc_display_number_at(const char *v, size_t n, uint32_t *out)
{
    uint32_t value = 0;
    size_t i;
    for (i = 0; i < n; ++i) value = value * 10u + (uint32_t)(v[i] - '0');
    *out = value;
    return 1;
}

#define DCC_DISPLAY_VIEW_MAX 5u          /* 0.5.1: views 4 and 5 = the third size ("most map"), without and with the middle part */

static inline void dcc_display_default(struct dcc_display *d)
{
    d->width = 1010u; d->height = 376u;
    d->mm_w = 244u; d->mm_h = 91u;
    d->safe_x = 365u; d->safe_y = 46u; d->safe_w = 280u; d->safe_h = 280u;
    d->fps = 20u;
}

/* Both clusters in one package (beta.36): the numbers without a file follow the cluster of the car (dcc_aid.h). Kind 2 (10.25") gets the numbers driven in
 * a Polo with that cluster, every other value (kind 1, or not known yet) the numbers driven with the 12.3" cluster. */
static inline void dcc_display_for_kind(struct dcc_display *d, uint32_t kind)
{
    if (kind == 2u) {
        d->width = 1010u; d->height = 376u; d->mm_w = 244u; d->mm_h = 91u;
        d->safe_x = 0u; d->safe_y = 38u; d->safe_w = 1010u; d->safe_h = 262u; d->fps = 12u;   /* 12: what the factory encoder passes on (dcc_display_for) */
    } else {
        d->width = 800u; d->height = 480u; d->mm_w = 193u; d->mm_h = 116u;
        d->safe_x = 127u; d->safe_y = 60u; d->safe_w = 546u; d->safe_h = 318u; d->fps = 12u;   /* 0.5.1.10: rows 60 to 378, was 52 to 398: photos of 0.5.0 from a car show the card at 52 touching the frame of the cluster's window (at 60 just clear of it) and the arrival time panel cut at the lower edge */
          /* 0.5.1.8: was 20; two cars measured that the factory encoder passes on about 10 to 12 here too */
    }
}

/* 0.5.2.8: the rule of beta.48 is gone. It moved the upper edge of the 12.3" safe area from 60 to row 108 as soon as the speed limit sign of the phone was
 * switched on, so that the sign stayed clear of the second header line of the cluster. Photos from cars showed the price: the turn card then sits far down in
 * the map. Now the switch of the sign changes no edge; who wants the sign lower chooses the row in the menu ("Upper edge of the map"). */

/* beta.49: the upper edge of the safe area as a choice of the menu ("Upper edge of the map"), for both clusters. The RAM file DCC_DISPLAY_TOP_FILE holds
 * "auto" (or does not exist): nothing changes, the rule above applies. Or it holds a picture row as a plain number (the menu offers 0 to 160 in steps of 20):
 * the safe area then starts at that row, whatever the sign switch says. Its lower edge and its sides stay; "more map" only changes the millimetres, so the row
 * means the same place in every view. A row that would leave fewer than DCC_DISPLAY_TOP_KEEP rows is not applied. A display file that names the four safe_*
 * keys itself still decides (result.safe). Applied AFTER the display file, because the view "middle" of the 10.25" cluster sets an upper edge of its own. */
#define DCC_DISPLAY_TOP_FILE "/dev/shmem/mst2-eu-feat-top"
#define DCC_DISPLAY_TOP_KEEP 120u

/* 1 = the text is a row (one to three digits, then the end, a blank or a line end); 0 = "auto" or anything else */
static inline int dcc_display_top_read(const char *text, size_t length, uint32_t *row)
{
    size_t n = 0;
    while (n < length && text[n] >= '0' && text[n] <= '9') ++n;
    if (n < 1u || n > 3u) return 0;
    if (n < length && text[n] != '\n' && text[n] != '\r' && text[n] != ' ' && text[n] != '\t') return 0;
    return dcc_display_number_at(text, n, row);
}

/* 0.5.1.10: the lower edge as a choice of the menu ("Lower edge of the map"), like the upper one. The RAM file DCC_DISPLAY_BOTTOM_FILE holds "auto" (or does
 * not exist): nothing changes. Or it holds the number of picture rows to keep free at the lower edge (the menu offers 0 to 160 in steps of 20): the safe area
 * then ends at height - rows. Read with dcc_display_top_read(). Not applied when fewer than DCC_DISPLAY_TOP_KEEP rows would be left. */
/* 0.5.1.12: the second view area for the wide view of the 12.3 inch cluster (small dials): the same picture, the cards may use columns 64 to 736 instead
 * of 127 to 673. Estimated from a video of the factory map in both views (the wide map gains about 96 columns on each side; two thirds of that are used).
 * Only for the standard sides: with the cards in the middle, with own numbers, on the 10.25 inch cluster (whole width already) there is no second area. */
#define DCC_DISPLAY_WIDE_X 64u
#define DCC_DISPLAY_WIDE_W 672u
static inline int dcc_display_wide(const struct dcc_display *d, uint32_t kind, struct dcc_display *wide)
{
    if (kind != 1u || d->width != 800u || d->safe_x != 127u || d->safe_w != 546u) return 0;
    *wide = *d;
    wide->safe_x = DCC_DISPLAY_WIDE_X;
    wide->safe_w = DCC_DISPLAY_WIDE_W;
    return 1;
}

#define DCC_DISPLAY_BOTTOM_FILE "/dev/shmem/mst2-eu-feat-bottom"

/* 0.5.2.4: where the phone puts its turn card, arrival time and sign, as a choice of the menu ("Position of the displays"): the left half, the middle or the
 * right half of the band between the dials. The RAM file DCC_DISPLAY_SIDE_FILE holds "auto" (or does not exist): nothing changes. First character l = left,
 * p = middle, r = right. The band is the standard one of the cluster: columns 127 to 673 on the 12.3 inch cluster (the safe area driven there), columns 154
 * to 858 on the 10.25 inch one (the part of the picture between its side panels, as tetesh/mst2-delphi-mod describes it). The area gets half the band; its
 * upper and lower edge stay. The picture itself is not changed, and the navigation app still decides where it draws. NOT driven in a car yet. */
#define DCC_DISPLAY_SIDE_FILE "/dev/shmem/mst2-eu-feat-side"
/* 0.5.3.21: the row of the menu has five choices, the first character of the file decides: b (or no file, or anything unknown) = "Small", between the
 * dials; f = "Large"; l and r = left and right half; x = "Off", the phone draws no displays of its own (dcc_display_none, the map alone is asked for).
 * p (middle) of earlier versions still works for a file that holds it. */
static inline int dcc_display_none(char side) { return side == 'x'; }
/* 1 = applied */
static inline int dcc_display_side(struct dcc_display *d, uint32_t kind, char side)
{
    uint32_t band_x = kind == 2u ? 154u : 127u, band_w = kind == 2u ? 704u : 546u, part = band_w / 2u;
    if (d->width != (kind == 2u ? 1010u : 800u)) return 0;
    if (side == 'l') d->safe_x = band_x;
    else if (side == 'p') d->safe_x = band_x + (band_w - part) / 2u;
    else if (side == 'r') d->safe_x = band_x + band_w - part;
    else if (side == 'f') {   /* 0.5.3.21: "Large" - the wide area of the full map view: columns 64 to 736 (12.3 inch), 154 to 858 (10.25 inch) */
        if (kind != 2u && (d->safe_x != 127u || d->safe_w != 546u)) return 0;
        d->safe_x = kind == 2u ? band_x : DCC_DISPLAY_WIDE_X;
        d->safe_w = kind == 2u ? band_w : DCC_DISPLAY_WIDE_W;
        return 1;
    }
    else return 0;
    d->safe_w = part;
    return 1;
}

/* 0.5.3.20: the 10.25 inch cluster without a choice ("Automatic"). Its view with the round dials shows only the middle of the picture; no cluster of any
 * car in our logs names its view to the radio, so the view cannot be followed. The phone's displays therefore go into the window between the dials, where
 * both views show them: columns 365 to 645 (the numbers tehfalcon/mst2-nar-carplay-maps drove on this cluster; tetesh/mst2-delphi-mod names 376 to 636).
 * Upper and lower edge stay. Only while the sides are the standard ones (whole width); "Left" and "Right" of the menu stay for the full map view.
 * 1 = applied. NOT driven in a car yet. */
#define DCC_DISPLAY_BETWEEN_X 365u
#define DCC_DISPLAY_BETWEEN_W 280u
static inline int dcc_display_between(struct dcc_display *d, uint32_t kind)
{
    if (kind != 2u || d->width != 1010u || d->safe_x != 0u || d->safe_w != 1010u) return 0;
    d->safe_x = DCC_DISPLAY_BETWEEN_X;
    d->safe_w = DCC_DISPLAY_BETWEEN_W;
    return 1;
}

/* 1 = applied */
static inline int dcc_display_bottom(struct dcc_display *d, uint32_t rows)
{
    uint32_t bottom;
    if (rows >= d->height) return 0;
    bottom = d->height - rows;
    if (bottom < d->safe_y + DCC_DISPLAY_TOP_KEEP) return 0;
    d->safe_h = bottom - d->safe_y;
    return 1;
}

/* 1 = applied */
static inline int dcc_display_top(struct dcc_display *d, uint32_t row)
{
    uint32_t bottom = d->safe_y + d->safe_h;
    if (row + DCC_DISPLAY_TOP_KEEP > bottom) return 0;
    d->safe_h = bottom - row;
    d->safe_y = row;
    return 1;
}

/* beta.38: the frame rate without a file goes by the way of the picture too. Through the factory encoder only about 12 pictures a second reach the 10.25"
 * cluster, whatever the phone sends (measured in a Polo): asking for more only decodes pictures nobody sees. The direct way was driven with 15. */
static inline void dcc_display_for(struct dcc_display *d, uint32_t kind, int direct)
{
    dcc_display_for_kind(d, kind);
    if (direct) d->fps = kind == 2u ? 15u : 20u;      /* 0.5.1.8: the 12.3" cluster keeps 20 on the direct way (no decoder works there) */
}

/* The views of the menu on the numbers of the cluster (d holds them on entry). "More" and "middle" for the 12.3" cluster are computed, not tried in a car. */
static inline void dcc_display_view(struct dcc_display *d, uint32_t kind, uint32_t view)
{
    int middle = (view & 1u) != 0u;
    uint32_t size = view >> 1;      /* 0 = as the cluster is, 1 = 1.3 times the millimetres (more map), 2 = 1.6 times (0.5.1: most map); the pixels never change */
    if (kind == 2u) {
        if (size == 1u) { d->mm_w = 317u; d->mm_h = 118u; }
        else if (size >= 2u) { d->mm_w = 390u; d->mm_h = 146u; }
        if (middle) { d->safe_x = 375u; d->safe_y = 38u; d->safe_w = 260u; d->safe_h = 298u; }
    } else {
        if (size == 1u) { d->mm_w = 251u; d->mm_h = 151u; }
        else if (size >= 2u) { d->mm_w = 309u; d->mm_h = 186u; }
        if (middle) { d->safe_x = 270u; d->safe_w = 260u; }   /* upper and lower edge stay what they are */
    }
}

/* The numbers offered until beta.25 (what a file can set to get them back). */
static inline void dcc_display_earlier(struct dcc_display *d)
{
    d->width = 1010u; d->height = 376u;
    d->mm_w = 244u; d->mm_h = 91u;
    d->safe_x = 0u; d->safe_y = 58u; d->safe_w = 1010u; d->safe_h = 248u;
    d->fps = 20u;
}

/* millimetres for a number of pixels at the density 1010 pixels : 244 mm, rounded (the divisor is a constant: no helper function is needed) */
static inline uint32_t dcc_display_mm_for(uint32_t pixels)
{
    return (pixels * 244u + 505u) / 1010u;
}

static inline int dcc_display_is(const char *a, size_t an, const char *b)
{
    size_t i;
    for (i = 0; i < an; ++i) if (!b[i] || a[i] != b[i]) return 0;
    return b[an] == 0;
}

/* a plain decimal number of one to five digits, nothing else */
static inline int dcc_display_number(const char *v, size_t n, uint32_t *out)
{
    uint32_t value = 0;
    size_t i;
    if (n < 1u || n > 5u) return 0;
    for (i = 0; i < n; ++i) {
        if (v[i] < '0' || v[i] > '9') return 0;
        value = value * 10u + (uint32_t)(v[i] - '0');
    }
    *out = value;
    return 1;
}

/* Parses text into *d (which must hold the numbers of the cluster on entry). On any error *d is left as it was. kind: the cluster, for the key "view". */
static inline void dcc_display_parse_for(const char *text, size_t length, struct dcc_display *d, struct dcc_display_result *result, uint32_t kind)
{
    static const char *const names[10] = { "width", "height", "mm_w", "mm_h", "safe_x", "safe_y", "safe_w", "safe_h", "fps", "view" };
    uint32_t value[10];
    unsigned have = 0, k;
    size_t pos = 0;
    unsigned line = 0;
    struct dcc_display c;
    result->status = DCC_DISPLAY_OK; result->error_line = 0; result->keys = 0; result->safe = 0;
    if (length > DCC_DISPLAY_MAX_BYTES) { result->status = DCC_DISPLAY_TOO_BIG; return; }
    for (k = 0; k < 10u; ++k) value[k] = 0;
    while (pos < length) {
        size_t start = pos, end, k0, k1, v0, v1, eq;
        uint32_t n = 0;
        int found = -1;
        ++line;
        while (pos < length && text[pos] != '\n') ++pos;
        end = pos;
        if (pos < length) ++pos;
        while (start < end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r')) ++start;
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) --end;
        if (start == end || text[start] == '#') continue;
        for (eq = start; eq < end && text[eq] != '='; ++eq) {}
        if (eq == end || eq == start) { result->status = DCC_DISPLAY_BAD_LINE; result->error_line = line; return; }
        k0 = start; k1 = eq;
        while (k1 > k0 && (text[k1 - 1] == ' ' || text[k1 - 1] == '\t')) --k1;
        v0 = eq + 1; v1 = end;
        while (v0 < v1 && (text[v0] == ' ' || text[v0] == '\t')) ++v0;
        if (k1 - k0 > 12u) { result->status = DCC_DISPLAY_BAD_LINE; result->error_line = line; return; }
        for (k = 0; k < 10u; ++k) if (dcc_display_is(text + k0, k1 - k0, names[k])) found = (int)k;
        if (found < 0) { result->status = DCC_DISPLAY_UNKNOWN_KEY; result->error_line = line; return; }
        if (have & (1u << found)) { result->status = DCC_DISPLAY_DUPLICATE; result->error_line = line; return; }
        if (!dcc_display_number(text + v0, v1 - v0, &n)) { result->status = DCC_DISPLAY_BAD_VALUE; result->error_line = line; return; }
        if (found <= 1) { if (n < 160u || n > 2048u) { result->status = DCC_DISPLAY_BAD_VALUE; result->error_line = line; return; } }
        else if (found <= 3) { if (n < 20u || n > 1000u) { result->status = DCC_DISPLAY_BAD_VALUE; result->error_line = line; return; } }
        else if (found <= 7) { if (n > 2048u) { result->status = DCC_DISPLAY_BAD_VALUE; result->error_line = line; return; } }
        else if (found == 8) { if (n < 1u || n > 20u) { result->status = DCC_DISPLAY_BAD_VALUE; result->error_line = line; return; } }
        else { if (n > DCC_DISPLAY_VIEW_MAX) { result->status = DCC_DISPLAY_BAD_VALUE; result->error_line = line; return; } }
        value[found] = n;
        have |= 1u << found;
        ++result->keys;
    }
    c = *d;      /* beta.37: a file that names only some keys builds on what the caller chose (the numbers of the cluster in this car), not on a fixed standard */
    if (have & 0x200u) dcc_display_view(&c, kind, value[9]);
    if (have & 1u) c.width = value[0];
    if (have & 2u) c.height = value[1];
    c.mm_w = (have & 4u) ? value[2] : ((have & 1u) ? dcc_display_mm_for(c.width) : c.mm_w);
    c.mm_h = (have & 8u) ? value[3] : ((have & 2u) ? dcc_display_mm_for(c.height) : c.mm_h);
    if (have & 0xf0u) {
        if ((have & 0xf0u) != 0xf0u) { result->status = DCC_DISPLAY_BAD_SAFE; return; }
        c.safe_x = value[4]; c.safe_y = value[5]; c.safe_w = value[6]; c.safe_h = value[7];
    } else if (have & 3u) {
        c.safe_x = 0u; c.safe_y = 0u; c.safe_w = c.width; c.safe_h = c.height;
    }
    if (have & 0x100u) c.fps = value[8];
    if (c.safe_w < 1u || c.safe_h < 1u || c.safe_x + c.safe_w > c.width || c.safe_y + c.safe_h > c.height) { result->status = DCC_DISPLAY_BAD_SAFE; return; }
    *d = c;
    result->safe = (have & 0xf0u) ? 1u : 0u;
}

static inline void dcc_display_parse(const char *text, size_t length, struct dcc_display *d, struct dcc_display_result *result)
{
    dcc_display_parse_for(text, length, d, result, d->width == 1010u && d->height == 376u ? 2u : 1u);
}

#endif
