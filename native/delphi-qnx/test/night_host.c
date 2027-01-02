/* Host test (hosted libc, no radio): the decisions for day/night on the second display (include/dcc_night.h). It proves WHEN setNightMode is sent
 * (session start, change of the value, retries, limits, switch), not that a phone reacts to it. */
#include <stddef.h>
#include "../include/dcc_night.h"
#include "../include/dcc_appear.h"
#include "../include/dcc_colour.h"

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

    {   /* AID2 build: who decides */
        uint32_t v = 9;
        CHECK(dcc_night_choose('d', 1, 1, 0, &v) == DCC_NIGHT_BY_MENU && v == 0, "menu: always day, although the car says night");
        CHECK(dcc_night_choose('n', 1, 0, 0, &v) == DCC_NIGHT_BY_MENU && v == 1, "menu: always night, although the car says day");
        CHECK(dcc_night_choose('a', 1, 1, 0, &v) == DCC_NIGHT_BY_RADIO && v == 1 && dcc_night_choose('a', 1, 0, 0, &v) == DCC_NIGHT_BY_RADIO && v == 0, "by itself: the car decides, both ways");
        CHECK(dcc_night_choose(0, 1, 1, 0, &v) == DCC_NIGHT_BY_RADIO && v == 1 && dcc_night_choose('1', 1, 0, 0, &v) == DCC_NIGHT_BY_RADIO && v == 0, "no menu file or another letter: the car");
        CHECK(dcc_night_choose('a', 0, 1, 0, &v) == 0 && dcc_night_choose(0, 0, 0, 0, &v) == 0, "the car's value not known yet: nothing is decided");
        /* beta.50: the car's own value, read directly */
        CHECK(dcc_night_choose('c', 1, 1, '1', &v) == DCC_NIGHT_BY_CAR && v == 0, "car directly: day design, although the radio says night");
        CHECK(dcc_night_choose('c', 1, 0, '2', &v) == DCC_NIGHT_BY_CAR && v == 1 && dcc_night_choose('C', 0, 0, '2', &v) == DCC_NIGHT_BY_CAR && v == 1, "car directly: night design, although the radio says day or nothing");
        CHECK(dcc_night_choose('c', 1, 1, '0', &v) == DCC_NIGHT_BY_RADIO && v == 1 && dcc_night_choose('c', 1, 0, 0, &v) == DCC_NIGHT_BY_RADIO && v == 0 && dcc_night_choose('c', 1, 1, '3', &v) == DCC_NIGHT_BY_RADIO, "car directly, but its value is not known: the radio's value");
        CHECK(dcc_night_choose('c', 0, 0, 0, &v) == 0, "car directly, nothing known at all: nothing is decided");
        CHECK(dcc_night_choose('a', 1, 1, '1', &v) == DCC_NIGHT_BY_CAR && v == 0 && dcc_night_choose(0, 1, 0, '2', &v) == DCC_NIGHT_BY_CAR && v == 1, "0.5.1.13: by itself follows the car's own value when it is known, although the radio's older value says the opposite");
        CHECK(dcc_night_choose('a', 0, 0, '2', &v) == DCC_NIGHT_BY_CAR && v == 1 && dcc_night_choose('a', 1, 1, '0', &v) == DCC_NIGHT_BY_RADIO && v == 1 && dcc_night_choose('a', 1, 0, 0, &v) == DCC_NIGHT_BY_RADIO && v == 0, "by itself: the car's value alone is enough; not known: the radio's value as before");
        CHECK(dcc_night_choose('d', 1, 1, '2', &v) == DCC_NIGHT_BY_MENU && v == 0 && dcc_night_choose('n', 1, 0, '1', &v) == DCC_NIGHT_BY_MENU && v == 1, "always light / always dark win over the car's own value");
    }
    {   /* AID2 build: day, and a map program that only reacts to a change */
        uint32_t seq[8], when[8], k = 0, ms;
        dcc_night_init(&n); dcc_night_set(&n, 0); dcc_night_begin(&n);
        for (ms = 1000; ms < 20000; ms += 100) {
            if (ms == 3000) dcc_night_kick(&n, ms);
            if (dcc_night_step(&n, ms, 1)) { if (k < 8) { seq[k] = n.next; when[k] = ms; } ++k; dcc_night_sent(&n, ms, n.next, 0); dcc_night_done(&n, 0); }
        }
        CHECK(k == 3 && seq[0] == 0 && seq[1] == 1 && seq[2] == 0, "day, then night for a moment, then day");
        CHECK(when[1] == 3000 + DCC_NIGHT_KICK_WAIT_MS && when[2] == when[1] + DCC_NIGHT_KICK_GAP_MS && n.kicks == 1 && n.kick == 0, "at the times that were meant, once");
        dcc_night_init(&n); dcc_night_set(&n, 1); dcc_night_begin(&n); k = 0;
        for (ms = 1000; ms < 20000; ms += 100) {
            if (ms == 3000) dcc_night_kick(&n, ms);
            if (dcc_night_step(&n, ms, 1)) { if (k < 8) seq[k] = n.next; ++k; dcc_night_sent(&n, ms, n.next, 0); dcc_night_done(&n, 0); }
        }
        CHECK(k == 2 && seq[0] == 1 && seq[1] == 1 && n.kicks == 0, "by night: night again, never a bright moment");
        dcc_night_init(&n); dcc_night_set(&n, 0); dcc_night_begin(&n);
        CHECK(dcc_night_step(&n, 10, 1), "day due"); dcc_night_sent(&n, 10, n.next, 0); dcc_night_kick(&n, 20);
        CHECK(dcc_night_step(&n, 2000, 1) && n.next == 1, "the other value due"); dcc_night_sent(&n, 2000, n.next, 0); dcc_night_done(&n, -1);
        CHECK(!dcc_night_step(&n, 2100, 1) && dcc_night_step(&n, 2900, 1) && n.next == 0, "the phone refused the other value: day is sent all the same");
        dcc_night_sent(&n, 2900, n.next, -1);
        CHECK(!dcc_night_step(&n, 3000, 1) && dcc_night_step(&n, 2900 + DCC_NIGHT_RETRY_MS, 1) && n.next == 0, "day itself refused: tried again like always");
        dcc_night_init(&n); dcc_night_set(&n, 0); dcc_night_begin(&n); dcc_night_step(&n, 10, 1); dcc_night_sent(&n, 10, 0, 0); dcc_night_kick(&n, 20);
        dcc_night_step(&n, 2000, 1); dcc_night_sent(&n, 2000, 1, 0);
        dcc_night_set(&n, 1);
        CHECK(dcc_night_step(&n, 2100, 1) && n.next == 1, "it gets dark in the middle of it: night is sent"); dcc_night_sent(&n, 2100, 1, 0);
        CHECK(!dcc_night_step(&n, 9000, 1), "and stays");
    }

    {   /* AID2 build: light or dark for the map of the display (dcc_appear.h) */
        static struct dcc_appear a;
        uint32_t day = dcc_appear_value(0, dcc_appear_setting(0)), always = dcc_appear_value(0, dcc_appear_setting(1)), dark = dcc_appear_value(1, dcc_appear_setting(0)), t2;
        unsigned k = 0, j;
        CHECK(dcc_appear_mode(day) == 0 && dcc_appear_set(day) == 1 && dcc_appear_set(always) == 2 && dcc_appear_mode(dark) == 1 && dcc_appear_set(dark) == 1, "mode and setting in one value");
        CHECK(dcc_appear_marking(0) == 2 && dcc_appear_marking(1) == 2 && dcc_appear_value(0, dcc_appear_marking(0)) == 4 && dcc_appear_value(1, dcc_appear_marking(0)) == 5, "0.5.3.16: the colour goes out as always (4 light, 5 dark), also when the car decides");
        CHECK(!dcc_appear_wanted(0, 0) && !dcc_appear_wanted(1, 0) && !dcc_appear_wanted(1, '0') && !dcc_appear_wanted(0, '1') && dcc_appear_wanted(1, '1'), "0.5.3.17: the appearance part is off as delivered, only a file starting with 1 turns it on");
        CHECK(!dcc_appear_step(&a, 5, 1, day), "no session: nothing");
        dcc_appear_begin(&a);
        CHECK(!dcc_appear_step(&a, 5, 0, day), "not ready: nothing");
        CHECK(dcc_appear_step(&a, 5, 1, day) == DCC_APPEAR_MAP_ACTION, "the map first");
        dcc_appear_sent(&a, DCC_APPEAR_MAP_ACTION, 5, 0); dcc_appear_done(&a, DCC_APPEAR_MAP_ACTION, 0);
        CHECK(dcc_appear_step(&a, 6, 1, day) == DCC_APPEAR_UI_ACTION, "then the rest");
        dcc_appear_sent(&a, DCC_APPEAR_UI_ACTION, 6, 0); dcc_appear_done(&a, DCC_APPEAR_UI_ACTION, 0);
        CHECK(!dcc_appear_step(&a, 7, 1, day) && !dcc_appear_step(&a, 900000, 1, day), "both told: rest");
        CHECK(dcc_appear_step(&a, 8, 1, always) == DCC_APPEAR_MAP_ACTION, "another setting: told again");
        CHECK(dcc_appear_step(&a, 8, 1, dark) == DCC_APPEAR_MAP_ACTION, "another mode: told again");
        dcc_appear_sent(&a, DCC_APPEAR_MAP_ACTION, 8, 0); CHECK(dcc_appear_step(&a, 8, 1, dark) == DCC_APPEAR_UI_ACTION, "the rest follows"); dcc_appear_sent(&a, DCC_APPEAR_UI_ACTION, 8, 0);
        dcc_appear_again(&a, 3000);
        CHECK(!dcc_appear_step(&a, 2999, 1, dark) && dcc_appear_step(&a, 3000, 1, dark) == DCC_APPEAR_MAP_ACTION && !a.again, "once more after the first picture");
        dcc_appear_sent(&a, DCC_APPEAR_MAP_ACTION, 3000, 0); (void)dcc_appear_step(&a, 3000, 1, dark); dcc_appear_sent(&a, DCC_APPEAR_UI_ACTION, 3000, 0);
        CHECK(!dcc_appear_step(&a, 9000, 1, dark), "and only once");
        dcc_appear_begin(&a);
        for (t2 = 0xffffff00u, j = 0; j < 400u; ++j, t2 += 100u) {      /* across the wrap of the clock */
            int c = dcc_appear_step(&a, t2, 1, day);
            if (c) { ++k; dcc_appear_sent(&a, c, t2, c == DCC_APPEAR_MAP_ACTION ? -1 : 0); if (c == DCC_APPEAR_UI_ACTION) dcc_appear_done(&a, c, -5); }
        }
        CHECK(k == 2u * DCC_APPEAR_MAX_TRIES && a.refused == DCC_APPEAR_MAX_TRIES && a.failed == DCC_APPEAR_MAX_TRIES, "refused or failed: a few times each, then never again");
        CHECK(dcc_appear_step(&a, t2, 1, dark) == DCC_APPEAR_MAP_ACTION, "a new value starts the count again");
    }

    {   /* AID2 build: the colour test (dcc_colour.h) */
        static struct dcc_colour c;
        static const char path[] = DCC_COLOUR_PICTURE;
        uint32_t t3, taken = 0, first = 0, ends = 0, ask = 0, sends = 0, start, r, last_send = 0, key_due = 0, bad = 0, steps_seen = 0;
        CHECK(path[DCC_COLOUR_DIGITS] == '0' && path[DCC_COLOUR_DIGITS + 1u] == '0' && path[DCC_COLOUR_DIGITS + 2u] == '.' && path[DCC_COLOUR_DIGITS - 1u] == '-', "the digits of the file name");
        CHECK(dcc_colour_form(0) == 0 && dcc_colour_form(1) == 1 && dcc_colour_form(2) == 2 && dcc_colour_form(3) == 0 && dcc_colour_form(5) == 2 && dcc_colour_form(6) == 0 && dcc_colour_form(9) == 0, "the form of a round");
        dcc_colour_begin(&c, DCC_COLOUR_ROUNDS);
        CHECK(!c.on && dcc_colour_next(&c, 9, 1, 1, 0) == DCC_COLOUR_NOTHING, "all rounds done: rest");
        for (r = 0; r < 3u; ++r) {
            start = r == 1u ? 0xffffc000u : 1000u;      /* once across the wrap of the clock */
            dcc_colour_begin(&c, r);
            taken = sends = ask = ends = first = bad = steps_seen = 0; key_due = 0; last_send = 0;
            for (t3 = start; t3 - start < 90000u; t3 += 100u) {
                uint32_t gone = t3 - start;
                int ready = gone % 700u != 0, what;
                if (key_due && gone >= key_due && r != 2u) { ++taken; key_due = 0; }      /* round 2: no key frame ever comes */
                what = dcc_colour_next(&c, t3, ready, gone >= 2000u, taken);
                if (what == DCC_COLOUR_SEND) {
                    if (!first) first = gone;
                    if (!ready || (last_send && gone - last_send < DCC_COLOUR_GAP_MS)) ++bad;
                    if (c.action == DCC_COLOUR_MAIN_ACTION && c.arg > 1u) ++bad;
                    last_send = gone; ++sends;
                } else if (what == DCC_COLOUR_TAKE) {
                    if (last_send && gone - last_send < DCC_COLOUR_SETTLE_MS) ++bad;
                    if (c.step != ask) ++bad;
                    ++ask; key_due = gone + 300u;
                } else if (what == DCC_COLOUR_END) { ++ends; steps_seen = gone; }
            }
            CHECK(ask == DCC_COLOUR_STEPS && ends == 1 && sends == 12 && !bad && c.phase == 4, "every step once, each with its picture, then the end");
            CHECK(first >= 7000u && steps_seen < 60000u, "not before the map stands, and over within a minute");
        }
        CHECK(c.pictures == 2u * DCC_COLOUR_STEPS && c.rounds_done == 3, "pictures counted; without a key frame it goes on all the same");
        dcc_colour_begin(&c, 0);
        CHECK(dcc_colour_next(&c, 100, 1, 1, 0) == 0 && dcc_colour_next(&c, 4000, 1, 0, 0) == 0 && dcc_colour_next(&c, 5200, 1, 1, 0) == 0 && c.phase == 0, "the map went away: the wait starts again");
    }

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
