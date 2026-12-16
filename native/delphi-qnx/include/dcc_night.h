#ifndef DCC_NIGHT_H
#define DCC_NIGHT_H

#include <stdint.h>

/* Day / night on the second display. The radio's own /info answer carries a top-level boolean nightMode (the radio's day/night state). The phone draws
 * the map of the second display in day or night colours only when it is told for THAT display: the command setNightMode with the display's uuid
 * (params {uuid, displayUUID, nightMode}), sent with AirPlayReceiverSessionSendCommand. The working Delphi system does exactly this; it reads the value,
 * remembers it, writes it back as the plain boolean constant, and sends the command when the session starts and whenever the value changes.
 *
 * This header is the decision logic only (pure, no CoreFoundation, no clock of its own), so that the host test can run it through every case:
 *   - dcc_night_observe(): a /info answer showed the value (0 = day, 1 = night); returns 1 when it differs from the one before (the first one is no change);
 *   - dcc_night_call(): the radio called AirPlayReceiverSessionSetNightMode (beta.25: our hook on that call sees EVERY change of the radio's day/night state at
 *     once, not only the one /info shows at the start of a connection); the same decision as dcc_night_observe(), counted separately;
 *   - dcc_night_begin(): a session of the second display starts: the value is sent again (once the phone is connected), whatever was sent before;
 *   - dcc_night_step(): 1 = send the remembered value now. Never before the first value is known, never while the phone is not connected or another
 *     command is on its way, never a value that was already accepted; a refusal or a failed completion is tried again after DCC_NIGHT_RETRY_MS, at most
 *     DCC_NIGHT_MAX_TRIES times per value (a new value, or a new session, starts the count again);
 *   - dcc_night_sent() / dcc_night_done(): what happened to the command (result of SendCommand; status of the completion).
 * The switch is the RAM file DCC_NIGHT_FILE: no file = on; a file = on unless its first character is '0' (dcc_night_switch()). Off = nothing is read,
 * written back or sent. Nothing here talks to the phone. */

#define DCC_NIGHT_ACTION 4              /* the number the controller thread gives this command (altctl uses 1..3) */
#define DCC_NIGHT_FILE "/dev/shmem/mst2-eu-feat-night"
#define DCC_NIGHT_RETRY_MS 2000u
#define DCC_NIGHT_MAX_TRIES 4u

struct dcc_night {
    uint32_t known;        /* a /info answer showed the value */
    uint32_t value;        /* the latest value seen: 0 day, 1 night */
    uint32_t session;      /* a session has begun */
    uint32_t sent_valid;   /* the value in sent_value was accepted by SendCommand and has not failed */
    uint32_t sent_value;
    uint32_t tries;        /* sends for the current value in this session */
    uint32_t last_try;
    uint32_t gave_up_flag;
    uint32_t seen;         /* /info answers that carried a readable value */
    uint32_t calls;        /* beta.25: calls of AirPlayReceiverSessionSetNightMode that the hook saw */
    uint32_t changes;      /* changes of the value after the first one */
    uint32_t sent, refused, ok, failed, status, gave_up;   /* status = OSStatus of the last completion or refusal */
};

/* the switch: exists = the RAM file exists, first = its first character */
static inline int dcc_night_switch(int exists, char first)
{
    return !exists || first != '0';
}

static inline uint32_t dcc_night_since(uint32_t now, uint32_t then)
{
    return now - then;
}

static inline void dcc_night_init(struct dcc_night *n)
{
    uint32_t *w = (uint32_t *)n;
    unsigned i;
    if (!n) return;
    for (i = 0; i < sizeof(*n) / sizeof(uint32_t); ++i) w[i] = 0;
}

/* the value itself, shared by the two ways it reaches us. Returns 1 when it differs from the one before (the first one is no change). */
static inline int dcc_night_set(struct dcc_night *n, uint32_t value)
{
    int changed = 0;
    value = value ? 1u : 0u;
    if (n->known && n->value != value) {
        ++n->changes;
        n->tries = 0;
        n->gave_up_flag = 0;
        changed = 1;
    }
    n->value = value;
    n->known = 1;
    return changed;
}

static inline int dcc_night_observe(struct dcc_night *n, uint32_t value)
{
    if (!n) return 0;
    ++n->seen;
    return dcc_night_set(n, value);
}

/* The Boolean argument of the call as the register holds it: only the low byte is the Boolean (a caller may leave anything above it). */
static inline uint32_t dcc_night_flag(uint32_t argument)
{
    return (argument & 0xffu) ? 1u : 0u;
}

static inline int dcc_night_call(struct dcc_night *n, uint32_t argument)
{
    if (!n) return 0;
    ++n->calls;
    return dcc_night_set(n, dcc_night_flag(argument));
}

static inline void dcc_night_begin(struct dcc_night *n)
{
    if (!n) return;
    n->session = 1;
    n->sent_valid = 0;
    n->tries = 0;
    n->last_try = 0;
    n->gave_up_flag = 0;
}

/* ready = the caller's conditions: the switch is on, the phone is connected, no other command is in flight */
static inline int dcc_night_step(struct dcc_night *n, uint32_t now, int ready)
{
    if (!n || !ready || !n->session || !n->known) return 0;
    if (n->sent_valid && n->sent_value == n->value) return 0;
    if (n->tries >= DCC_NIGHT_MAX_TRIES) {
        if (!n->gave_up_flag) { n->gave_up_flag = 1; ++n->gave_up; }
        return 0;
    }
    if (n->tries && dcc_night_since(now, n->last_try) < DCC_NIGHT_RETRY_MS) return 0;
    return 1;
}

/* value = the value that was handed to SendCommand; result = its return value (0 = queued, the completion follows) */
static inline void dcc_night_sent(struct dcc_night *n, uint32_t now, uint32_t value, int32_t result)
{
    if (!n) return;
    ++n->tries;
    n->last_try = now;
    n->sent_value = value ? 1u : 0u;
    if (result) { ++n->refused; n->status = (uint32_t)result; n->sent_valid = 0; return; }
    ++n->sent;
    n->sent_valid = 1;
}

/* the completion arrived (any thread): status 0 = the phone accepted */
static inline void dcc_night_done(struct dcc_night *n, int32_t status)
{
    if (!n) return;
    n->status = (uint32_t)status;
    if (status) { ++n->failed; n->sent_valid = 0; }
    else ++n->ok;
}

#endif
