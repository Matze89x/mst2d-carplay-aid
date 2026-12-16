#ifndef DCC_ALTCTL_H
#define DCC_ALTCTL_H

#include <stdint.h>

/* The "controller" of the second display (beta.17). Accepting stream 111 in SETUP is not enough for a current iPhone: the receiver also has to
 * ask the phone to draw on that display (the command showUI with the display's uuid and URL, sent over the reverse control channel with
 * AirPlayReceiverSessionSendCommand), and to send a key frame (forceKeyFrame) when the picture stream starts with a delta frame. 1mikew's
 * reference calls this "UI acquisition" and runs a state machine for it; this is the smallest version of it, as a pure function so that the
 * host test can run it through every case with a fake clock:
 *
 *   - showUI (requestUI) is sent ONCE. Since beta.26 the receiver thread sends it directly after accept() on the stream port (airplay_hook.c), like the stock
 *     code does; this controller sends it only when that did not happen: after DCC_ALTCTL_SHOW_WAIT_MS at the latest (some phones connect only after the
 *     request). It is repeated only when the one before reported an error (SendCommand refused it, or the completion came with a status other than 0), and no
 *     frame has arrived: every DCC_ALTCTL_SHOW_RETRY_MS, DCC_ALTCTL_SHOW_MAX times in all (the first one and at most two repeats). Until beta.25 it was repeated
 *     every 3 s up to 6 times whenever no frame had arrived yet;
 *   - forceKeyFrame is sent when frames arrive but no key frame was published yet, every DCC_ALTCTL_KEY_RETRY_MS, DCC_ALTCTL_KEY_MAX times in all;
 *   - only one command is on its way at a time; a completion that never arrives is given up after DCC_ALTCTL_PENDING_MS;
 *   - recovery after a loss (beta.17, DCC_ALTCTL_RECOVER, the same forceKeyFrame command): once the stream has run (a key frame was published),
 *     every episode in which a key frame became necessary (the video part in the NavigationServer lost access units or had to drop them, or this side
 *     dropped one) is answered with a forceKeyFrame at once, and again after 0.25, 0.5, 1, 2, 4, 8 s (then every 8 s; the steps of the working Delphi
 *     system: 0, 5, 10, 20, 40, 80, 160 units of 50 ms) until a key frame is published. Since beta.25 there is no
 *     practical upper limit (the working Delphi system has none: every 8 s while the trigger stands); DCC_ALTCTL_REC_MAX_TRIES is only a safety bound that
 *     keeps the counters finite (about 2 hours at 8 s). A new episode starts at the earliest DCC_ALTCTL_REC_GAP_MS after the start of the one before. The
 *     picture stays on the cluster while this goes on; nothing here switches anything off.
 *   - the tick of the controller (dcc_altctl_pause_ms): 20 ms until showUI has been sent, 50 ms (the tick of the working Delphi system) while an episode is
 *     open or no key frame is there yet, else 100 ms.
 * Nothing here talks to the phone; the caller sends what dcc_altctl_step() returns and reports the result. */

#define DCC_ALTCTL_NONE 0
#define DCC_ALTCTL_SHOW 1
#define DCC_ALTCTL_KEYFRAME 2
#define DCC_ALTCTL_RECOVER 3   /* sent as forceKeyFrame as well; counted apart */

#define DCC_ALTCTL_SHOW_WAIT_MS 2500u
#define DCC_ALTCTL_SHOW_RETRY_MS 3000u
#define DCC_ALTCTL_SHOW_MAX 3u   /* the first requestUI and at most two repeats, and only after an error (was 6 repeats-on-silence until beta.25) */
#define DCC_ALTCTL_KEY_RETRY_MS 2000u
#define DCC_ALTCTL_KEY_MAX 6u
#define DCC_ALTCTL_PENDING_MS 6000u
#define DCC_ALTCTL_REC_GAP_MS 500u            /* least time between the starts of two recovery episodes */
#define DCC_ALTCTL_REC_UNIT_MS 50u            /* the unit of the repeat steps */
#define DCC_ALTCTL_REC_STEPS 6u               /* steps below; the last one repeats */
#define DCC_ALTCTL_REC_MAX_TRIES 1000u        /* requests per episode: a safety bound only (about 2 hours at the 8 s step), no longer the 12 of beta.17..26 */
#define DCC_ALTCTL_TICK_SHOW_MS 20u           /* pause of the controller until showUI has been sent */
#define DCC_ALTCTL_TICK_BUSY_MS 50u           /* ... while a recovery episode is open or no key frame has been published yet */
#define DCC_ALTCTL_TICK_IDLE_MS 100u          /* ... otherwise */

