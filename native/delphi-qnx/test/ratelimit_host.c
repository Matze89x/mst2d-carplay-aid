/* Host test (hosted libc, no radio): the arithmetic of the receiver's rate limiter (include/dcc_ratelimit.h) with a fake clock. */
#include <stddef.h>
#include "../include/dcc_ratelimit.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)
#define TEXT(s) (s), (unsigned)(sizeof(s) - 1u)

/* what a receiver does: gate, wait, read at most `chunk` bytes if the sender has them; returns the bytes read in `ms` milliseconds of fake time */
static uint32_t drain(struct dcc_rate *r, uint32_t *clock, uint32_t ms, uint32_t chunk)
{
    uint32_t end = *clock + ms, total = 0;
    while (*clock < end) {
        uint32_t pause = dcc_rate_gate(r, *clock);
        if (pause) { *clock += pause; continue; }
        dcc_rate_took(r, chunk);
        total += chunk;
        *clock += 1;   /* a read costs a millisecond */
    }
    return total;
}

int main(void)
{
    struct dcc_rate r = {0};
    uint32_t clock = 1000, got, kb;

    /* the budget file */
    CHECK(dcc_rate_budget_from_text(TEXT("6000\n")) == 6000u, "a plain number");
    CHECK(dcc_rate_budget_from_text(TEXT("  3500")) == 3500u, "leading blanks");
    CHECK(dcc_rate_budget_from_text(TEXT("100")) == DCC_RATE_MIN_KBPS && dcc_rate_budget_from_text(TEXT("800")) == DCC_RATE_MIN_KBPS, "clamped up to the minimum");
    CHECK(dcc_rate_budget_from_text(TEXT("12000")) == DCC_RATE_MAX_KBPS && dcc_rate_budget_from_text(TEXT("999999999999")) == DCC_RATE_MAX_KBPS, "clamped down to the maximum");
    CHECK(dcc_rate_budget_from_text(TEXT("0")) == 0u && dcc_rate_budget_from_text(TEXT("00\n")) == 0u, "0 = limiter off");
    CHECK(dcc_rate_budget_from_text(TEXT("off")) == 0u && dcc_rate_budget_from_text(TEXT("OFF\n")) == 0u, "off = limiter off");
    CHECK(dcc_rate_budget_from_text("", 0) == DCC_RATE_DEFAULT_KBPS && dcc_rate_budget_from_text(TEXT("abc")) == DCC_RATE_DEFAULT_KBPS, "empty or no number = the default");
    CHECK(DCC_RATE_DEFAULT_KBPS == 6000u && DCC_RATE_MIN_KBPS == 800u && DCC_RATE_MAX_KBPS == 12000u, "800..12000, without a file 6000");
    CHECK(dcc_rate_capacity(DCC_RATE_DEFAULT_KBPS) > 105 * 1024, "the largest picture seen in the car (105 KB) goes through at once");
    CHECK(dcc_rate_budget_from_text(TEXT("6000")) == 6000u && dcc_rate_budget_from_text(TEXT("\n")) == DCC_RATE_DEFAULT_KBPS, "a file with a number counts; an empty line is the default");
    CHECK(dcc_rate_clamp(1) == 800u && dcc_rate_clamp(799) == 800u && dcc_rate_clamp(11999) == 11999u && dcc_rate_clamp(12001) == 12000u, "clamp");

    /* the bucket: budget/8 bytes per ms, 250 ms of it at most, full at the start */
    CHECK(dcc_rate_per_ms(6000) == 750u && dcc_rate_capacity(6000) == 187500, "6000 kbit/s: 750 bytes/ms, 187500 bytes in 250 ms");
    CHECK(dcc_rate_capacity(800) == 25000 && dcc_rate_capacity(12000) == 375000, "bucket of the smallest and the largest budget");
    dcc_rate_begin(&r, 6000, clock);
    CHECK(r.tokens == 187500 && r.begins == 1 && !r.waiting, "begins full");
    CHECK(dcc_rate_gate(&r, clock) == 0, "the first read is allowed");

    /* a sender that is much faster than the budget is held to it: over 10 s about 750 bytes per ms go through (plus the full bucket at the start) */
    got = drain(&r, &clock, 10000, 16384);
    CHECK(got > 10000u * 750u * 90u / 100u && got < 10000u * 750u * 110u / 100u + 187500u + 16384u, "a fast sender gets the budget, not more");
    CHECK(r.waits > 0 && r.waited_ms > 0, "it had to wait");
    CHECK(r.waited_ms <= 10000u, "but never more than the time that passed");

    /* a sender below the budget never waits */
    dcc_rate_begin(&r, 6000, clock);
    r.waits = 0; r.waited_ms = 0;
    got = drain(&r, &clock, 5000, 200);   /* 200 bytes per ms = 1.6 Mbit/s, the stream of this project */
    CHECK(r.waits == 0 && r.waited_ms == 0 && got == 5000u / 1u * 200u, "a stream of 1.6 Mbit/s against 6000: no wait at all");

    /* a wait: counted once, its duration added when it ends */
    dcc_rate_begin(&r, 800, clock);
    r.waits = 0; r.waited_ms = 0;
    dcc_rate_took(&r, 100000);                 /* takes the bucket far below zero */
    CHECK(r.tokens < 0, "below zero");
    CHECK(dcc_rate_gate(&r, clock) == DCC_RATE_STEP_MS && r.waits == 1 && r.waiting, "wait of one step, counted");
    clock += 5;
    CHECK(dcc_rate_gate(&r, clock) == DCC_RATE_STEP_MS && r.waits == 1, "still waiting: the same wait, not counted again");
    clock += 5;
    for (got = 0; got < 1000 && dcc_rate_gate(&r, clock) != 0; ++got) clock += 5;
    CHECK(got > 100 && got < 1000 && !r.waiting, "the wait ends after about 750 ms (75000 bytes at 100 bytes/ms)");
    CHECK(r.waited_ms > 0 && r.waited_ms % 5u == 0, "its duration is counted");
    kb = r.waited_ms;
    CHECK(dcc_rate_gate(&r, clock) == 0 && r.waited_ms == kb, "no more waiting time while reading");

    /* the refill per call is at most 250 ms worth (a thread that was blocked for a long time does not collect more) */
    dcc_rate_begin(&r, 6000, clock);
    dcc_rate_took(&r, 187500u + 1000u);        /* 1000 bytes below zero */
    clock += 100000;
    CHECK(dcc_rate_gate(&r, clock) == 0 && r.tokens == 186500, "a long pause refills 250 ms worth (187500 bytes) and no more");
    clock += 100000;
    dcc_rate_took(&r, 0);
    CHECK(dcc_rate_gate(&r, clock) == 0 && r.tokens == 187500, "the bucket never holds more than 250 ms");

    /* a clock that goes back adds nothing */
    dcc_rate_begin(&r, 6000, 5000);
    dcc_rate_took(&r, 187499u);
    CHECK(r.tokens == 1, "one byte left");
    dcc_rate_took(&r, 10);
    CHECK(dcc_rate_gate(&r, 4000) == DCC_RATE_STEP_MS, "the clock went back: no refill, wait");

    /* the clock wraps */
    dcc_rate_begin(&r, 800, 0xfffffff0u);
    dcc_rate_took(&r, 25000u);
    CHECK(dcc_rate_gate(&r, 0xfffffff0u) == DCC_RATE_STEP_MS, "empty");
    CHECK(dcc_rate_gate(&r, 0x10u) == 0, "32 ms across the wrap refill the bucket");

    /* off: no waiting, but the kilobytes are still counted */
    dcc_rate_begin(&r, 0, 1);
    r.read_kb = 0; r.read_rem = 0;
    dcc_rate_took(&r, 16384);
    CHECK(dcc_rate_gate(&r, 2) == 0 && dcc_rate_gate(&r, 3) == 0, "limiter off: never a wait");
    CHECK(r.read_kb == 16 && r.read_rem == 0, "16384 bytes = 16 KB");
    dcc_rate_took(&r, 1000); dcc_rate_took(&r, 1000);
    CHECK(r.read_kb == 17 && r.read_rem == 976, "the bytes below a kilobyte are carried: 16384 + 2000 = 17 KB and 976 bytes");
    CHECK(dcc_rate_gate(&r, 0) == 0, "no clock (0): never a wait");
    dcc_rate_begin(&r, 6000, 0);
    dcc_rate_took(&r, 1000000);
    CHECK(dcc_rate_gate(&r, 0) == 0, "no clock even with a budget: no limit");

    /* a change of the budget while the stream runs */
    dcc_rate_begin(&r, 12000, 100);
    dcc_rate_set_budget(&r, 800);
    CHECK(r.budget_kbps == 800u && r.tokens == 25000, "a smaller budget cuts the bucket to its size");
    dcc_rate_set_budget(&r, 0);
    CHECK(r.budget_kbps == 0u, "switched off");
    dcc_rate_set_budget(&r, 6000);
    CHECK(r.budget_kbps == 6000u && r.tokens == 187500, "switched on again: a full bucket");
    dcc_rate_set_budget(&r, 6000);
    CHECK(r.tokens == 187500, "the same budget: nothing changes");

    /* the stream ends during a wait: the wait is counted */
    dcc_rate_begin(&r, 800, 100);
    r.waits = 0; r.waited_ms = 0;
    dcc_rate_took(&r, 100000);
    (void)dcc_rate_gate(&r, 100);
    dcc_rate_end(&r, 160);
    CHECK(r.waited_ms == 60u && !r.waiting, "an open wait is closed at the end");

    /* bad arguments */
    CHECK(dcc_rate_gate(NULL, 1) == 0, "NULL: no wait");
    dcc_rate_took(NULL, 1); dcc_rate_begin(NULL, 1, 1); dcc_rate_set_budget(NULL, 1); dcc_rate_end(NULL, 1);

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "RATELIMIT HOST TEST FAILED\n" : "RATELIMIT HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
