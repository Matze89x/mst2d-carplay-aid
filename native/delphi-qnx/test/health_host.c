/* Host test (hosted libc, no radio): the verdict and the text of the output health file (include/dcc_health.h) and the sync request of the HMI
 * (include/dcc_syncreq.h). It proves the decisions and the formats the HMI part expects, not what the HMI does with them. */
#include <stddef.h>
#include "../include/dcc_health.h"
#include "../include/dcc_syncreq.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)
#define TEXT(s) (s), (unsigned)(sizeof(s) - 1u)

static struct dcc_health_in in(uint32_t now, uint32_t session, uint32_t carrying, uint32_t backlog, uint32_t hard)
{
    struct dcc_health_in i;
    i.now = now; i.session = session; i.carrying = carrying; i.backlog = backlog; i.hard_total = hard;
    return i;
}

/* one look; writes when asked, like the gate does */
static int look(struct dcc_health *h, struct dcc_health_in i)
{
    int w = dcc_health_step(h, &i);
    if (w) dcc_health_written(h, i.now, 1);
    return w;
}

static int same(const char *a, const char *b, unsigned n) { unsigned i; for (i = 0; i < n; ++i) if (a[i] != b[i]) return 0; return 1; }
/* the 16 bytes expected for a prefix: the prefix, blanks, a line end */
static int is_text(const char *t, const char *prefix)
{
    unsigned i = 0;
    while (prefix[i]) { if (t[i] != prefix[i]) return 0; ++i; }
    for (; i < 15u; ++i) if (t[i] != ' ') return 0;
    return t[15] == '\n';
}

