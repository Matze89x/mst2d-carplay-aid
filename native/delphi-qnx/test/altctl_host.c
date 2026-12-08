/* Host test (hosted libc, no radio): the controller of the second display (src/altctl.c) with a fake clock. It proves the decisions (when showUI and
 * forceKeyFrame are sent, how often, what a refusal or a lost completion does), not that a phone reacts to the commands. */
#include <stddef.h>
#include "../src/altctl.c"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

static struct dcc_altctl_progress progl(uint32_t connected, uint32_t frames, uint32_t keys, uint32_t loss)
{
    struct dcc_altctl_progress p;
    p.connected = connected; p.frames = frames; p.key_frames = keys; p.loss_events = loss;
    return p;
}
static struct dcc_altctl_progress prog(uint32_t connected, uint32_t frames, uint32_t keys)
{
    return progl(connected, frames, keys, 0);
}

int main(void)
{
    struct dcc_altctl c;
    struct dcc_altctl_progress p;
    uint32_t t;
    unsigned i, shows;

    /* nothing before the phone connects or the wait is over */
    dcc_altctl_begin(&c, 1000);
    p = prog(0, 0, 0);
    CHECK(dcc_altctl_step(&c, 1000, &p) == DCC_ALTCTL_NONE, "no command right at the start");
    CHECK(dcc_altctl_step(&c, 1000 + DCC_ALTCTL_SHOW_WAIT_MS - 1, &p) == DCC_ALTCTL_NONE, "no command just before the wait is over");
    CHECK(dcc_altctl_step(&c, 1000 + DCC_ALTCTL_SHOW_WAIT_MS, &p) == DCC_ALTCTL_SHOW, "showUI after the wait although nobody connected");

    /* the phone connects: showUI at once */
    dcc_altctl_begin(&c, 5000);
    p = prog(1, 0, 0);
    CHECK(dcc_altctl_step(&c, 5100, &p) == DCC_ALTCTL_SHOW, "showUI as soon as the phone connected");
    dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 5100, 0);
    CHECK(c.show_sent == 1 && c.pending == DCC_ALTCTL_SHOW, "showUI counted and in flight");
    CHECK(dcc_altctl_step(&c, 5200, &p) == DCC_ALTCTL_NONE, "nothing while a command is in flight");
    dcc_altctl_done(&c, DCC_ALTCTL_SHOW, 0);
    CHECK(c.show_ok == 1 && !c.pending && c.show_status == 0, "completion ok");
    CHECK(dcc_altctl_step(&c, 5300, &p) == DCC_ALTCTL_NONE, "no repeat right after the answer");
    CHECK(dcc_altctl_step(&c, 5100 + DCC_ALTCTL_SHOW_RETRY_MS, &p) == DCC_ALTCTL_SHOW, "showUI repeated when no frame came");

    /* frames arrive: no more showUI; a key frame is asked for until one is published */
    p = prog(1, 3, 0);
    CHECK(dcc_altctl_step(&c, 8200, &p) == DCC_ALTCTL_KEYFRAME, "frames but no key frame: forceKeyFrame");
    dcc_altctl_sent(&c, DCC_ALTCTL_KEYFRAME, 8200, 0);
    dcc_altctl_done(&c, DCC_ALTCTL_KEYFRAME, 0);
    CHECK(c.key_sent == 1 && c.key_ok == 1, "forceKeyFrame counted, ok");
    CHECK(dcc_altctl_step(&c, 8300, &p) == DCC_ALTCTL_NONE, "no second key frame request right away");
    CHECK(dcc_altctl_step(&c, 8200 + DCC_ALTCTL_KEY_RETRY_MS, &p) == DCC_ALTCTL_KEYFRAME, "forceKeyFrame repeated after the retry time");
    p = prog(1, 9, 1);
    CHECK(dcc_altctl_step(&c, 20000, &p) == DCC_ALTCTL_NONE, "key frame published: nothing more to do");

    /* the number of repeats is limited */
    dcc_altctl_begin(&c, 0);
    p = prog(1, 0, 0);
    shows = 0;
    for (t = 0, i = 0; i < 200; ++i, t += 1000) {
        int a = dcc_altctl_step(&c, t, &p);
        if (a == DCC_ALTCTL_SHOW) { ++shows; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, 0); }
    }
    CHECK(shows == DCC_ALTCTL_SHOW_MAX && c.show_sent == DCC_ALTCTL_SHOW_MAX, "showUI is sent DCC_ALTCTL_SHOW_MAX times at most");
    dcc_altctl_begin(&c, 0);
    p = prog(1, 5, 0);
    c.show_sent = 1;
    for (t = 0, i = 0; i < 200; ++i, t += 1000) {
        int a = dcc_altctl_step(&c, t, &p);
        if (a == DCC_ALTCTL_KEYFRAME) { dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, 0); }
    }
    CHECK(c.key_sent == DCC_ALTCTL_KEY_MAX, "forceKeyFrame is sent DCC_ALTCTL_KEY_MAX times at most");

    /* SendCommand refused: counted, nothing in flight, tried again after the retry time */
    dcc_altctl_begin(&c, 0);
    p = prog(1, 0, 0);
    CHECK(dcc_altctl_step(&c, 10, &p) == DCC_ALTCTL_SHOW, "start");
    dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 10, -6728);
    CHECK(c.show_refused == 1 && !c.pending && c.show_status == (uint32_t)-6728, "refusal counted with its status, nothing in flight");
    CHECK(dcc_altctl_step(&c, 20, &p) == DCC_ALTCTL_NONE, "no immediate retry after a refusal");
    CHECK(dcc_altctl_step(&c, 10 + DCC_ALTCTL_SHOW_RETRY_MS, &p) == DCC_ALTCTL_SHOW, "retry after the retry time");

    /* a failing completion is counted; a completion that never comes is given up */
    dcc_altctl_begin(&c, 0);
    p = prog(1, 0, 0);
    dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 0, 0);
    dcc_altctl_done(&c, DCC_ALTCTL_SHOW, -6714);
    CHECK(c.show_failed == 1 && c.show_ok == 0 && c.show_status == (uint32_t)-6714, "failed completion counted with its status");
    dcc_altctl_begin(&c, 0);
    dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 100, 0);
    CHECK(dcc_altctl_step(&c, 100 + DCC_ALTCTL_PENDING_MS - 1, &p) == DCC_ALTCTL_NONE, "still waiting for the completion");
    CHECK(dcc_altctl_step(&c, 100 + DCC_ALTCTL_PENDING_MS + DCC_ALTCTL_SHOW_RETRY_MS, &p) == DCC_ALTCTL_SHOW, "lost completion given up, retry");

    /* ---- beta.17: recovery after a loss ---- */
    {   uint32_t start, due[8];
        int a;
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 500, 1, 0);
        CHECK(dcc_altctl_step(&c, 10000, &p) == DCC_ALTCTL_NONE && !c.rec_open, "a running stream with no loss: no request");
        /* the first loss: the request goes out at once, then after 1, 2, 4, 8, 8 s */
        start = 20000;
        p = progl(1, 600, 1, 1);
        a = dcc_altctl_step(&c, start, &p);
        CHECK(a == DCC_ALTCTL_RECOVER && c.rec_open && c.rec_episodes == 1, "a loss: forceKeyFrame at once (recovery), episode open");
        dcc_altctl_sent(&c, a, start, 0);
        CHECK(c.rec_requests == 1 && c.rec_tries == 1 && c.pending == DCC_ALTCTL_RECOVER && c.rec_due == start + 1000u, "sent: counted, next try due after 1 s");
        dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        CHECK(c.rec_ok == 1 && !c.pending && c.rec_status == 0, "completion ok, nothing in flight");
        CHECK(dcc_altctl_step(&c, start + 999u, &p) == DCC_ALTCTL_NONE, "no second request before the backoff is over");
        for (i = 1; i < 6; ++i) {
            t = c.rec_due;
            a = dcc_altctl_step(&c, t - 1u, &p);
            CHECK(a == DCC_ALTCTL_NONE, "not one millisecond before the due time");
            a = dcc_altctl_step(&c, t, &p);
            CHECK(a == DCC_ALTCTL_RECOVER, "the next request at the due time");
            dcc_altctl_sent(&c, a, t, 0);
            dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
            due[i] = c.rec_due - t;
        }
        CHECK(due[1] == 2000u && due[2] == 4000u && due[3] == 8000u && due[4] == 8000u && due[5] == 8000u, "backoff 1, 2, 4, 8 s, then 8 s");
        CHECK(c.rec_requests == 6u && c.rec_open, "six requests so far, still waiting for the key frame");
        /* a key frame is published: the episode ends, how long it took is recorded */
        t = c.rec_due - 3000u;
        p = progl(1, 900, 2, 1);
        CHECK(dcc_altctl_step(&c, t, &p) == DCC_ALTCTL_NONE && !c.rec_open && c.rec_resolved == 1, "a key frame ends the episode, no more requests");
        CHECK(c.rec_wait_last == t - start && c.rec_wait_max == t - start, "the wait of the episode is recorded");
        CHECK(dcc_altctl_step(&c, t + 60000u, &p) == DCC_ALTCTL_NONE, "and stays quiet");
    }
    {   /* a new loss soon after the start of an episode waits for the gap between episodes; a loss during an episode is covered by it */
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 100, 1, 1);
        CHECK(dcc_altctl_step(&c, 1000, &p) == DCC_ALTCTL_RECOVER, "episode 1 opens");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, 1000, 0); dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        p = progl(1, 110, 1, 2);
        CHECK(dcc_altctl_step(&c, 1100, &p) == DCC_ALTCTL_NONE && c.rec_episodes == 1 && !c.rec_wanted, "another loss while the episode is open: covered, no second episode");
        p = progl(1, 120, 2, 2);
        CHECK(dcc_altctl_step(&c, 1200, &p) == DCC_ALTCTL_NONE && c.rec_resolved == 1, "key frame: episode 1 ends");
        p = progl(1, 130, 2, 3);
        CHECK(dcc_altctl_step(&c, 1300, &p) == DCC_ALTCTL_NONE && c.rec_wanted && !c.rec_open, "a new loss 300 ms after the start of episode 1: kept, waits for the gap");
        CHECK(dcc_altctl_step(&c, 1000 + DCC_ALTCTL_REC_GAP_MS - 1u, &p) == DCC_ALTCTL_NONE, "not before the gap is over");
        CHECK(dcc_altctl_step(&c, 1000 + DCC_ALTCTL_REC_GAP_MS, &p) == DCC_ALTCTL_RECOVER && c.rec_episodes == 2, "episode 2 at the end of the gap");
    }
    {   /* a refusal, a lost completion, a limit on the requests, and an abandoned episode that a new loss can start again */
        uint32_t last = 0;
        int a, requests = 0;
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 100, 1, 1);
        a = dcc_altctl_step(&c, 5000, &p);
        dcc_altctl_sent(&c, a, 5000, -6728);
        CHECK(c.rec_refused == 1 && !c.pending && c.rec_status == (uint32_t)-6728 && c.rec_tries == 1u, "refused: counted with its status, nothing in flight, the try is used");
        CHECK(dcc_altctl_step(&c, 5500, &p) == DCC_ALTCTL_NONE && dcc_altctl_step(&c, 6000, &p) == DCC_ALTCTL_RECOVER, "after a refusal the next try comes after the backoff");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, 6000, 0);          /* accepted, but the completion never arrives */
        CHECK(dcc_altctl_step(&c, 8000, &p) == DCC_ALTCTL_NONE, "a request in flight blocks the next one even if the backoff is over");
        CHECK(dcc_altctl_step(&c, 6000 + DCC_ALTCTL_PENDING_MS, &p) == DCC_ALTCTL_RECOVER, "lost completion given up, next try");
        dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, -6714);
        CHECK(c.rec_failed == 1 && c.rec_status == (uint32_t)-6714, "a failed completion is counted");
        /* the rest of the episode with no key frame ever */
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 100, 1, 1);
        for (t = 0, i = 0; i < 400; ++i, t += 1000) {
            a = dcc_altctl_step(&c, t, &p);
            if (a == DCC_ALTCTL_RECOVER) { ++requests; last = t; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, 0); }
        }
        CHECK(requests == (int)DCC_ALTCTL_REC_MAX_TRIES && c.rec_requests == DCC_ALTCTL_REC_MAX_TRIES, "at most DCC_ALTCTL_REC_MAX_TRIES requests in an episode");
        CHECK(!c.rec_open && c.rec_abandoned == 1u && last < 100000u, "then the episode is given up (counted)");
        p = progl(1, 100, 1, 2);
        CHECK(dcc_altctl_step(&c, 500000u, &p) == DCC_ALTCTL_RECOVER && c.rec_episodes == 2u, "a new loss opens a new episode afterwards");
    }
    {   /* before the first key frame the start logic is in charge, and a loss from that time does not start an episode later */
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 5, 0, 1);
        CHECK(dcc_altctl_step(&c, 3000, &p) == DCC_ALTCTL_KEYFRAME && !c.rec_open && c.rec_episodes == 0, "no key frame yet: the start logic asks, not the recovery");
        p = progl(1, 9, 1, 1);
        CHECK(dcc_altctl_step(&c, 3100, &p) == DCC_ALTCTL_NONE && !c.rec_open && !c.rec_wanted, "the first key frame arrives: the earlier loss is moot");
    }
    {   /* the 32-bit clock wraps in the middle of an episode */
        uint32_t t0 = 0xfffffc00u;
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 100, 1, 1);
        CHECK(dcc_altctl_step(&c, t0, &p) == DCC_ALTCTL_RECOVER, "wrap: first request");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, t0, 0); dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        CHECK(dcc_altctl_step(&c, t0 + 999u, &p) == DCC_ALTCTL_NONE, "wrap: not yet");
        CHECK(dcc_altctl_step(&c, t0 + 1000u, &p) == DCC_ALTCTL_RECOVER, "wrap: second request after 1 s across the wrap");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, t0 + 1000u, 0); dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        CHECK(c.rec_due == t0 + 1000u + 2000u, "wrap: and the third is due 2 s later (a time that lies behind the wrap)");
        p = progl(1, 100, 2, 1);
        CHECK(dcc_altctl_step(&c, t0 + 1500u, &p) == DCC_ALTCTL_NONE && c.rec_wait_last == 1500u, "wrap: wait measured across the wrap");
    }

    /* wrap of the 32-bit clock */
    dcc_altctl_begin(&c, 0xfffffff0u);
    p = prog(0, 0, 0);
    CHECK(dcc_altctl_step(&c, 0x20u, &p) == DCC_ALTCTL_NONE, "clock wrap: wait not over after 48 ms");
    CHECK(dcc_altctl_step(&c, 0xfffffff0u + DCC_ALTCTL_SHOW_WAIT_MS, &p) == DCC_ALTCTL_SHOW, "clock wrap: wait over after the full time");

    /* bad arguments */
    CHECK(dcc_altctl_step(NULL, 0, &p) == DCC_ALTCTL_NONE && dcc_altctl_step(&c, 0, NULL) == DCC_ALTCTL_NONE, "NULL arguments: nothing");
    dcc_altctl_sent(NULL, DCC_ALTCTL_SHOW, 0, 0);
    dcc_altctl_done(NULL, DCC_ALTCTL_SHOW, 0);
    dcc_altctl_begin(&c, 0);
    dcc_altctl_sent(&c, 9, 0, 0);
    dcc_altctl_done(&c, 9, 0);
    CHECK(!c.show_sent && !c.key_sent && !c.pending, "unknown action ignored");

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "ALTCTL HOST TEST FAILED\n" : "ALTCTL HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
