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
    CHECK(dcc_altctl_step(&c, 5100 + DCC_ALTCTL_SHOW_RETRY_MS, &p) == DCC_ALTCTL_NONE, "beta.26: showUI that the phone accepted is NOT repeated just because no frame came yet");
    CHECK(dcc_altctl_step(&c, 5100 + 60000u, &p) == DCC_ALTCTL_NONE, "... not even a minute later");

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

    /* beta.26: repeats only after an error, at most DCC_ALTCTL_SHOW_MAX in all (the first one and two repeats) */
    dcc_altctl_begin(&c, 0);
    p = prog(1, 0, 0);
    shows = 0;
    for (t = 0, i = 0; i < 200; ++i, t += 1000) {
        int a = dcc_altctl_step(&c, t, &p);
        if (a == DCC_ALTCTL_SHOW) { ++shows; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, 0); }
    }
    CHECK(shows == 1 && c.show_sent == 1, "showUI answered with status 0 is sent exactly once, however long no frame comes");
    dcc_altctl_begin(&c, 0);
    p = prog(1, 0, 0);
    shows = 0;
    for (t = 0, i = 0; i < 200; ++i, t += 1000) {
        int a = dcc_altctl_step(&c, t, &p);
        if (a == DCC_ALTCTL_SHOW) { ++shows; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, -6714); }
    }
    CHECK(shows == DCC_ALTCTL_SHOW_MAX && c.show_sent == DCC_ALTCTL_SHOW_MAX && DCC_ALTCTL_SHOW_MAX == 3u, "showUI that keeps failing: the first one and two repeats, no more");
    CHECK(c.show_failed == DCC_ALTCTL_SHOW_MAX, "every failed completion counted");
    dcc_altctl_begin(&c, 0);
    p = prog(1, 0, 0);
    shows = 0;
    for (t = 0, i = 0; i < 200; ++i, t += 1000) {
        int a = dcc_altctl_step(&c, t, &p);
        if (a == DCC_ALTCTL_SHOW) { ++shows; dcc_altctl_sent(&c, a, t, -6728); }
    }
    CHECK(shows == DCC_ALTCTL_SHOW_MAX && c.show_refused == DCC_ALTCTL_SHOW_MAX, "showUI that SendCommand keeps refusing: the first one and two repeats, no more");
    {   /* the first fails, the repeat is accepted: nothing more afterwards */
        uint32_t when[4]; unsigned n = 0;
        dcc_altctl_begin(&c, 0);
        p = prog(1, 0, 0);
        for (t = 0, i = 0; i < 100; ++i, t += 100) {
            int a = dcc_altctl_step(&c, t, &p);
            if (a == DCC_ALTCTL_SHOW) { if (n < 4) when[n] = t; ++n; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, n == 1 ? -6714 : 0); }
        }
        CHECK(n == 2 && when[1] - when[0] >= DCC_ALTCTL_SHOW_RETRY_MS && when[1] - when[0] < DCC_ALTCTL_SHOW_RETRY_MS + 200u, "first fails, the repeat comes 3 s later and is accepted: two in all");
    }
    {   /* a frame arrives after the failure: no repeat */
        dcc_altctl_begin(&c, 0);
        p = prog(1, 0, 0);
        CHECK(dcc_altctl_step(&c, 0, &p) == DCC_ALTCTL_SHOW, "start");
        dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 0, 0);
        dcc_altctl_done(&c, DCC_ALTCTL_SHOW, -6714);
        p = prog(1, 2, 1);
        CHECK(dcc_altctl_step(&c, DCC_ALTCTL_SHOW_RETRY_MS + 10u, &p) == DCC_ALTCTL_NONE, "a failed showUI is not repeated once frames arrive");
    }
    {   /* a showUI the receiver thread sent itself (reserved as in flight, then recorded) keeps the controller from sending its own */
        dcc_altctl_begin(&c, 0);
        p = prog(1, 0, 0);
        c.pending = DCC_ALTCTL_SHOW;   /* the reservation of the receiver thread */
        CHECK(dcc_altctl_step(&c, 3000, &p) == DCC_ALTCTL_NONE, "reserved by the receiver thread: the controller sends no showUI of its own");
        dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 10, 0);
        dcc_altctl_done(&c, DCC_ALTCTL_SHOW, 0);
        CHECK(c.show_sent == 1 && !c.pending && dcc_altctl_step(&c, 20000, &p) == DCC_ALTCTL_NONE, "recorded: once only");
        dcc_altctl_begin(&c, 0);
        c.pending = DCC_ALTCTL_SHOW;
        dcc_altctl_sent(&c, DCC_ALTCTL_SHOW, 10, -6728);   /* refused: the receiver clears its reservation */
        c.pending = 0;
        CHECK(c.show_refused == 1 && dcc_altctl_step(&c, 10 + DCC_ALTCTL_SHOW_RETRY_MS, &p) == DCC_ALTCTL_SHOW, "refused: one repeat after 3 s");
    }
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
    CHECK(dcc_altctl_step(&c, 100 + DCC_ALTCTL_PENDING_MS + DCC_ALTCTL_SHOW_RETRY_MS, &p) == DCC_ALTCTL_NONE, "lost completion given up: nothing in flight any more, but no error was reported, so no repeat (beta.26)");
    CHECK(c.pending == 0, "the lost completion no longer blocks the other commands");

    /* ---- beta.17: recovery after a loss ---- */
    {   uint32_t start, due[8];
        int a;
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 500, 1, 0);
        CHECK(dcc_altctl_step(&c, 10000, &p) == DCC_ALTCTL_NONE && !c.rec_open, "a running stream with no loss: no request");
        /* the first loss: the request goes out at once, then after 0.25, 0.5, 1, 2, 4, 8 s (the steps 5, 10, 20, 40, 80, 160 of 50 ms) */
        start = 20000;
        p = progl(1, 600, 1, 1);
        a = dcc_altctl_step(&c, start, &p);
        CHECK(a == DCC_ALTCTL_RECOVER && c.rec_open && c.rec_episodes == 1, "a loss: forceKeyFrame at once (recovery), episode open");
        dcc_altctl_sent(&c, a, start, 0);
        CHECK(c.rec_requests == 1 && c.rec_tries == 1 && c.pending == DCC_ALTCTL_RECOVER && c.rec_due == start + 250u, "sent: counted, next try due after 0.25 s");
        dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        CHECK(c.rec_ok == 1 && !c.pending && c.rec_status == 0, "completion ok, nothing in flight");
        CHECK(dcc_altctl_step(&c, start + 249u, &p) == DCC_ALTCTL_NONE, "no second request before the backoff is over");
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
        CHECK(due[1] == 500u && due[2] == 1000u && due[3] == 2000u && due[4] == 4000u && due[5] == 8000u, "backoff 0.25 (checked above), 0.5, 1, 2, 4, 8 s");
        CHECK(dcc_altctl_rec_wait_ms(0) == 250u && dcc_altctl_rec_wait_ms(5) == 8000u && dcc_altctl_rec_wait_ms(6) == 8000u && dcc_altctl_rec_wait_ms(500) == 8000u,
              "the series in units of 50 ms: 5, 10, 20, 40, 80, 160, and 8 s from there on");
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
        CHECK(dcc_altctl_step(&c, 5249, &p) == DCC_ALTCTL_NONE && dcc_altctl_step(&c, 5250, &p) == DCC_ALTCTL_RECOVER, "after a refusal the next try comes after the backoff");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, 5250, 0);          /* accepted, but the completion never arrives */
        CHECK(dcc_altctl_step(&c, 8000, &p) == DCC_ALTCTL_NONE, "a request in flight blocks the next one even if the backoff is over");
        CHECK(dcc_altctl_step(&c, 5250 + DCC_ALTCTL_PENDING_MS, &p) == DCC_ALTCTL_RECOVER, "lost completion given up, next try");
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
        (void)last;
        CHECK(requests > 40 && c.rec_open && c.rec_abandoned == 0u, "no upper limit of the working system: 400 s without a key frame are still an open episode with more than 40 requests");
        CHECK(DCC_ALTCTL_REC_MAX_TRIES >= 1000u, "the safety bound is far beyond anything a drive needs");
        /* the series of one episode: 0, 0.25, 0.75, 1.75, 3.75, 7.75, 15.75 s, then every 8 s */
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 100, 1, 1);
        {   uint32_t at[12];
            int n = 0;
            for (t = 0; t < 60000u && n < 12; t += 10u) {
                a = dcc_altctl_step(&c, t, &p);
                if (a == DCC_ALTCTL_RECOVER) { at[n++] = t; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, 0); }
            }
            CHECK(n == 12 && at[0] == 0u && at[1] == 250u && at[2] == 750u && at[3] == 1750u && at[4] == 3750u && at[5] == 7750u && at[6] == 15750u,
                  "0 / 0.25 / 0.5 / 1 / 2 / 4 / 8 s between the requests");
            CHECK(at[7] == 23750u && at[8] == 31750u && at[11] == 55750u, "then every 8 s without end");
        }
        /* the safety bound itself: the episode is given up after DCC_ALTCTL_REC_MAX_TRIES requests, and a new loss starts a new one */
        dcc_altctl_begin(&c, 0);
        c.show_sent = 1; c.last_show = 0;
        p = progl(1, 100, 1, 1);
        requests = 0;
        for (t = 0, i = 0; i < 12000; ++i, t += 1000) {
            a = dcc_altctl_step(&c, t, &p);
            if (a == DCC_ALTCTL_RECOVER) { ++requests; dcc_altctl_sent(&c, a, t, 0); dcc_altctl_done(&c, a, 0); }
        }
        CHECK(requests == (int)DCC_ALTCTL_REC_MAX_TRIES && c.rec_requests == DCC_ALTCTL_REC_MAX_TRIES, "at most DCC_ALTCTL_REC_MAX_TRIES requests in an episode");
        CHECK(!c.rec_open && c.rec_abandoned == 1u, "then the episode is given up (counted)");
        p = progl(1, 100, 1, 2);
        CHECK(dcc_altctl_step(&c, 20000000u, &p) == DCC_ALTCTL_RECOVER && c.rec_episodes == 2u, "a new loss opens a new episode afterwards");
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
        CHECK(dcc_altctl_step(&c, t0 + 249u, &p) == DCC_ALTCTL_NONE, "wrap: not yet");
        CHECK(dcc_altctl_step(&c, t0 + 250u, &p) == DCC_ALTCTL_RECOVER, "wrap: second request after 0.25 s");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, t0 + 250u, 0); dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        CHECK(c.rec_due == t0 + 250u + 500u, "wrap: and the third is due 0.5 s later");
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, t0 + 750u, 0); dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, t0 + 1750u, 0); dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
        CHECK(c.rec_due == t0 + 1750u + 2000u, "wrap: the fifth is due 2 s later (a time that lies behind the wrap)");
        p = progl(1, 100, 2, 1);
        CHECK(dcc_altctl_step(&c, t0 + 1500u, &p) == DCC_ALTCTL_NONE && c.rec_wait_last == 1500u, "wrap: wait measured across the wrap");
    }

    /* the tick of the controller: 20 ms until showUI went out, 50 ms while an episode is open or no key frame exists, else 100 ms */
    dcc_altctl_begin(&c, 0);
    CHECK(dcc_altctl_pause_ms(&c, 0) == 20u && dcc_altctl_pause_ms(&c, 5) == 20u, "showUI not sent yet: 20 ms");
    c.show_sent = 1;
    CHECK(dcc_altctl_pause_ms(&c, 0) == 50u, "showUI sent, no key frame yet: 50 ms");
    CHECK(dcc_altctl_pause_ms(&c, 1) == 100u, "a key frame exists, no episode: 100 ms");
    c.rec_open = 1;
    CHECK(dcc_altctl_pause_ms(&c, 1) == 50u, "an episode is open: 50 ms");
    c.rec_open = 0;
    CHECK(dcc_altctl_pause_ms(NULL, 1) == 20u, "no controller: the shortest tick (never used)");
    CHECK(DCC_ALTCTL_TICK_SHOW_MS == 20u && DCC_ALTCTL_TICK_BUSY_MS == 50u && DCC_ALTCTL_TICK_IDLE_MS == 100u, "the three ticks");

    /* a request that is due while another command is in flight is counted once */
    dcc_altctl_begin(&c, 0);
    c.show_sent = 1; c.last_show = 0;
    p = progl(1, 100, 1, 1);
    CHECK(dcc_altctl_step(&c, 1000, &p) == DCC_ALTCTL_RECOVER, "deferral test: first request");
    dcc_altctl_sent(&c, DCC_ALTCTL_RECOVER, 1000, 0);   /* in flight, no completion */
    CHECK(dcc_altctl_step(&c, 1200, &p) == DCC_ALTCTL_NONE && c.rec_deferred == 0u, "not due yet: not counted");
    CHECK(dcc_altctl_step(&c, 1250, &p) == DCC_ALTCTL_NONE && c.rec_deferred == 1u, "due but a command is in flight: counted");
    CHECK(dcc_altctl_step(&c, 1300, &p) == DCC_ALTCTL_NONE && dcc_altctl_step(&c, 1400, &p) == DCC_ALTCTL_NONE && c.rec_deferred == 1u, "waiting on: still counted once for this due time");
    dcc_altctl_done(&c, DCC_ALTCTL_RECOVER, 0);
    CHECK(dcc_altctl_step(&c, 1450, &p) == DCC_ALTCTL_RECOVER, "the completion arrived: the request goes out");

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
