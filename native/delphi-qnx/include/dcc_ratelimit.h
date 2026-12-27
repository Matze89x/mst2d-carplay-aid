#ifndef DCC_RATELIMIT_H
#define DCC_RATELIMIT_H

#include <stdint.h>

/* Rate limiter of the stream receiver (the data port of the second display). The working Delphi system does not read the port as fast as the phone
 * writes: it keeps a budget in kbit/s, clamped to DCC_RATE_MIN_KBPS..DCC_RATE_MAX_KBPS, and waits in 5 ms steps while the budget is used up. The TCP
 * window then fills and the phone slows its encoder (back pressure) instead of the radio having to drop pictures. This is the pure arithmetic of it:
 *   - a bucket of bytes: it fills with budget/8 bytes per millisecond (the time between two calls, at most DCC_RATE_WINDOW_MS, counts), holds at most
 *     DCC_RATE_WINDOW_MS of it (budget/8*250 bytes), and starts full; a read takes what it read out of it (it may go below zero: the next read waits);
 *   - dcc_rate_gate() says 0 (read now) or DCC_RATE_STEP_MS (wait that long, then ask again) - the caller does the delay();
 *   - counted: waits (each time the receiver had to start waiting), waited_ms (time spent waiting), read_kb (what went through the port).
 * Budget file DCC_RATE_BUDGET_FILE: a number in kbit/s switches the limiter on (clamped); "0" or "off" switches it off; no file or no number =
 * DCC_RATE_DEFAULT_KBPS. That was 0 = OFF until the version mapa13. In the car the phone sent up to 1046 KB within one second at 15 pictures per second (18 breaks of the direct way in
 * 21 minutes, at 10 pictures at most 418 KB and no break): more than the way to the cluster takes. Now 6000: far above the mean of the stream (about 2 Mbit/s), a key frame (about
 * 100 KB) still goes through at once (the bucket holds 183 KB), and only a burst is held back. The state file is written either way.
 * Nothing here reads a clock or a file. */

#define DCC_RATE_MIN_KBPS 800u
#define DCC_RATE_MAX_KBPS 12000u
#define DCC_RATE_DEFAULT_KBPS 6000u   /* without a budget file; 0 would be off */
#define DCC_RATE_WINDOW_MS 250u
#define DCC_RATE_STEP_MS 5u
#define DCC_RATE_REFRESH_MS 2000u     /* how often the receiver looks at the budget file and writes the state file */
#define DCC_RATE_BUDGET_FILE "/dev/shmem/mst2-eu-rate.budget"
#define DCC_RATE_STATE_FILE "/dev/shmem/mst2-eu-rate.state"

struct dcc_rate {
    uint32_t budget_kbps;   /* 0 = limiter off */
    uint32_t last_ms;       /* time of the last gate call */
    int32_t tokens;         /* bytes that may still be read; below 1 = wait */
    uint32_t waiting;       /* a wait is open */
    uint32_t wait_start;
    uint32_t begins, waits, waited_ms;
    uint32_t read_kb, read_rem;   /* kilobytes read, and the bytes below the next full kilobyte */
};

static inline uint32_t dcc_rate_clamp(uint32_t kbps)
{
    if (kbps <= DCC_RATE_MIN_KBPS) return DCC_RATE_MIN_KBPS;
    if (kbps >= DCC_RATE_MAX_KBPS) return DCC_RATE_MAX_KBPS;
    return kbps;
}

/* The budget a file with these n bytes asks for: 0 = off, else clamped; empty or unreadable = the default. */
static inline uint32_t dcc_rate_budget_from_text(const char *text, unsigned n)
{
    unsigned i = 0;
    uint32_t value = 0;
    int digits = 0;
    while (i < n && (text[i] == ' ' || text[i] == '\t')) ++i;
    if (i < n && (text[i] == 'o' || text[i] == 'O')) return 0;   /* "off" */
    while (i < n && text[i] >= '0' && text[i] <= '9') {
        if (value < 100000u) value = value * 10u + (uint32_t)(text[i] - '0');
        digits = 1;
        ++i;
    }
    if (!digits) return DCC_RATE_DEFAULT_KBPS;
    if (!value) return 0;
    return dcc_rate_clamp(value);
}