/* Wait after request number `tries` (0 = the first one of an episode) of an episode, in units of DCC_ALTCTL_REC_UNIT_MS: 5, 10, 20, 40, 80, 160 =
 * 0.25, 0.5, 1, 2, 4, 8 s, then 8 s again. (The first request itself goes out at once: the "0" of the series 0, 5, 10, 20, 40, 80, 160.) */
static inline uint32_t dcc_altctl_rec_wait_ms(uint32_t tries)
{
    static const uint8_t units[DCC_ALTCTL_REC_STEPS] = { 5, 10, 20, 40, 80, 160 };
    return (uint32_t)units[tries < DCC_ALTCTL_REC_STEPS ? tries : DCC_ALTCTL_REC_STEPS - 1u] * DCC_ALTCTL_REC_UNIT_MS;
}

struct dcc_altctl_progress {
    uint32_t connected;    /* the phone has connected to the stream port (0/1) */
    uint32_t frames;       /* video frames seen so far */
    uint32_t key_frames;   /* key frames published so far */
    uint32_t loss_events;  /* episodes so far in which a key frame became necessary (counted by the video part and by this side; only ever goes up) */
};

struct dcc_altctl {
    uint32_t t0;                         /* time of the SETUP that accepted the stream */
    uint32_t show_sent, show_ok, show_failed, show_refused, show_status;   /* status = the phone's/SDK's OSStatus of the last completion */
    uint32_t key_sent, key_ok, key_failed, key_refused, key_status;
    uint32_t last_show, last_key, last_sent;
    uint32_t show_last_failed;           /* beta.26: the latest showUI was refused or came back with a status other than 0 (a repeat is allowed only then) */
    uint32_t pending;                    /* DCC_ALTCTL_* in flight, 0 = nothing */
    /* recovery (beta.17); all words are uint32_t: dcc_altctl_begin() clears the structure word by word */
    uint32_t rec_seen;                   /* loss_events already taken into account */
    uint32_t rec_open;                   /* an episode is open */
    uint32_t rec_wanted;                 /* a loss is known and no episode has been opened for it yet (the gap between episodes is not over) */
    uint32_t rec_ever;                   /* an episode was started once: rec_last_start is valid */
    uint32_t rec_key_base;               /* key frames published when the episode started: it ends when the number changes */
    uint32_t rec_tries;                  /* requests sent in the open episode */
    uint32_t rec_due;                    /* time of the next request of the open episode */
    uint32_t rec_start, rec_last_start;
    uint32_t rec_episodes, rec_requests, rec_refused, rec_ok, rec_failed, rec_resolved, rec_abandoned;
    uint32_t rec_status;                 /* OSStatus of the last completion or refusal */
    uint32_t rec_wait_last, rec_wait_max;   /* ms from the start of an episode to the key frame that ended it */
    uint32_t rec_deferred, rec_deferred_for;   /* beta.25: due requests that had to wait because another command was in flight (counted once per due time) */
};

/* How long the controller thread sleeps before it looks again: DCC_ALTCTL_TICK_SHOW_MS while showUI has not been sent, DCC_ALTCTL_TICK_BUSY_MS while an
 * episode is open or no key frame was published yet (key_frames = key frames published since the session began), else DCC_ALTCTL_TICK_IDLE_MS. */
static inline uint32_t dcc_altctl_pause_ms(const struct dcc_altctl *c, uint32_t key_frames)
{
    if (!c || !c->show_sent) return DCC_ALTCTL_TICK_SHOW_MS;
    if (c->rec_open || !key_frames) return DCC_ALTCTL_TICK_BUSY_MS;
    return DCC_ALTCTL_TICK_IDLE_MS;
}

void dcc_altctl_begin(struct dcc_altctl *c, uint32_t now);

/* What to do now: DCC_ALTCTL_NONE, DCC_ALTCTL_SHOW, DCC_ALTCTL_KEYFRAME or DCC_ALTCTL_RECOVER (the last two are both forceKeyFrame). The caller
 * sends it, then calls dcc_altctl_sent(). Call it often (every 100 ms is fine): it also follows the episodes. */
int dcc_altctl_step(struct dcc_altctl *c, uint32_t now, const struct dcc_altctl_progress *p);

/* The command was handed to AirPlayReceiverSessionSendCommand: result = its return value (0 = queued, completion will follow). */
void dcc_altctl_sent(struct dcc_altctl *c, int action, uint32_t now, int32_t result);

/* The completion arrived (any thread): status 0 = the phone accepted. */
void dcc_altctl_done(struct dcc_altctl *c, int action, int32_t status);

#endif
