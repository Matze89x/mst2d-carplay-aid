/* Host test (hosted libc, no radio): the numbers of the display offered to the phone (include/dcc_display.h): the standard without a file, the earlier numbers
 * set by a file, every key, the ranges, the whole file refused on any error (the standard stays), the derived values, the sample file of the docs.
 * It proves what numbers come out of which text, not what a phone does with them. */
#include <stddef.h>
#include "../include/dcc_display.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)
#define TEXT(s) (s), (sizeof(s) - 1u)

static int equal(const struct dcc_display *a, const struct dcc_display *b)
{
    return a->width == b->width && a->height == b->height && a->mm_w == b->mm_w && a->mm_h == b->mm_h &&
           a->safe_x == b->safe_x && a->safe_y == b->safe_y && a->safe_w == b->safe_w && a->safe_h == b->safe_h && a->fps == b->fps;
}

static int parse(const char *text, size_t n, struct dcc_display *d, struct dcc_display_result *r)
{
    dcc_display_default(d);
    dcc_display_parse(text, n, d, r);
    return r->status;
}

/* a text that must be refused with `status` at `line`; the standard must be untouched */
static void refused(const char *text, size_t n, int status, unsigned line, const char *what)
{
    struct dcc_display d, std;
    struct dcc_display_result r;
    dcc_display_default(&std);
    parse(text, n, &d, &r);
    CHECK(r.status == status && r.error_line == line && equal(&d, &std), what);
}