static inline uint32_t dcc_rate_per_ms(uint32_t kbps) { return kbps >> 3; }                              /* bytes per millisecond */
static inline int32_t dcc_rate_capacity(uint32_t kbps) { return (int32_t)(dcc_rate_per_ms(kbps) * DCC_RATE_WINDOW_MS); }

/* A new stream begins: the bucket is full, no wait is open. The counters keep running (they are per process). */
static inline void dcc_rate_begin(struct dcc_rate *r, uint32_t budget_kbps, uint32_t now)
{
    if (!r) return;
    r->budget_kbps = budget_kbps ? dcc_rate_clamp(budget_kbps) : 0u;
    r->last_ms = now;
    r->tokens = dcc_rate_capacity(r->budget_kbps);
    r->waiting = 0;
    ++r->begins;
}

/* A new budget while the stream runs (the file changed). Never refills the bucket beyond its new size. */
static inline void dcc_rate_set_budget(struct dcc_rate *r, uint32_t budget_kbps)
{
    int32_t cap;
    if (!r) return;
    budget_kbps = budget_kbps ? dcc_rate_clamp(budget_kbps) : 0u;
    if (budget_kbps == r->budget_kbps) return;
    if (!r->budget_kbps && budget_kbps) r->tokens = dcc_rate_capacity(budget_kbps);   /* switched on: starts full */
    r->budget_kbps = budget_kbps;
    cap = dcc_rate_capacity(budget_kbps);
    if (r->tokens > cap) r->tokens = cap;
}

/* 0 = read now; DCC_RATE_STEP_MS = wait that long and ask again. now = the monotonic millisecond clock (0 = no clock: no limit). */
static inline uint32_t dcc_rate_gate(struct dcc_rate *r, uint32_t now)
{
    uint32_t elapsed, slice;
    int32_t cap;
    if (!r) return 0;
    if (!r->budget_kbps || !now) {
        if (r->waiting) { r->waited_ms += now - r->wait_start; r->waiting = 0; }
        r->last_ms = now;
        return 0;
    }
    elapsed = now - r->last_ms;
    r->last_ms = now;
    slice = elapsed >= 0x80000000u ? 0u : (elapsed < DCC_RATE_WINDOW_MS ? elapsed : DCC_RATE_WINDOW_MS);   /* a clock that went back adds nothing */
    cap = dcc_rate_capacity(r->budget_kbps);
    r->tokens += (int32_t)(slice * dcc_rate_per_ms(r->budget_kbps));
    if (r->tokens > cap) r->tokens = cap;
    if (r->tokens < 1) {
        if (!r->waiting) { r->waiting = 1; r->wait_start = now; ++r->waits; }
        return DCC_RATE_STEP_MS;
    }
    if (r->waiting) { r->waited_ms += now - r->wait_start; r->waiting = 0; }
    return 0;
}

/* count bytes were read from the port */
static inline void dcc_rate_took(struct dcc_rate *r, uint32_t count)
{
    if (!r) return;
    if (r->budget_kbps) r->tokens -= (int32_t)(count < 0x7fffffffu ? count : 0x7fffffffu);
    r->read_rem += count & 1023u;
    r->read_kb += (count >> 10) + (r->read_rem >> 10);
    r->read_rem &= 1023u;
}

/* the stream ended while the receiver waited: the open wait is counted */
static inline void dcc_rate_end(struct dcc_rate *r, uint32_t now)
{
    if (!r) return;
    if (r->waiting) { r->waited_ms += now - r->wait_start; r->waiting = 0; }
}

#endif
