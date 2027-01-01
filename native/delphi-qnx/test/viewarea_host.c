/* Host test (no radio): when the phone is asked to use the other view area (include/dcc_viewarea.h) and which side edges the wide one has
 * (dcc_display_wide in include/dcc_display.h). It proves the rule, not what a phone does with the command. */
#include "../include/dcc_viewarea.h"
#include "../include/dcc_display.h"
extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static int failures;
#define CHECK(cond, text) do { if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

int main(void)
{
    static struct dcc_viewarea v;
    struct dcc_display d, w;
    uint32_t now = 10000;
    CHECK(dcc_viewarea_index('2') == 1 && dcc_viewarea_index('1') == 0, "the car file: 2 = wide, 1 = narrow");
    CHECK(dcc_viewarea_index('0') == -1 && dcc_viewarea_index(0) == -1 && dcc_viewarea_index('3') == -1 && dcc_viewarea_index('\n') == -1, "anything else is not known");
    dcc_viewarea_begin(&v);
    CHECK(v.current == 0 && v.want == 0 && !dcc_viewarea_step(&v, now, 1), "a session begins in the first area, nothing is due");
    dcc_viewarea_observe(&v, -1, now);
    CHECK(v.changes == 0 && !dcc_viewarea_step(&v, now + 5000u, 1), "a view that is not known changes nothing");
    dcc_viewarea_observe(&v, 1, now);
    CHECK(v.want == 1 && v.changes == 1 && !dcc_viewarea_step(&v, now + 699u, 1), "wide wanted: not before it stood 700 ms");
    CHECK(!dcc_viewarea_step(&v, now + 700u, 0), "not ready: wait");
    CHECK(dcc_viewarea_step(&v, now + 700u, 1), "due after 700 ms");
    dcc_viewarea_observe(&v, 1, now + 650u);
    CHECK(v.changes == 1 && v.want_since == now, "the same view again does not start the wait anew");
    dcc_viewarea_sent(&v, now + 700u, 1, 0);
    CHECK(v.sent == 1 && v.tries == 1 && v.asked == 1 && v.current == 0, "sent: the phone has not answered yet");
    CHECK(!dcc_viewarea_step(&v, now + 800u, 1) && dcc_viewarea_step(&v, now + 2700u, 1), "no answer: again after 2 s, not earlier");
    dcc_viewarea_done(&v, 0);
    CHECK(v.ok == 1 && v.current == 1 && v.tries == 0 && !dcc_viewarea_step(&v, now + 9000u, 1), "accepted: the wide area counts, nothing more is due");
    /* back to the narrow view, changed again before the wait is over: nothing is sent */
    now += 20000u;
    dcc_viewarea_observe(&v, 0, now);
    dcc_viewarea_observe(&v, 1, now + 300u);
    CHECK(v.changes == 3 && !dcc_viewarea_step(&v, now + 5000u, 1), "a short flick to the other view and back: no command");
    /* the phone refuses: three tries, then quiet until the view changes again */
    dcc_viewarea_observe(&v, 0, now + 6000u);
    now += 6700u;
    CHECK(dcc_viewarea_step(&v, now, 1), "narrow wanted: due");
    dcc_viewarea_sent(&v, now, 0, 0); dcc_viewarea_done(&v, -6705);
    CHECK(v.failed == 1 && v.current == 1 && !dcc_viewarea_step(&v, now + 1999u, 1) && dcc_viewarea_step(&v, now + 2000u, 1), "refused by the phone: the old area counts, again after 2 s");
    dcc_viewarea_sent(&v, now + 2000u, 0, -1);
    CHECK(v.refused == 1 && v.tries == 2 && dcc_viewarea_step(&v, now + 4000u, 1), "the sender refused: counted, a third try");
    dcc_viewarea_sent(&v, now + 4000u, 0, 0); dcc_viewarea_done(&v, -6705);
    CHECK(v.tries == 3 && v.gave_up == 1 && !dcc_viewarea_step(&v, now + 60000u, 1), "three tries: given up, nothing more is sent");
    dcc_viewarea_observe(&v, 1, now + 61000u);
    CHECK(!dcc_viewarea_step(&v, now + 70000u, 1), "the view the phone still has: nothing to send");
    dcc_viewarea_observe(&v, 0, now + 71000u);
    CHECK(v.tries == 0 && dcc_viewarea_step(&v, now + 71700u, 1), "a new change: tried again");
    dcc_viewarea_begin(&v);
    CHECK(v.current == 0 && v.want == 0 && v.sent == 0 && v.gave_up == 0, "a new session starts clean");

    /* the wide area: 12.3 inch only, standard sides only */
    dcc_display_for(&d, 1u, 0);
    CHECK(dcc_display_wide(&d, 1u, &w) && w.safe_x == 64u && w.safe_w == 672u && w.safe_y == d.safe_y && w.safe_h == d.safe_h && w.width == 800u && w.height == 480u && w.mm_w == d.mm_w && w.fps == d.fps,
          "12.3 inch: the wide area is columns 64 to 736, rows, picture size and rate unchanged");
    CHECK(w.safe_x < d.safe_x && w.safe_x + w.safe_w > d.safe_x + d.safe_w && w.safe_x + w.safe_w <= w.width, "wider on both sides, inside the picture");
    (void)dcc_display_top(&d, 100u);
    CHECK(dcc_display_wide(&d, 1u, &w) && w.safe_y == 100u && w.safe_h == d.safe_h, "own upper edge: kept in the wide area");
    dcc_display_for(&d, 2u, 0);
    CHECK(!dcc_display_wide(&d, 2u, &w), "10.25 inch: the cards use the whole width already, no second area");
    dcc_display_for(&d, 0u, 0);
    CHECK(dcc_viewarea_allowed(1, 1) && !dcc_viewarea_allowed(1, 0) && !dcc_viewarea_allowed(0, 1) && !dcc_viewarea_allowed(0, 0), "0.5.1: the view parts need the debug file AND the test file");
    { static const char *const at[] = DCC_VIEWAREA_TEST_PLACES; CHECK(sizeof at / sizeof at[0] == 7 && at[0][5] == 's' && at[1][4] == '1' && at[3][4] == '2' && at[5][4] == '0', "0.5.1: the test file is looked for in RAM and on the three card places"); }
    CHECK(!dcc_display_wide(&d, 0u, &w), "cluster not known yet: no second area");
    dcc_display_for(&d, 1u, 0); d.safe_x = 270u; d.safe_w = 260u;
    CHECK(!dcc_display_wide(&d, 1u, &w), "cards in the middle (menu) or own numbers: no second area");
    out(failures ? "VIEW AREA HOST TEST FAILED\n" : "VIEW AREA HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
