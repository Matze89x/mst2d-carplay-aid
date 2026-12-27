/* Host test (hosted libc, no radio): a picture of the phone that stands still (include/dcc_silence.h) with a fake clock and a fake phone. */
#include "../include/dcc_silence.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

struct phone { uint32_t frames, signs, moving, answers, alive, due; };
static uint32_t asked, shown, first_ask, lost_at;

/* `ms` milliseconds in steps of 100: a moving map gives 10 pictures a second, a sign of life comes every second, a key frame 200 ms after the question and another picture 300 ms later */
static uint32_t run(struct dcc_silence *s, struct phone *p, uint32_t now, uint32_t ms, int ready)
{
    uint32_t end = now + ms;
    asked = shown = first_ask = lost_at = 0;
    for (; now != end; now += 100u) {
        int w;
        if (p->moving) ++p->frames;
        if (p->due && now == p->due) { ++p->frames; p->due = 0; }
        if (p->alive && now % 1000u == 0) ++p->signs;
        w = dcc_silence_step(s, now, p->frames, p->signs, ready);
        if (w) { ++asked; if (!first_ask) first_ask = now; if (w == DCC_SILENCE_SHOW) ++shown; if (p->answers) p->due = now + 200u; }
        if (s->lost && !lost_at) lost_at = now;
    }
    return now;
}

int main(void)
{
    struct dcc_silence s = {0};
    struct phone p = {0};
    uint32_t t = 100000;

    dcc_silence_begin(&s);
    p.alive = 1;
    t = run(&s, &p, t, 120000, 1);
    CHECK(asked == 0, "no picture yet: nothing is asked (the start of the picture is the job of dcc_altctl.h)");
    p.moving = 1; p.answers = 1;
    t = run(&s, &p, t, 600000, 1);
    CHECK(asked == 0 && !s.lost, "a map that moves: never a question");

    p.moving = 0;
    t = run(&s, &p, t, 600000, 1);   /* ten minutes in a car park */
    CHECK(first_ask >= t - 600000 + 5000 && first_ask <= t - 600000 + 6100, "still: the first question after six seconds");
    CHECK(asked >= 10 && asked <= 14, "answered every time: the questions become rare (at most one a minute)");
    CHECK(shown == 0 && !s.lost && s.losses == 0 && s.gap_ms == DCC_SILENCE_LONGEST_MS, "no showUI, never lost");
    p.moving = 1;
    t = run(&s, &p, t, 5000, 1);
    CHECK(s.gap_ms == DCC_SILENCE_FIRST_MS && asked == 0, "it moves again: the short time counts again");

    p.moving = 0; p.answers = 0;      /* the picture hangs, the connection lives */
    t = run(&s, &p, t, 40000, 1);
    CHECK(shown == 1 && s.lost && s.losses == 1 && lost_at - (t - 40000) >= 22000 && lost_at - (t - 40000) <= 26000, "it answered before and does not now: third question showUI, after about 24 s the map is lost");
    t = run(&s, &p, t, 120000, 1);
    CHECK(asked >= 3 && asked <= 5 && s.lost && s.losses == 1, "then a question every half minute");
    p.moving = 1;
    t = run(&s, &p, t, 1000, 1);
    CHECK(!s.lost, "the phone sends again: not lost");

    dcc_silence_begin(&s); p.frames = 0;   /* another connection, a phone that never answers such questions */
    t = run(&s, &p, t, 5000, 1);
    p.moving = 0;
    t = run(&s, &p, t, 300000, 1);
    CHECK(!s.lost && shown == 1, "no answer ever, but it shows signs of life: the map stays");
    p.alive = 0;
    t = run(&s, &p, t, 100000, 1);
    CHECK(s.lost, "no sign of life either: lost");

    dcc_silence_begin(&s); p.frames = 0; p.moving = 1; p.alive = 1; p.answers = 1;
    t = run(&s, &p, t, 5000, 1);
    p.moving = 0;
    t = run(&s, &p, t, 60000, 0);
    CHECK(asked == 0 && !s.lost, "not ready (another command, the map switched off): nothing is asked");
    CHECK(dcc_silence_step(&s, 0, 5, 5, 1) == 0 && dcc_silence_step(0, 5, 5, 5, 1) == 0, "no clock, no object");

    dcc_silence_begin(&s); p.frames = 0; p.moving = 1;      /* the 32-bit clock wraps */
    t = run(&s, &p, 0xffffffffu - 3295u, 3000, 1);
    p.moving = 0; p.due = 0;
    t = run(&s, &p, t, 30000, 1);
    CHECK(asked >= 1 && asked <= 3 && !s.lost, "across the wrap of the clock");

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "SILENCE HOST TEST FAILED\n" : "SILENCE HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
