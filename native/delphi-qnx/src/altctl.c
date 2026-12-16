#include "dcc_altctl.h"

void dcc_altctl_begin(struct dcc_altctl *c, uint32_t now)
{
    uint32_t *w = (uint32_t *)c;
    unsigned i;
    if (!c) return;
    for (i = 0; i < sizeof(*c) / sizeof(uint32_t); ++i) w[i] = 0;
    c->t0 = now;
}

/* unsigned difference that survives the wrap of the 32-bit millisecond clock */
static uint32_t since(uint32_t now, uint32_t then)
{
    return now - then;
}

/* true when now is at or after t (wrap-safe for the 32-bit millisecond clock) */
static int reached(uint32_t now, uint32_t t)
{
    return since(now, t) < 0x80000000u;
}

/* Follows the episodes of recovery: closes the open one when a key frame was published, notices new losses, opens an episode when the gap between
 * episodes allows. Only state changes here; what to send is decided in dcc_altctl_step(). */
static void recovery_track(struct dcc_altctl *c, uint32_t now, const struct dcc_altctl_progress *p)
{
    if (c->rec_open && p->key_frames != c->rec_key_base) {
        uint32_t wait = since(now, c->rec_start);
        c->rec_open = 0;
        ++c->rec_resolved;
        c->rec_wait_last = wait;
        if (wait > c->rec_wait_max) c->rec_wait_max = wait;
    }
    if (p->loss_events != c->rec_seen) { c->rec_seen = p->loss_events; c->rec_wanted = 1; }
    if (c->rec_wanted && (c->rec_open || !p->key_frames)) c->rec_wanted = 0;   /* the open episode covers it; before the first key frame the start logic does */
    /* before the first key frame the start logic is in charge */
    if (c->rec_wanted && !c->rec_open && p->key_frames && (!c->rec_ever || since(now, c->rec_last_start) >= DCC_ALTCTL_REC_GAP_MS)) {
        c->rec_wanted = 0;
        c->rec_open = 1;
        c->rec_ever = 1;
        c->rec_key_base = p->key_frames;
        c->rec_tries = 0;
        c->rec_due = now;
        c->rec_start = now;
        c->rec_last_start = now;
        ++c->rec_episodes;
    }
}

int dcc_altctl_step(struct dcc_altctl *c, uint32_t now, const struct dcc_altctl_progress *p)
{
    if (!c || !p) return DCC_ALTCTL_NONE;
    recovery_track(c, now, p);
    if (c->pending) {
        if (since(now, c->last_sent) < DCC_ALTCTL_PENDING_MS) {
            /* a recovery request is due but another command is still in flight: counted once per due time (the diagnosis shows how often it had to wait) */
            if (c->rec_open && c->rec_tries < DCC_ALTCTL_REC_MAX_TRIES && reached(now, c->rec_due) && c->rec_deferred_for != c->rec_due) {
                c->rec_deferred_for = c->rec_due;
                ++c->rec_deferred;
            }
            return DCC_ALTCTL_NONE;
        }
        c->pending = 0;   /* the completion never came: go on */
    }
    if (!c->show_sent) {
        if (p->connected || since(now, c->t0) >= DCC_ALTCTL_SHOW_WAIT_MS) return DCC_ALTCTL_SHOW;
        return DCC_ALTCTL_NONE;
    }
    if (p->frames && !p->key_frames && c->key_sent < DCC_ALTCTL_KEY_MAX &&
        (!c->key_sent || since(now, c->last_key) >= DCC_ALTCTL_KEY_RETRY_MS))
        return DCC_ALTCTL_KEYFRAME;
    if (c->rec_open) {
        if (c->rec_tries >= DCC_ALTCTL_REC_MAX_TRIES) {
            if (reached(now, c->rec_due)) { c->rec_open = 0; ++c->rec_abandoned; }   /* the phone does not answer: this episode is given up */
        } else if (reached(now, c->rec_due)) {
            return DCC_ALTCTL_RECOVER;
        }
    }
    if (!p->frames && c->show_last_failed && c->show_sent < DCC_ALTCTL_SHOW_MAX && since(now, c->last_show) >= DCC_ALTCTL_SHOW_RETRY_MS)
        return DCC_ALTCTL_SHOW;   /* beta.26: a repeat only after an error, at most DCC_ALTCTL_SHOW_MAX in all */
    return DCC_ALTCTL_NONE;
}

void dcc_altctl_sent(struct dcc_altctl *c, int action, uint32_t now, int32_t result)
{
    if (!c) return;
    c->last_sent = now;
    if (action == DCC_ALTCTL_SHOW) {
        ++c->show_sent;
        c->last_show = now;
        if (result) { ++c->show_refused; c->show_status = (uint32_t)result; c->show_last_failed = 1; return; }
    } else if (action == DCC_ALTCTL_KEYFRAME) {
        ++c->key_sent;
        c->last_key = now;
        if (result) { ++c->key_refused; c->key_status = (uint32_t)result; return; }
    } else if (action == DCC_ALTCTL_RECOVER) {
        uint32_t backoff = dcc_altctl_rec_wait_ms(c->rec_tries);   /* 0.25, 0.5, 1, 2, 4, 8 s, then 8 s */
        ++c->rec_requests;
        ++c->rec_tries;
        c->rec_due = now + backoff;
        if (result) { ++c->rec_refused; c->rec_status = (uint32_t)result; return; }
    } else {
        return;
    }
    c->pending = (uint32_t)action;
}

void dcc_altctl_done(struct dcc_altctl *c, int action, int32_t status)
{
    if (!c) return;
    if (action == DCC_ALTCTL_SHOW) {
        c->show_status = (uint32_t)status;
        c->show_last_failed = status ? 1u : 0u;
        if (status) ++c->show_failed; else ++c->show_ok;
    } else if (action == DCC_ALTCTL_KEYFRAME) {
        c->key_status = (uint32_t)status;
        if (status) ++c->key_failed; else ++c->key_ok;
    } else if (action == DCC_ALTCTL_RECOVER) {
        c->rec_status = (uint32_t)status;
        if (status) ++c->rec_failed; else ++c->rec_ok;
    } else {
        return;
    }
    if (c->pending == (uint32_t)action) c->pending = 0;
}