int main(void)
{
    struct dcc_display d, std, earlier;
    struct dcc_display_result r;
    unsigned i;

    /* the standard: the reference values */
    dcc_display_default(&std);
    CHECK(std.width == 1010u && std.height == 376u && std.safe_x == 365u && std.safe_y == 46u && std.safe_w == 280u && std.safe_h == 280u && std.fps == 20u, "standard: 1010 x 376, safe area 365/46/280/280, 20 fps");
    CHECK(std.mm_w == 244u && std.mm_h == 91u, "standard: 244 x 91 mm");
    CHECK(dcc_display_mm_for(1010u) == 244u && dcc_display_mm_for(376u) == 91u, "the density rule gives the standard millimetres");
    dcc_display_earlier(&earlier);
    CHECK(earlier.width == 1010u && earlier.height == 376u && earlier.mm_w == 244u && earlier.mm_h == 91u && earlier.safe_x == 0u && earlier.safe_y == 58u && earlier.safe_w == 1010u && earlier.safe_h == 248u && earlier.fps == 20u, "earlier numbers: 1010 x 376, 244 x 91 mm, safe area 0/58/1010/248, 20 fps");

    /* no text, a comment only, blanks only: the standard, no key */
    CHECK(parse(TEXT(""), &d, &r) == DCC_DISPLAY_OK && equal(&d, &std) && r.keys == 0u, "empty file: the standard, no key");
    CHECK(parse(TEXT("# only a comment\n\n   \n\t\n"), &d, &r) == DCC_DISPLAY_OK && equal(&d, &std) && r.keys == 0u, "comments and blank lines: the standard");

    /* the earlier numbers back, with every key */
    {
        static const char file[] = "# the numbers offered until beta.25\nwidth=1010\nheight=376\nmm_w=244\nmm_h=91\nsafe_x=0\nsafe_y=58\nsafe_w=1010\nsafe_h=248\nfps=20\n";
        CHECK(parse(TEXT(file), &d, &r) == DCC_DISPLAY_OK && r.keys == 9u && equal(&d, &earlier), "a file with the earlier numbers gives exactly them (9 keys)");
    }
    /* blanks, tabs, CR LF, no final newline, comment lines in between */
    CHECK(parse(TEXT("  width = 1010 \r\n\theight\t=\t376\r\n# x\nfps=15"), &d, &r) == DCC_DISPLAY_OK && r.keys == 3u && d.width == 1010u && d.height == 376u && d.fps == 15u, "blanks, tabs, CR LF and a missing final newline are fine");
    /* the values that were left out */
    CHECK(parse(TEXT("width=1010\nheight=376\n"), &d, &r) == DCC_DISPLAY_OK && d.mm_w == 244u && d.mm_h == 91u && d.safe_x == 0u && d.safe_y == 0u && d.safe_w == 1010u && d.safe_h == 376u && d.fps == 20u, "only the size: the millimetres follow the density, the safe area is the whole display, fps stays");
    CHECK(parse(TEXT("width=1024\n"), &d, &r) == DCC_DISPLAY_OK && d.width == 1024u && d.height == 376u && d.mm_w == dcc_display_mm_for(1024u) && d.mm_h == 91u && d.safe_w == 1024u && d.safe_h == 376u, "only the width: the height stays standard, the safe area follows the display");
    CHECK(parse(TEXT("mm_w=200\nmm_h=100\n"), &d, &r) == DCC_DISPLAY_OK && d.mm_w == 200u && d.mm_h == 100u && d.width == 1010u && d.safe_x == 365u, "millimetres alone");
    CHECK(parse(TEXT("fps=1\n"), &d, &r) == DCC_DISPLAY_OK && d.fps == 1u, "fps 1");
    CHECK(parse(TEXT("fps=20\n"), &d, &r) == DCC_DISPLAY_OK && d.fps == 20u, "fps 20");
    CHECK(parse(TEXT("safe_x=10\nsafe_y=20\nsafe_w=700\nsafe_h=300\n"), &d, &r) == DCC_DISPLAY_OK && d.safe_x == 10u && d.safe_y == 20u && d.safe_w == 700u && d.safe_h == 300u && d.width == 1010u, "a safe area inside the standard display");
    CHECK(parse(TEXT("safe_x=365\nsafe_y=46\nsafe_w=280\nsafe_h=280\n"), &d, &r) == DCC_DISPLAY_OK && equal(&d, &std), "the standard safe area given explicitly equals the standard");
    CHECK(parse(TEXT("width=160\nheight=160\n"), &d, &r) == DCC_DISPLAY_OK && d.width == 160u && d.height == 160u, "smallest size");
    CHECK(parse(TEXT("width=2048\nheight=2048\n"), &d, &r) == DCC_DISPLAY_OK && d.width == 2048u && d.height == 2048u, "largest size");
    CHECK(parse(TEXT("mm_w=20\nmm_h=1000\n"), &d, &r) == DCC_DISPLAY_OK && d.mm_w == 20u && d.mm_h == 1000u, "the ends of the millimetre range");

    /* every error refuses the WHOLE file: the first lines are valid and are not applied */
    refused(TEXT("width=1010\nheight=376\nfps=25\n"), DCC_DISPLAY_BAD_VALUE, 3u, "fps 25 (above 20): everything refused, line 3");
    refused(TEXT("fps=0\n"), DCC_DISPLAY_BAD_VALUE, 1u, "fps 0");
    refused(TEXT("width=159\n"), DCC_DISPLAY_BAD_VALUE, 1u, "width below 160");
    refused(TEXT("width=2049\n"), DCC_DISPLAY_BAD_VALUE, 1u, "width above 2048");
    refused(TEXT("height=159\n"), DCC_DISPLAY_BAD_VALUE, 1u, "height below 160");
    refused(TEXT("mm_w=19\n"), DCC_DISPLAY_BAD_VALUE, 1u, "mm_w below 20");
    refused(TEXT("mm_h=1001\n"), DCC_DISPLAY_BAD_VALUE, 1u, "mm_h above 1000");
    refused(TEXT("safe_x=2049\n"), DCC_DISPLAY_BAD_VALUE, 1u, "safe_x above 2048");
    refused(TEXT("width=abc\n"), DCC_DISPLAY_BAD_VALUE, 1u, "letters as a value");
    refused(TEXT("width=0x320\n"), DCC_DISPLAY_BAD_VALUE, 1u, "hex is not accepted (plain decimal numbers only)");
    refused(TEXT("width=-800\n"), DCC_DISPLAY_BAD_VALUE, 1u, "a sign is not accepted");
    refused(TEXT("width=800.5\n"), DCC_DISPLAY_BAD_VALUE, 1u, "a decimal point is not accepted");
    refused(TEXT("width=\n"), DCC_DISPLAY_BAD_VALUE, 1u, "an empty value");
    refused(TEXT("width=800 # comment\n"), DCC_DISPLAY_BAD_VALUE, 1u, "a comment behind a value is part of the value: refused");
    refused(TEXT("width=000800\n"), DCC_DISPLAY_BAD_VALUE, 1u, "more than five digits");
    refused(TEXT("width=99999999999\n"), DCC_DISPLAY_BAD_VALUE, 1u, "a huge number does not wrap around");
    refused(TEXT("width=4294967296\n"), DCC_DISPLAY_BAD_VALUE, 1u, "2^32 does not wrap to 0");
    refused(TEXT("\n\nwidth\n"), DCC_DISPLAY_BAD_LINE, 3u, "a line without =");
    refused(TEXT("=800\n"), DCC_DISPLAY_BAD_LINE, 1u, "a line without a key");
    refused(TEXT("a_very_long_key_name=1\n"), DCC_DISPLAY_BAD_LINE, 1u, "a key that is too long");
    refused(TEXT("widht=800\n"), DCC_DISPLAY_UNKNOWN_KEY, 1u, "an unknown key (a typo) refuses the file: nothing is half applied");
    refused(TEXT("Width=800\n"), DCC_DISPLAY_UNKNOWN_KEY, 1u, "keys are lower case");
    refused(TEXT("width=800\nwidth=800\n"), DCC_DISPLAY_DUPLICATE, 2u, "a key twice");
    refused(TEXT("safe_x=0\nsafe_y=0\n"), DCC_DISPLAY_BAD_SAFE, 0u, "two of four safe keys");
    refused(TEXT("safe_w=100\n"), DCC_DISPLAY_BAD_SAFE, 0u, "one of four safe keys");
    refused(TEXT("safe_x=1\nsafe_y=0\nsafe_w=1010\nsafe_h=376\n"), DCC_DISPLAY_BAD_SAFE, 0u, "the safe area leaves the display on the right");
    refused(TEXT("safe_x=0\nsafe_y=1\nsafe_w=1010\nsafe_h=376\n"), DCC_DISPLAY_BAD_SAFE, 0u, "the safe area leaves the display at the bottom");
    refused(TEXT("safe_x=0\nsafe_y=0\nsafe_w=0\nsafe_h=480\n"), DCC_DISPLAY_BAD_SAFE, 0u, "an empty safe area (width 0)");
    refused(TEXT("safe_x=0\nsafe_y=0\nsafe_w=800\nsafe_h=0\n"), DCC_DISPLAY_BAD_SAFE, 0u, "an empty safe area (height 0)");
    refused(TEXT("width=400\nsafe_x=0\nsafe_y=0\nsafe_w=800\nsafe_h=480\n"), DCC_DISPLAY_BAD_SAFE, 0u, "a smaller display than the given safe area");
    refused(TEXT("safe_x=2048\nsafe_y=0\nsafe_w=2048\nsafe_h=480\nwidth=2048\n"), DCC_DISPLAY_BAD_SAFE, 0u, "x + w beyond the display (no wrap)");
    {   /* too big */
        static char big[DCC_DISPLAY_MAX_BYTES + 16u];
        for (i = 0; i < sizeof(big); ++i) big[i] = '#';
        refused(big, DCC_DISPLAY_MAX_BYTES + 1u, DCC_DISPLAY_TOO_BIG, 0u, "more than DCC_DISPLAY_MAX_BYTES bytes");
        dcc_display_default(&d);
        dcc_display_parse(big, DCC_DISPLAY_MAX_BYTES, &d, &r);
        CHECK(r.status == DCC_DISPLAY_OK && equal(&d, &std), "exactly DCC_DISPLAY_MAX_BYTES bytes of comment is fine");
    }
    {   /* beta.37: a file with only the rate keeps the numbers of the cluster in this car (12.3 inch here), it does not fall back to a fixed standard */
        struct dcc_display k;
        dcc_display_for_kind(&k, 1u);
        dcc_display_parse(TEXT("fps=12\n"), &k, &r);
        CHECK(r.status == DCC_DISPLAY_OK && k.width == 800u && k.height == 480u && k.safe_x == 127u && k.safe_w == 546u && k.fps == 12u, "only fps given: the size of this car's cluster stays");
        dcc_display_for_kind(&k, 2u);
        CHECK(k.width == 1010u && k.height == 376u && k.safe_h == 262u && k.fps == 12u, "the numbers for the 10.25 inch cluster");
        /* beta.38: the rate goes by the way of the picture: 12 through the factory encoder, 15 directly; the 12.3 inch cluster keeps 20 either way */
        dcc_display_for(&k, 2u, 0); CHECK(k.fps == 12u && k.width == 1010u, "10.25 inch, factory encoder: 12 pictures");
        dcc_display_for(&k, 2u, 1); CHECK(k.fps == 15u && k.width == 1010u, "10.25 inch, directly: 15 pictures");
        dcc_display_for(&k, 1u, 1); CHECK(k.fps == 20u && k.width == 800u, "12.3 inch, directly: 20 pictures");
        dcc_display_for(&k, 0u, 0); CHECK(k.fps == 12u && k.width == 800u, "not known, factory encoder: the 12.3 inch numbers, 12 pictures (0.5.1.8)");
        dcc_display_for(&k, 1u, 0); CHECK(k.fps == 12u && k.width == 800u, "0.5.1.8: 12.3 inch, factory encoder: 12 pictures");
        dcc_display_for(&k, 0u, 1); CHECK(k.fps == 20u && k.width == 800u, "not known, directly: 20 pictures");
        /* beta.38: the menu writes the view only, the size comes from the cluster of this car */
        dcc_display_for(&k, 2u, 0);
        dcc_display_parse_for(TEXT("# view=z fps=auto\nview=3\n"), &k, &r, 2u);
        CHECK(r.status == DCC_DISPLAY_OK && r.keys == 1u && k.width == 1010u && k.height == 376u && k.mm_w == 317u && k.mm_h == 118u && k.safe_x == 375u && k.safe_y == 38u && k.safe_w == 260u && k.safe_h == 298u && k.fps == 12u, "view 3 on the 10.25 inch cluster");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("# view=z fps=auto\nview=3\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && k.width == 800u && k.height == 480u && k.mm_w == 251u && k.mm_h == 151u && k.safe_x == 270u && k.safe_y == 60u && k.safe_w == 260u && k.safe_h == 318u && k.fps == 12u, "the SAME file on the 12.3 inch cluster: its own numbers");
        /* 0.5.1: the third size ("most map"): views 4 and 5 = 1.6 times the millimetres, the pixels and the rate never change; 5 adds the middle part */
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("# view=s fps=auto\nview=4\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && k.width == 800u && k.height == 480u && k.mm_w == 309u && k.mm_h == 186u && k.safe_x == 127u && k.safe_y == 60u && k.safe_w == 546u && k.safe_h == 318u && k.fps == 12u, "view 4 on the 12.3 inch cluster: 309 x 186 mm, everything else as it was");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("# view=y fps=auto\nview=5\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && k.width == 800u && k.mm_w == 309u && k.mm_h == 186u && k.safe_x == 270u && k.safe_w == 260u && k.safe_y == 60u && k.safe_h == 318u, "view 5 on the 12.3 inch cluster: most map and the middle part");
        dcc_display_for(&k, 2u, 0);
        dcc_display_parse_for(TEXT("# view=s fps=auto\nview=4\n"), &k, &r, 2u);
        CHECK(r.status == DCC_DISPLAY_OK && k.width == 1010u && k.height == 376u && k.mm_w == 390u && k.mm_h == 146u && k.safe_x == 0u && k.safe_y == 38u && k.safe_w == 1010u && k.safe_h == 262u && k.fps == 12u, "view 4 on the 10.25 inch cluster: 390 x 146 mm");
        dcc_display_for(&k, 2u, 0);
        dcc_display_parse_for(TEXT("# view=y fps=auto\nview=5\n"), &k, &r, 2u);
        CHECK(r.status == DCC_DISPLAY_OK && k.mm_w == 390u && k.mm_h == 146u && k.safe_x == 375u && k.safe_w == 260u && k.safe_h == 298u, "view 5 on the 10.25 inch cluster");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("view=2\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && k.mm_w == 251u && k.mm_h == 151u && k.safe_x == 127u, "view 2 is what it was before 0.5.1");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("view=6\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_BAD_VALUE && k.mm_w == 193u && k.mm_h == 116u, "view 6 does not exist: refused, the numbers of the cluster stay");
        /* 0.5.2.8: one safe area per cluster, whatever the switch of the speed limit sign says (the rule "row 108 with the sign" is gone) */
        dcc_display_for(&k, 1u, 0);
        CHECK(k.safe_x == 127u && k.safe_y == 60u && k.safe_w == 546u && k.safe_h == 318u, "12.3 inch: safe area 127/60/546/318 (0.5.1.10)");
        dcc_display_parse_for(TEXT("# view=k fps=auto\nview=1\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && k.safe_x == 270u && k.safe_y == 60u && k.safe_w == 260u && k.safe_h == 318u, "12.3 inch, view centred: the upper edge stays 60");
        dcc_display_for(&k, 0u, 1);
        CHECK(k.safe_y == 60u && k.safe_h == 318u, "cluster not known yet: as the 12.3 inch one");
        dcc_display_for(&k, 0u, 0);
        dcc_display_parse_for(TEXT("view=1\nfps=10\n"), &k, &r, 0u);
        CHECK(r.status == DCC_DISPLAY_OK && r.keys == 2u && k.width == 800u && k.mm_w == 193u && k.safe_x == 270u && k.safe_w == 260u && k.fps == 10u, "view 1 with a rate, cluster not known: 12.3 inch numbers");
        dcc_display_for(&k, 2u, 1);
        dcc_display_parse_for(TEXT("view=2\n"), &k, &r, 2u);
        CHECK(r.status == DCC_DISPLAY_OK && k.mm_w == 317u && k.safe_x == 0u && k.safe_w == 1010u && k.fps == 15u, "view 2 keeps the safe area and the rate of the direct way");
        dcc_display_for(&k, 2u, 0);
        dcc_display_parse_for(TEXT("view=0\n"), &k, &r, 2u);
        CHECK(r.status == DCC_DISPLAY_OK && k.mm_w == 244u && k.safe_w == 1010u && k.fps == 12u, "view 0 changes nothing");
        dcc_display_for(&k, 2u, 0);
        dcc_display_parse_for(TEXT("view=1\nsafe_x=10\nsafe_y=10\nsafe_w=100\nsafe_h=100\n"), &k, &r, 2u);
        CHECK(r.status == DCC_DISPLAY_OK && k.safe_x == 10u && k.safe_w == 100u, "keys beside the view count after it");
        {   struct dcc_display before;
            dcc_display_for(&k, 2u, 0); before = k;
            dcc_display_parse_for(TEXT("view=6\n"), &k, &r, 2u);
            CHECK(r.status == DCC_DISPLAY_BAD_VALUE && r.error_line == 1u && equal(&k, &before), "view 6 does not exist: refused, nothing changed");
            dcc_display_parse_for(TEXT("view=1\nview=2\n"), &k, &r, 2u);
            CHECK(r.status == DCC_DISPLAY_DUPLICATE && r.error_line == 2u && equal(&k, &before), "the view twice: refused");
        }
        dcc_display_for_kind(&k, 0u);
        CHECK(k.width == 800u && k.fps == 12u, "not known yet: the 12.3 inch numbers");
    }
    /* a refused file leaves ANY previous content untouched, also one that is not the standard */
    d = earlier;
    dcc_display_parse(TEXT("width=800\nfps=99\n"), &d, &r);
    CHECK(r.status == DCC_DISPLAY_BAD_VALUE && equal(&d, &earlier), "a refused file does not touch what the caller held");
    /* the fields cannot run into each other: every single-key file changes exactly its own field */
    CHECK(parse(TEXT("height=600\n"), &d, &r) == DCC_DISPLAY_OK && d.height == 600u && d.width == 1010u && d.mm_h == dcc_display_mm_for(600u) && d.mm_w == 244u && d.safe_h == 600u && d.safe_w == 1010u, "height alone changes the height, its millimetres and the safe height only");

    /* the sample file of docs/SCHALTER.md (the earlier numbers) */
    {
        static const char sample[] =
            "# mst2-eu-display.conf: the numbers of the cluster display offered to the iPhone\n"
            "width=1010\n"
            "height=376\n"
            "mm_w=244\n"
            "mm_h=91\n"
            "safe_x=0\n"
            "safe_y=58\n"
            "safe_w=1010\n"
            "safe_h=248\n"
            "fps=20\n";
        CHECK(parse(TEXT(sample), &d, &r) == DCC_DISPLAY_OK && equal(&d, &earlier), "the sample file of the documentation gives the earlier numbers");
    }
    /* beta.49: the upper edge chosen in the menu */
    {
        struct dcc_display k;
        struct dcc_display_result r;
        uint32_t row = 999u;
        CHECK(!dcc_display_top_read(TEXT("auto\n"), &row) && !dcc_display_top_read(TEXT(""), &row) && !dcc_display_top_read(TEXT("\n"), &row) && row == 999u, "upper edge: auto and nothing are no row");
        CHECK(dcc_display_top_read(TEXT("0\n"), &row) && row == 0u, "upper edge: row 0");
        CHECK(dcc_display_top_read(TEXT("80\n"), &row) && row == 80u && dcc_display_top_read(TEXT("160"), &row) && row == 160u && dcc_display_top_read(TEXT("120 \n"), &row) && row == 120u, "upper edge: rows 80, 160, 120");
        row = 999u;
        CHECK(!dcc_display_top_read(TEXT("1600\n"), &row) && !dcc_display_top_read(TEXT("80x\n"), &row) && !dcc_display_top_read(TEXT("-80\n"), &row) && !dcc_display_top_read(TEXT("8.0\n"), &row) && row == 999u, "upper edge: anything but a short plain number is no row");
        dcc_display_for(&k, 1u, 0);
        CHECK(dcc_display_top(&k, 80u) && k.safe_x == 127u && k.safe_y == 80u && k.safe_w == 546u && k.safe_h == 298u, "12.3 inch, upper edge 80: safe area 127/80/546/298, lower edge 378 stays");
        CHECK(dcc_display_top(&k, 0u) && k.safe_y == 0u && k.safe_h == 378u, "12.3 inch, upper edge 0: up to the top, lower edge stays");
        CHECK(dcc_display_top(&k, 160u) && k.safe_y == 160u && k.safe_h == 218u, "12.3 inch, upper edge 160");
        CHECK(dcc_display_top(&k, 258u) && k.safe_y == 258u && k.safe_h == 120u, "the last row that leaves 120 rows is applied");
        dcc_display_for(&k, 1u, 0);
        CHECK(!dcc_display_top(&k, 279u) && !dcc_display_top(&k, 400u) && !dcc_display_top(&k, 999u) && k.safe_y == 60u && k.safe_h == 318u, "a row that leaves fewer than 120 rows is not applied");
        /* with the views of the menu: the same row in every view */
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("# view=z fps=auto\nview=3\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && !r.safe && dcc_display_top(&k, 100u) && k.safe_x == 270u && k.safe_y == 100u && k.safe_w == 260u && k.safe_h == 278u && k.mm_w == 251u && k.width == 800u, "12.3 inch, centred and more map, upper edge 100: 270/100/260/278");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("view=2\n"), &k, &r, 1u);
        CHECK(!r.safe && dcc_display_top(&k, 100u) && k.safe_x == 127u && k.safe_y == 100u && k.safe_h == 278u && k.width == 800u && k.height == 480u, "12.3 inch, more map: the picture keeps 800 x 480, the row means the same place");
        dcc_display_for(&k, 2u, 0);
        CHECK(dcc_display_top(&k, 60u) && k.safe_x == 0u && k.safe_y == 60u && k.safe_w == 1010u && k.safe_h == 240u, "10.25 inch, upper edge 60: 0/60/1010/240");
        dcc_display_for(&k, 2u, 0);
        dcc_display_parse_for(TEXT("view=1\n"), &k, &r, 2u);
        CHECK(!r.safe && dcc_display_top(&k, 60u) && k.safe_x == 375u && k.safe_y == 60u && k.safe_w == 260u && k.safe_h == 276u, "10.25 inch, centred, upper edge 60: after the view, lower edge 336 stays");
        dcc_display_for(&k, 2u, 0);
        CHECK(dcc_display_top(&k, 160u) && k.safe_h == 140u && !dcc_display_top(&k, 200u), "10.25 inch: 160 is the last step that fits");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("safe_x=100\nsafe_y=60\nsafe_w=500\nsafe_h=300\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && r.safe == 1u, "a file with its own safe area says so (the upper edge of the menu then does not count)");
        dcc_display_for(&k, 1u, 0);
        dcc_display_parse_for(TEXT("fps=10\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_OK && r.safe == 0u, "a file without safe_* keys does not");
        dcc_display_parse_for(TEXT("safe_x=1\n"), &k, &r, 1u);
        CHECK(r.status == DCC_DISPLAY_BAD_SAFE && r.safe == 0u, "a refused file does not either");
    }
    {   /* 0.5.1.10: the lower edge of the safe area as a choice of the menu: rows kept free at the bottom */
        struct dcc_display b;
        dcc_display_for(&b, 1u, 0);
        CHECK(b.safe_y == 60u && b.safe_y + b.safe_h == 378u, "0.5.1.10: 12.3 inch, automatic: rows 60 to 378");
        CHECK(dcc_display_bottom(&b, 120u) == 1 && b.safe_y == 60u && b.safe_h == 300u && b.safe_x == 127u && b.safe_w == 546u, "lower edge 120: the area ends at row 360, the rest stays");
        CHECK(dcc_display_bottom(&b, 0u) == 1 && b.safe_h == 420u, "lower edge 0: down to the last row");
        CHECK(dcc_display_bottom(&b, 301u) == 0 && b.safe_h == 420u, "lower edge that leaves fewer than 120 rows: not applied");
        CHECK(dcc_display_bottom(&b, 300u) == 1 && b.safe_h == 120u, "lower edge that leaves exactly 120 rows: applied");
        CHECK(dcc_display_bottom(&b, 480u) == 0 && dcc_display_bottom(&b, 999u) == 0 && b.safe_h == 120u, "lower edge of the whole picture or more: not applied");
        dcc_display_for(&b, 2u, 0);
        CHECK(dcc_display_bottom(&b, 100u) == 1 && b.safe_y == 38u && b.safe_h == 238u, "10.25 inch, lower edge 100: the area ends at row 276");
        dcc_display_for(&b, 1u, 0);
        CHECK(dcc_display_top(&b, 160u) == 1 && dcc_display_bottom(&b, 160u) == 1 && b.safe_y == 160u && b.safe_h == 160u, "both edges chosen: rows 160 to 320");
    }
    {   /* 0.5.2.4: the displays of the phone in the left half, the middle or the right half of the band between the dials */
        struct dcc_display b;
        dcc_display_for(&b, 1u, 0);
        CHECK(dcc_display_side(&b, 1u, 'a') == 0 && dcc_display_side(&b, 1u, 0) == 0 && dcc_display_side(&b, 1u, 'm') == 0 && b.safe_x == 127u && b.safe_w == 546u, "position automatic or an unknown letter: nothing changes");
        CHECK(dcc_display_side(&b, 1u, 'l') == 1 && b.safe_x == 127u && b.safe_w == 273u && b.safe_y == 60u && b.safe_h == 318u, "12.3 inch, left: columns 127 to 400, the rows stay");
        CHECK(dcc_display_side(&b, 1u, 'p') == 1 && b.safe_x == 263u && b.safe_w == 273u, "12.3 inch, middle: columns 263 to 536");
        CHECK(dcc_display_side(&b, 1u, 'r') == 1 && b.safe_x == 400u && b.safe_w == 273u && b.safe_x + b.safe_w == 673u, "12.3 inch, right: columns 400 to 673");
        dcc_display_for(&b, 2u, 0);
        CHECK(dcc_display_side(&b, 2u, 'l') == 1 && b.safe_x == 154u && b.safe_w == 352u && b.safe_y == 38u && b.safe_h == 262u, "10.25 inch, left: columns 154 to 506, the rows stay");
        CHECK(dcc_display_side(&b, 2u, 'p') == 1 && b.safe_x == 330u && b.safe_w == 352u, "10.25 inch, middle: columns 330 to 682");
        CHECK(dcc_display_side(&b, 2u, 'r') == 1 && b.safe_x == 506u && b.safe_x + b.safe_w == 858u, "10.25 inch, right: columns 506 to 858");
        dcc_display_for(&b, 1u, 0);
        CHECK(dcc_display_side(&b, 1u, 'f') == 1 && b.safe_x == 64u && b.safe_w == 672u && b.safe_y == 60u && b.safe_h == 318u, "0.5.3.21: large, 12.3 inch: columns 64 to 736, edges stay");
        CHECK(dcc_display_side(&b, 1u, 'f') == 0 && b.safe_x == 64u, "0.5.3.21: large on sides that are not the standard ones: left alone");
        dcc_display_for(&b, 2u, 0);
        CHECK(dcc_display_side(&b, 2u, 'f') == 1 && b.safe_x == 154u && b.safe_w == 704u && b.safe_y == 38u && b.safe_h == 262u, "0.5.3.21: large, 10.25 inch: columns 154 to 858");
        dcc_display_for(&b, 2u, 0);
        CHECK(dcc_display_side(&b, 2u, 'b') == 0 && dcc_display_side(&b, 2u, 'x') == 0 && b.safe_x == 0u && b.safe_w == 1010u, "0.5.3.21: small and off move no side here (small is the rule without a choice)");
        CHECK(dcc_display_none('x') == 1 && dcc_display_none('b') == 0 && dcc_display_none('f') == 0 && dcc_display_none('l') == 0 && dcc_display_none(0) == 0, "0.5.3.21: only x asks for the map alone");
        dcc_display_for(&b, 2u, 0);
        CHECK(dcc_display_between(&b, 2u) == 1 && b.safe_x == 365u && b.safe_w == 280u && b.safe_y == 38u && b.safe_h == 262u && b.width == 1010u,
              "0.5.3.20: 10.25 inch without a choice: the displays go between the dials (columns 365 to 645), edges and picture stay");
        CHECK(dcc_display_between(&b, 2u) == 0 && b.safe_x == 365u, "0.5.3.20: sides that are not the standard ones are left alone");
        dcc_display_for(&b, 2u, 0); (void)dcc_display_side(&b, 2u, 'l');
        CHECK(dcc_display_between(&b, 2u) == 0 && b.safe_x == 154u && b.safe_w == 352u, "0.5.3.20: a choice of the menu (left) stays");
        dcc_display_for(&b, 1u, 0);
        CHECK(dcc_display_between(&b, 1u) == 0 && b.safe_x == 127u && b.safe_w == 546u, "0.5.3.20: the 12.3 inch cluster is not touched");
        dcc_display_for(&b, 1u, 0); b.width = 1010u;
        CHECK(dcc_display_side(&b, 1u, 'l') == 0 && b.safe_w == 546u, "a picture of another width than the cluster's: not applied");
        dcc_display_for(&b, 1u, 0); (void)dcc_display_side(&b, 1u, 'r');
        { struct dcc_display w; CHECK(dcc_display_wide(&b, 1u, &w) == 0, "with a chosen position there is no second, wider area"); }
    }
    /* the paths: the same folder as mst2-eu-ts.conf, and the persistent copy in the own folder */
    {
        const char *a = DCC_DISPLAY_FILE_SD1, *b = "/sdc1/mst2d-carplay-aid/mst2-eu-";
        unsigned k = 0;
        while (b[k] && a[k] == b[k]) ++k;
        CHECK(!b[k], "the card file lies in the folder of mst2-eu-ts.conf");
    }

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "DISPLAY HOST TEST FAILED\n" : "DISPLAY HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
