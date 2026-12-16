/* Host test (hosted libc, no radio): the decisions for day/night on the second display (include/dcc_night.h). It proves WHEN setNightMode is sent
 * (session start, change of the value, retries, limits, switch), not that a phone reacts to it. */
#include <stddef.h>
#include "../include/dcc_night.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

int main(void)
{
    struct dcc_night n;
    uint32_t t;
    unsigned i, sends;

    /* the switch: no file = on, a file = on unless its first character is 0 */
    CHECK(dcc_night_switch(0, 0), "no file: on");
    CHECK(dcc_night_switch(1, '1') && dcc_night_switch(1, 'x') && dcc_night_switch(1, 0), "a file with 1, any other character or nothing: on");
    CHECK(!dcc_night_switch(1, '0'), "a file starting with 0: off");

    /* nothing is sent before a value is known or a session has begun */
    dcc_night_init(&n);
    CHECK(!dcc_night_step(&n, 1000, 1), "nothing without a value and a session");
    CHECK(dcc_night_observe(&n, 1) == 0 && n.known && n.value == 1 && n.seen == 1 && n.changes == 0, "the first value is no change");
    CHECK(!dcc_night_step(&n, 1000, 1), "a value but no session: nothing");
    dcc_night_begin(&n);
    CHECK(!dcc_night_step(&n, 1000, 0), "not ready (phone not connected or another command in flight): nothing");
    CHECK(dcc_night_step(&n, 1000, 1), "session, value, ready: send");
    CHECK(!dcc_night_step(NULL, 1000, 1), "NULL: nothing");

    /* accepted: nothing more until the value changes */
    dcc_night_sent(&n, 1000, 1, 0);
    CHECK(n.sent == 1 && n.sent_valid && n.sent_value == 1 && n.tries == 1, "sent and counted");
    CHECK(!dcc_night_step(&n, 1001, 1) && !dcc_night_step(&n, 900000, 1), "an accepted value is not sent again");
    dcc_night_done(&n, 0);
    CHECK(n.ok == 1 && n.status == 0 && n.sent_valid, "completion ok");
    CHECK(dcc_night_observe(&n, 1) == 0 && !dcc_night_step(&n, 5000, 1), "the same value seen again: no change, nothing to send");
    CHECK(n.seen == 2, "every readable /info counts as seen");

    /* the value changes: it is sent at once (the one command that was accepted is not in flight any more) */
    CHECK(dcc_night_observe(&n, 0) == 1 && n.changes == 1 && n.value == 0, "day again: a change");
    CHECK(dcc_night_step(&n, 6000, 1), "a changed value is sent");
    CHECK(!dcc_night_step(&n, 6000, 0), "but only when ready");
    dcc_night_sent(&n, 6000, 0, 0);
    dcc_night_done(&n, 0);
    CHECK(n.sent == 2 && n.ok == 2 && !dcc_night_step(&n, 7000, 1), "day sent, done");
    CHECK(dcc_night_observe(&n, 2) == 1 && n.value == 1, "any non-zero value is night");

    /* a new session sends the remembered value again, whatever was sent before */
    dcc_night_begin(&n);
    CHECK(dcc_night_step(&n, 8000, 1), "a new session: send again");
    dcc_night_sent(&n, 8000, 1, 0);
    dcc_night_done(&n, 0);

    /* a refusal is tried again after the retry time, a failed completion too, both limited */
    dcc_night_init(&n);
    dcc_night_observe(&n, 1);
    dcc_night_begin(&n);
    CHECK(dcc_night_step(&n, 100, 1), "start");
    dcc_night_sent(&n, 100, 1, -6728);
    CHECK(n.refused == 1 && !n.sent_valid && n.status == (uint32_t)-6728 && n.sent == 0, "a refusal is counted with its status");
    CHECK(!dcc_night_step(&n, 100 + DCC_NIGHT_RETRY_MS - 1u, 1), "not before the retry time");
    CHECK(dcc_night_step(&n, 100 + DCC_NIGHT_RETRY_MS, 1), "retry after the retry time");
    dcc_night_sent(&n, 100 + DCC_NIGHT_RETRY_MS, 1, 0);
    dcc_night_done(&n, -6714);
    CHECK(n.failed == 1 && !n.sent_valid && n.status == (uint32_t)-6714, "a failed completion is counted, the value counts as not delivered");
    CHECK(dcc_night_step(&n, 100 + 2u * DCC_NIGHT_RETRY_MS, 1), "and tried again");
    sends = 2;
    for (t = 100 + 2u * DCC_NIGHT_RETRY_MS, i = 0; i < 100; ++i, t += DCC_NIGHT_RETRY_MS) {
        if (dcc_night_step(&n, t, 1)) { ++sends; dcc_night_sent(&n, t, 1, -1); }
    }
    CHECK(n.tries == DCC_NIGHT_MAX_TRIES && sends == DCC_NIGHT_MAX_TRIES, "at most DCC_NIGHT_MAX_TRIES sends for one value");
    CHECK(n.gave_up == 1 && !dcc_night_step(&n, 9000000u, 1), "then it is given up (counted once)");
    dcc_night_observe(&n, 0);
    CHECK(dcc_night_step(&n, 9000000u, 1) && n.tries == 0, "a new value starts the count again");
    dcc_night_begin(&n);
    CHECK(n.tries == 0 && dcc_night_step(&n, 9000000u, 1), "a new session too");

    /* a value that changes while a command is on its way is sent after it */
    dcc_night_init(&n);
    dcc_night_observe(&n, 1);
    dcc_night_begin(&n);
    dcc_night_sent(&n, 10, 1, 0);
    dcc_night_observe(&n, 0);
    CHECK(dcc_night_step(&n, 20, 1), "day while night was being sent: the new value is sent next");
    dcc_night_sent(&n, 20, 0, 0);
    CHECK(!dcc_night_step(&n, 30, 1) && n.sent_value == 0, "and then it rests");

    /* the 32-bit clock wraps */
    dcc_night_init(&n);
    dcc_night_observe(&n, 1);
    dcc_night_begin(&n);
    dcc_night_sent(&n, 0xfffffe00u, 1, -1);
    CHECK(!dcc_night_step(&n, 0xfffffe00u + DCC_NIGHT_RETRY_MS - 1u, 1) && dcc_night_step(&n, 0xfffffe00u + DCC_NIGHT_RETRY_MS, 1), "retry time across the clock wrap");

    /* bad arguments */
    dcc_night_observe(NULL, 1);
    dcc_night_begin(NULL);
    dcc_night_sent(NULL, 0, 0, 0);
    dcc_night_done(NULL, 0);
    dcc_night_init(NULL);
    CHECK(1, "NULL arguments do not crash");

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "NIGHT HOST TEST FAILED\n" : "NIGHT HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
