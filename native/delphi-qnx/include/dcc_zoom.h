#ifndef DCC_ZOOM_H
#define DCC_ZOOM_H

#include <stdint.h>

/* AID2 build: the zoom keys of the steering wheel for the phone's map. The cluster asks the radio for a map scale step; the HMI part (WheelZoom.java) counts the
 * steps and writes both counts into a RAM file, always 18 bytes: eight digits "in", a blank, eight digits "out", a line feed. The controller thread of the
 * CarPlay part looks at the file on every turn and sends one changeMapZoomLevel (zoomDirection 0 = in, 1 = out) per step for the second display.
 * This header is the pure part: reading the file, what is still to be sent, the pace. The first look of a session only takes the counts over: keys pressed
 * before the phone was there are not sent afterwards. Smaller counts than before mean that the HMI has started again: taken over as well. */
#define DCC_ZOOM_FILE "/dev/shmem/mst2-eu-zoom"
#define DCC_ZOOM_SWITCH "/dev/shmem/mst2-eu-feat-zoom"    /* first character: n (or no file) = normal, u = the keys the other way round, x or 0 = off */
#define DCC_ZOOM_ACTION 6            /* the number the controller thread gives this command */
#define DCC_ZOOM_FILE_BYTES 18u
#define DCC_ZOOM_GAP_MS 100u
#define DCC_ZOOM_MAX_PENDING 8

struct dcc_zoom {
    uint32_t valid, in, out;         /* counts already seen */
    int32_t pending;                 /* steps still to be sent: above 0 = in, below 0 = out */
    uint32_t last_sent;
    uint32_t steps_seen, sent, refused, ok, failed, status, given_up;
};

static inline int dcc_zoom_parse(const char *t, unsigned n, uint32_t *in, uint32_t *out)
{
    uint32_t v[2] = { 0, 0 };
    unsigned i;
    if (n != DCC_ZOOM_FILE_BYTES || t[8] != ' ' || t[17] != '\n') return 0;
    for (i = 0; i < 17u; ++i) {
        if (i == 8u) continue;
        if (t[i] < '0' || t[i] > '9') return 0;
        v[i > 8u] = v[i > 8u] * 10u + (uint32_t)(t[i] - '0');
    }
    *in = v[0]; *out = v[1];
    return 1;
}

/* A new session: nothing is owed, the next look takes the counts over. */
static inline void dcc_zoom_begin(struct dcc_zoom *z) { z->valid = 0; z->pending = 0; z->last_sent = 0; }

static inline void dcc_zoom_observe(struct dcc_zoom *z, uint32_t in, uint32_t out)
{
    uint32_t a, b;
    int32_t d;
    if (!z->valid || in < z->in || out < z->out) { z->valid = 1; z->in = in; z->out = out; return; }
    a = in - z->in; b = out - z->out;
    if (!a && !b) return;
    z->in = in; z->out = out;
    z->steps_seen += a + b;
    if (a > 100u) a = 100u;
    if (b > 100u) b = 100u;
    d = (int32_t)a - (int32_t)b;
    if ((d > 0 && z->pending < 0) || (d < 0 && z->pending > 0)) z->pending = 0;    /* the driver turned round: what is still owed the other way is dropped */
    z->pending += d;
    if (z->pending > DCC_ZOOM_MAX_PENDING) { z->given_up += (uint32_t)(z->pending - DCC_ZOOM_MAX_PENDING); z->pending = DCC_ZOOM_MAX_PENDING; }
    if (z->pending < -DCC_ZOOM_MAX_PENDING) { z->given_up += (uint32_t)(-DCC_ZOOM_MAX_PENDING - z->pending); z->pending = -DCC_ZOOM_MAX_PENDING; }
}

/* 0 = nothing to send now, 1 = one step in, -1 = one step out */
static inline int dcc_zoom_step(const struct dcc_zoom *z, uint32_t now, int ready)
{
    if (!ready || !z->pending) return 0;
    if (z->last_sent && now - z->last_sent < DCC_ZOOM_GAP_MS) return 0;
    return z->pending > 0 ? 1 : -1;
}

/* The step was handed to the SDK (result 0) or refused; either way it is not owed any more. */
static inline void dcc_zoom_sent(struct dcc_zoom *z, uint32_t now, int32_t result)
{
    if (z->pending) z->pending += z->pending > 0 ? -1 : 1;
    z->last_sent = now ? now : 1u;
    if (result) { ++z->refused; z->status = (uint32_t)result; } else ++z->sent;
}

static inline void dcc_zoom_done(struct dcc_zoom *z, int32_t status)
{
    z->status = (uint32_t)status;
    if (status) ++z->failed; else ++z->ok;
}

/* zoomDirection for a step (1 in, -1 out) */
static inline uint32_t dcc_zoom_direction(int step, char mode)
{
    uint32_t out = step < 0 ? 1u : 0u;
    return mode == 'u' ? 1u - out : out;
}

#endif
