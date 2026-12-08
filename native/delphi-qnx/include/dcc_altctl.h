#ifndef DCC_ALTCTL_H
#define DCC_ALTCTL_H

#include <stdint.h>

/* The "controller" of the second display (beta.17). Accepting stream 111 in SETUP is not enough for a current iPhone: the receiver also has to
 * ask the phone to draw on that display (the command showUI with the display's uuid and URL, sent over the reverse control channel with
 * AirPlayReceiverSessionSendCommand), and to send a key frame (forceKeyFrame) when the picture stream starts with a delta frame. 1mikew's
 * reference calls this "UI acquisition" and runs a state machine for it; this is the smallest version of it, as a pure function so that the
 * host test can run it through every case with a fake clock:
 *
 *   - showUI is sent when the phone has connected to the stream port, or after DCC_ALTCTL_SHOW_WAIT_MS at the latest (some phones connect only
 *     after the request); if no frame arrives, it is repeated every DCC_ALTCTL_SHOW_RETRY_MS, DCC_ALTCTL_SHOW_MAX times in all;
 *   - forceKeyFrame is sent when frames arrive but no key frame was published yet, every DCC_ALTCTL_KEY_RETRY_MS, DCC_ALTCTL_KEY_MAX times in all;
 *   - only one command is on its way at a time; a completion that never arrives is given up after DCC_ALTCTL_PENDING_MS;
 *   - recovery after a loss (beta.17, DCC_ALTCTL_RECOVER, the same forceKeyFrame command): once the stream has run (a key frame was published),
 *     every episode in which a key frame became necessary (the video part in the NavigationServer lost access units or had to drop them, or this side
 *     dropped one) is answered with a forceKeyFrame at once, and again after 1, 2, 4, 8 s (then every 8 s) until a key frame is published, at most
 *     DCC_ALTCTL_REC_MAX_TRIES times; a new episode starts at the earliest DCC_ALTCTL_REC_GAP_MS after the start of the one before. The picture
 *     stays on the cluster while this goes on; nothing here switches anything off.
 * Nothing here talks to the phone; the caller sends what dcc_altctl_step() returns and reports the result. */

#define DCC_ALTCTL_NONE 0
#define DCC_ALTCTL_SHOW 1
#define DCC_ALTCTL_KEYFRAME 2
#define DCC_ALTCTL_RECOVER 3   /* sent as forceKeyFrame as well; counted apart */

#define DCC_ALTCTL_SHOW_WAIT_MS 2500u
#define DCC_ALTCTL_SHOW_RETRY_MS 3000u
#define DCC_ALTCTL_SHOW_MAX 6u
#define DCC_ALTCTL_KEY_RETRY_MS 2000u
#define DCC_ALTCTL_KEY_MAX 6u
#define DCC_ALTCTL_PENDING_MS 6000u
#define DCC_ALTCTL_REC_GAP_MS 500u            /* least time between the starts of two recovery episodes */
#define DCC_ALTCTL_REC_FIRST_MS 1000u         /* wait after the first request of an episode; doubles: 1, 2, 4, 8 s */
#define DCC_ALTCTL_REC_BACKOFF_MAX_MS 8000u
#define DCC_ALTCTL_REC_MAX_TRIES 12u          /* requests per episode (about 80 s) */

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
};

void dcc_altctl_begin(struct dcc_altctl *c, uint32_t now);

/* What to do now: DCC_ALTCTL_NONE, DCC_ALTCTL_SHOW, DCC_ALTCTL_KEYFRAME or DCC_ALTCTL_RECOVER (the last two are both forceKeyFrame). The caller
 * sends it, then calls dcc_altctl_sent(). Call it often (every 100 ms is fine): it also follows the episodes. */
int dcc_altctl_step(struct dcc_altctl *c, uint32_t now, const struct dcc_altctl_progress *p);

/* The command was handed to AirPlayReceiverSessionSendCommand: result = its return value (0 = queued, completion will follow). */
void dcc_altctl_sent(struct dcc_altctl *c, int action, uint32_t now, int32_t result);

/* The completion arrived (any thread): status 0 = the phone accepted. */
void dcc_altctl_done(struct dcc_altctl *c, int action, int32_t status);

#endif