int main(void)
{
    struct dcc_health h;
    char t[DCC_HEALTH_BYTES];
    unsigned i;

    /* ---- the text: what the HMI part reads (the first three bytes) ---- */
    dcc_health_init(&h);
    dcc_health_text(&h, t);
    CHECK(is_text(t, "ok") && DCC_HEALTH_BYTES == 16u, "ok: 16 bytes, no 'sat' at the start");
    h.sat = 1; h.backlog = 1234;
    dcc_health_text(&h, t);
    CHECK(t[0] == 's' && t[1] == 'a' && t[2] == 't' && is_text(t, "sat 1234"), "sat with the backlog, blanks, line end");
    h.backlog = 0; dcc_health_text(&h, t);
    CHECK(is_text(t, "sat 0"), "sat 0");
    h.backlog = 4000000000u; dcc_health_text(&h, t);
    CHECK(is_text(t, "sat 99999999") && t[15] == '\n', "a huge number is cut to 8 digits, the text still fits");
    CHECK(same(DCC_HEALTH_FILE, "/dev/shmem/mst2-eu-output.health", 32), "the file name the HMI part reads");

    /* ---- the first look writes "ok"; nothing more while nothing changes ---- */
    dcc_health_init(&h);
    CHECK(look(&h, in(1000, 0, 0, 0, 0)) == 1 && !h.sat, "first look: write ok");
    CHECK(look(&h, in(1100, 0, 0, 0, 0)) == 0 && look(&h, in(5000, 0, 0, 0, 0)) == 0, "no change: no write");

    /* ---- a normal picture: a small backlog, even a big picture burst, is never saturated ---- */
    CHECK(look(&h, in(6000, 1, 1, 100, 0)) == 0 && !h.sat, "a picture runs, small backlog: ok");
    CHECK(look(&h, in(6100, 1, 1, 768, 0)) == 0 && !h.sat, "exactly at the line is not above it");

    /* ---- sustained backlog: sat only after the hold time ---- */
    CHECK(look(&h, in(7000, 1, 1, 900, 0)) == 0 && !h.sat, "above the line: not yet");
    CHECK(look(&h, in(7000 + DCC_HEALTH_HOLD_MS - 1u, 1, 1, 900, 0)) == 0 && !h.sat, "one millisecond short of the hold time");
    CHECK(look(&h, in(7000 + DCC_HEALTH_HOLD_MS, 1, 1, 950, 0)) == 1 && h.sat && h.sat_edges == 1u, "held for the whole time: sat, written");
    dcc_health_text(&h, t);
    CHECK(is_text(t, "sat 950"), "the file says sat and the backlog");
    CHECK(look(&h, in(7500, 1, 1, 1000, 0)) == 0 && h.sat, "still saturated: no write before the refresh");
    CHECK(look(&h, in(7000 + DCC_HEALTH_HOLD_MS + DCC_HEALTH_REFRESH_MS, 1, 1, 1000, 0)) == 1 && h.sat, "refreshed every second while it lasts");
    CHECK(look(&h, in(9000, 1, 1, 200, 0)) == 1 && !h.sat, "the backlog is gone: ok again, written");
    dcc_health_text(&h, t);
    CHECK(is_text(t, "ok"), "ok");
    /* a dip below the line restarts the hold time */
    look(&h, in(10000, 1, 1, 900, 0));
    look(&h, in(10200, 1, 1, 100, 0));
    CHECK(look(&h, in(10300, 1, 1, 900, 0)) == 0 && !h.sat, "a dip restarts the count");
    CHECK(look(&h, in(10300 + DCC_HEALTH_HOLD_MS - 1u, 1, 1, 900, 0)) == 0 && !h.sat, "still counting");
    CHECK(look(&h, in(10300 + DCC_HEALTH_HOLD_MS, 1, 1, 900, 0)) == 1 && h.sat, "then sat");

    /* ---- no picture, no carrying: never sat ---- */
    CHECK(look(&h, in(11000, 0, 0, 5000, 0)) == 1 && !h.sat, "the session ended: ok at once, whatever the backlog");
    CHECK(look(&h, in(11100, 1, 0, 5000, 0)) == 0 && !h.sat, "a session but not carrying (own stream or passing): a big backlog is not this verdict");

    /* ---- hard events ---- */
    dcc_health_init(&h);
    look(&h, in(20000, 1, 1, 0, 100));
    CHECK(look(&h, in(20100, 1, 1, 0, 100)) == 0 && !h.sat, "the baseline of the counter is the first value, not an event");
    CHECK(look(&h, in(20200, 1, 1, 0, 101)) == 1 && h.sat && h.events == 1u, "one hard event while carrying: sat");
    CHECK(look(&h, in(20200 + DCC_HEALTH_REFRESH_MS, 1, 1, 0, 101)) == 1 && h.sat, "still sat after a second (refreshed)");
    CHECK(look(&h, in(20200 + DCC_HEALTH_EVENT_MS - 1u, 1, 1, 0, 101)) == 0 && h.sat, "kept for DCC_HEALTH_EVENT_MS");
    CHECK(look(&h, in(20200 + DCC_HEALTH_EVENT_MS, 1, 1, 0, 101)) == 1 && !h.sat, "then ok again (a single event is shorter than the 2 s of the HMI's display-rate cycle)");
    CHECK(DCC_HEALTH_EVENT_MS < 2000u, "one event alone never reaches the 2 s of the HMI's recovery");
    /* the event that made the carrier let go: carrying is already 0 at the next look, the event still counts once */
    look(&h, in(30000, 1, 1, 0, 101));
    CHECK(look(&h, in(30050, 1, 0, 0, 102)) == 1 && h.sat, "the hard event that ended the takeover still counts");
    CHECK(look(&h, in(30060, 1, 0, 0, 103)) == 0 && h.sat, "(a second one without carrying is not counted anew, the first one runs)");
    CHECK(look(&h, in(30050 + DCC_HEALTH_EVENT_MS, 1, 0, 0, 103)) == 1 && !h.sat, "and ends in time");
    /* an event with no picture at all */
    look(&h, in(40000, 0, 0, 0, 103));
    CHECK(look(&h, in(40100, 0, 0, 0, 120)) == 0 && !h.sat, "events with no phone picture: nothing");
    /* the session ends during an event: ok at once */
    look(&h, in(50000, 1, 1, 0, 120));
    look(&h, in(50100, 1, 1, 0, 121));
    CHECK(h.sat, "event: sat");
    CHECK(look(&h, in(50200, 0, 0, 0, 121)) == 1 && !h.sat, "the session ends: ok at once");

    /* ---- counters wrap ---- */
    dcc_health_init(&h);
    look(&h, in(60000, 1, 1, 0, 0xffffffffu));
    CHECK(look(&h, in(60100, 1, 1, 0, 0u)) == 1 && h.sat, "the counter wraps: still one event");
    /* the clock wraps */
    dcc_health_init(&h);
    look(&h, in(0xfffffff0u, 1, 1, 900, 0));
    CHECK(look(&h, in(0xfffffff0u + DCC_HEALTH_HOLD_MS, 1, 1, 900, 0)) == 1 && h.sat, "the clock wraps in the hold time: sat");

    /* NULL arguments */
    CHECK(dcc_health_step(NULL, NULL) == 0, "NULL: nothing");
    dcc_health_text(NULL, t); dcc_health_written(NULL, 0, 1); dcc_health_init(NULL);

    /* ======== the sync request ======== */
    CHECK(dcc_syncreq_parse(TEXT("1\n")) == 1u && dcc_syncreq_parse(TEXT("17")) == 17u && dcc_syncreq_parse(TEXT("123456\n")) == 123456u, "decimal numbers");
    CHECK(dcc_syncreq_parse(TEXT("5  \t\r\n")) == 5u && dcc_syncreq_parse(TEXT("7\0")) == 7u, "trailing blanks, tabs and line ends are cut off (also a NUL)");
    CHECK(dcc_syncreq_parse(TEXT("")) == 0u && dcc_syncreq_parse(TEXT("\n")) == 0u && dcc_syncreq_parse(TEXT("  ")) == 0u, "empty: no number");
    CHECK(dcc_syncreq_parse(TEXT("0")) == 0u && dcc_syncreq_parse(TEXT("000\n")) == 0u, "0 is no request");
    CHECK(dcc_syncreq_parse(TEXT("12a")) == 0u && dcc_syncreq_parse(TEXT("a12")) == 0u && dcc_syncreq_parse(TEXT("-3")) == 0u && dcc_syncreq_parse(TEXT(" 3")) == 0u, "anything but digits: no number (no leading blanks either)");
    CHECK(dcc_syncreq_parse(TEXT("1 2")) == 0u, "a blank inside: no number");
    CHECK(dcc_syncreq_parse(TEXT("99999999999999999999")) == 0xffffffffu, "more than 32 bits: a number, different from the small ones");
    {   char big[40];
        for (i = 0; i < 40; ++i) big[i] = '1';
        CHECK(dcc_syncreq_parse(big, 40) == 0xffffffffu, "at most 31 bytes are read: 31 ones are above 32 bits");
        for (i = 0; i < 40; ++i) big[i] = i < 2 ? '4' : (i < 31 ? ' ' : 'x');
        CHECK(dcc_syncreq_parse(big, 40) == 44u, "31 bytes read, the blanks at their end cut off: 44 (the x behind the 31st byte is not read)");
        for (i = 0; i < 40; ++i) big[i] = i == 0 ? '9' : (i < 31 ? '\n' : 'x');
        CHECK(dcc_syncreq_parse(big, 40) == 9u, "the bytes after the 31st are not read at all");
    }
    CHECK(dcc_syncreq_parse(NULL, 3) == 0u, "NULL");

    {   struct dcc_syncreq s;
        dcc_syncreq_init(&s);
        CHECK(dcc_syncreq_due(&s, 5000, 1) == 1 && dcc_syncreq_due(&s, 5099, 1) == 0 && dcc_syncreq_due(&s, 5100, 1) == 1, "polled every 100 ms while a picture runs, the first one at once");
        CHECK(dcc_syncreq_due(&s, 5400, 0) == 0 && dcc_syncreq_due(&s, 6100, 0) == 1 && dcc_syncreq_due(&s, 7099, 0) == 0, "once a second while nothing runs");
        CHECK(dcc_syncreq_due(&s, 0xfffffff0u, 1) == 1 && dcc_syncreq_due(&s, 0x80u, 1) == 1 && dcc_syncreq_due(&s, 0xa0u, 1) == 0, "the clock wraps");

        dcc_syncreq_init(&s);
        dcc_syncreq_note(&s, 0, -1);
        CHECK(s.missing == 1u && !s.have && !s.pending && dcc_syncreq_act(&s, 1000) == 0, "no file: counted, no request");
        dcc_syncreq_note(&s, TEXT("abc\n"));
        CHECK(s.bad == 1u && !s.have && !s.pending, "no number: counted bad, no request");
        dcc_syncreq_note(&s, TEXT("3\n"));
        CHECK(s.have && s.value == 3u && s.seen == 1u && s.pending, "the first number read is a request");
        CHECK(dcc_syncreq_act(&s, 10000) == 1 && s.acted == 1u && !s.pending, "answered");
        dcc_syncreq_note(&s, TEXT("3\n"));
        CHECK(!s.pending && s.seen == 1u, "the same number again: nothing");
        dcc_syncreq_note(&s, TEXT("4\n"));
        CHECK(s.pending && s.seen == 2u && s.value == 4u, "a changed number is a request");
        CHECK(dcc_syncreq_act(&s, 10000 + DCC_SYNC_MIN_MS - 1u) == 0 && s.held == 1u && s.pending, "faster than DCC_SYNC_MIN_MS: kept");
        dcc_syncreq_note(&s, TEXT("5\n"));
        CHECK(s.pending && s.seen == 3u, "another change while one is kept: still one request");
        CHECK(dcc_syncreq_act(&s, 10000 + DCC_SYNC_MIN_MS) == 1 && s.acted == 2u && !s.pending, "answered when the time is up, once for both");
        CHECK(dcc_syncreq_act(&s, 20000) == 0, "nothing pending: nothing");
        dcc_syncreq_note(&s, TEXT("junk"));
        dcc_syncreq_note(&s, 0, -1);
        CHECK(s.value == 5u && !s.pending, "a bad or missing read does not change the number that is known");
        dcc_syncreq_note(&s, TEXT("5\n"));
        CHECK(!s.pending, "the same number after a bad read: still no request");
        dcc_syncreq_init(NULL); dcc_syncreq_note(NULL, TEXT("1")); CHECK(dcc_syncreq_act(NULL, 0) == 0 && dcc_syncreq_due(NULL, 0, 1) == 0, "NULL: nothing");
    }
    CHECK(DCC_SYNC_POLL_MS == 100u && DCC_SYNC_MIN_MS == 500u && DCC_SYNC_MAX_BYTES == 31u && same(DCC_SYNC_FILE, "/dev/shmem/mst2-eu-sync.req", 27), "the numbers and the name the HMI part writes");

    out("health and sync: "); out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "HEALTH HOST TEST FAILED\n" : "HEALTH HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
