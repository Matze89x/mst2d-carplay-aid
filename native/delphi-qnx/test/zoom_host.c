/* Host test (no radio): the zoom keys for the phone's map (include/dcc_zoom.h). It proves what is sent for which counts, not what the phone does with it. */
#include "../include/dcc_zoom.h"
extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static int failures;
#define CHECK(cond, text) do { if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

static int drain(struct dcc_zoom *z, uint32_t *now)      /* sends everything owed at the allowed pace; returns the sum of the steps */
{
    int sum = 0, i, s;
    for (i = 0; i < 1000; ++i) { *now += 20u; s = dcc_zoom_step(z, *now, 1); if (s) { sum += s; dcc_zoom_sent(z, *now, 0); } }
    return sum;
}

int main(void)
{
    static struct dcc_zoom z;
    uint32_t a = 9, b = 9, now = 1000;
    CHECK(dcc_zoom_parse("00000012 00000345\n", 18, &a, &b) && a == 12 && b == 345, "the file");
    CHECK(!dcc_zoom_parse("00000012 0000034\n", 17, &a, &b) && !dcc_zoom_parse("", 0, &a, &b) && !dcc_zoom_parse("0000001x 00000345\n", 18, &a, &b) && !dcc_zoom_parse("00000012 000003450", 18, &a, &b), "half written or damaged: not used");
    dcc_zoom_begin(&z);
    dcc_zoom_observe(&z, 5, 7);
    CHECK(drain(&z, &now) == 0, "keys from before the session are not sent");
    dcc_zoom_observe(&z, 7, 7);
    CHECK(dcc_zoom_step(&z, now, 0) == 0, "not ready: wait");
    CHECK(drain(&z, &now) == 2 && z.sent == 2, "two steps in");
    dcc_zoom_observe(&z, 7, 10);
    CHECK(drain(&z, &now) == -3, "three steps out");
    dcc_zoom_observe(&z, 60, 10);
    CHECK(z.pending == DCC_ZOOM_MAX_PENDING && z.given_up == 45, "the debt is limited");
    dcc_zoom_observe(&z, 60, 11);
    CHECK(z.pending == -1, "turning round drops the rest");
    CHECK(dcc_zoom_step(&z, now, 1) == 0 || now - z.last_sent >= DCC_ZOOM_GAP_MS, "pace");
    dcc_zoom_sent(&z, now, -6728);
    CHECK(z.refused == 1 && !z.pending && !dcc_zoom_step(&z, now + 1000, 1), "a refusal is counted and not repeated");
    dcc_zoom_observe(&z, 1, 0);
    CHECK(!z.pending && z.in == 1, "the HMI started again: counts taken over");
    dcc_zoom_observe(&z, 2, 0);
    dcc_zoom_begin(&z);
    CHECK(!dcc_zoom_step(&z, now + 5000, 1), "a new session owes nothing");
    dcc_zoom_observe(&z, 2, 0);
    CHECK(!z.pending, "and starts from the counts it finds");
    dcc_zoom_done(&z, 0); dcc_zoom_done(&z, 5);
    CHECK(z.ok == 1 && z.failed == 1 && z.status == 5, "completions");
    CHECK(dcc_zoom_direction(1, 'n') == 0 && dcc_zoom_direction(-1, 'n') == 1 && dcc_zoom_direction(1, 'u') == 1 && dcc_zoom_direction(-1, 'u') == 0, "direction, normal and turned round");
    out(failures ? "ZOOM HOST TEST FAILED\n" : "ZOOM HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
