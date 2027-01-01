#ifndef DCC_MEASURE_H
#define DCC_MEASURE_H

#include <stdint.h>
#include "dcc_stage.h"

/* The measurement over time (beta.44). Written only with the debug file (dcc_stage.h); without it nothing of this is read or written.
 * Three kinds of lines go into DCC_MEASURE_FILE (RAM), each kind every two minutes, 40 s apart from the others, so that no two kinds are taken at the
 * same moment and none falsifies another:
 *   cpu       processor time since the line before: the NavigationServer (the factory's work plus the video part of this project), the decoder program,
 *             and the idle time of the two cores (what is left of the whole radio)
 *   pictures  units taken from the phone, pictures decoded, pictures put into the encoder buffer, frames the encoder made of them, the gaps between two
 *             new pictures and the time the decoder worked; beta.50: luma = the mean brightness (0 dark .. 255 light) of one picture put between the lines
 *   delay     time from the unit of the phone taken by the video part to its picture in the encoder buffer (this project's own share; what the factory
 *             encoder, the line and the cluster add is not seen from here)
 * Every line names the time it covers (ms=), because the first line after a pause covers more than two minutes. A value that could not be read is "-".
 * Only numbers and fixed words. The file ends at DCC_MEASURE_LIMIT bytes (about ten hours); it lies in RAM and is gone when the radio is switched off. */
#ifndef DCC_MEASURE_FILE           /* the computer test names its own file */
#define DCC_MEASURE_FILE "/dev/shmem/mst2-eu-measure.log"
#endif
#define DCC_MEASURE_LIMIT 131072
#define DCC_MEASURE_PERIOD_MS 120000u
#define DCC_MEASURE_STEP_MS 40000u
#define DCC_MEASURE_KINDS 3u
enum { DCC_MEASURE_CPU = 0, DCC_MEASURE_PICTURES = 1, DCC_MEASURE_DELAY = 2 };

struct dcc_measure {
    uint32_t started;
    uint32_t next[DCC_MEASURE_KINDS];   /* time the kind is due */
    uint32_t seen[DCC_MEASURE_KINDS];   /* 1 = a starting point was taken */
    uint32_t hold, hold_until;          /* beta.45: 1 = the debug rule is not asked again before hold_until */
};

/* The kind that is due now (at most one per call), or -1. *first = 1: only a starting point is taken, no line is written (the first time, and after a
 * pause of more than one period, when the kinds are spread out again). now = 0 (no clock): never due. */
static inline int dcc_measure_due(struct dcc_measure *m, uint32_t now, int *first)
{
    uint32_t k;
    if (!now) return -1;
    if (!m->started) {
        m->started = 1;
        for (k = 0; k < DCC_MEASURE_KINDS; ++k) { m->next[k] = now + k * DCC_MEASURE_STEP_MS; m->seen[k] = 0; }
    }
    for (k = 0; k < DCC_MEASURE_KINDS; ++k) {
        if ((int32_t)(now - m->next[k]) < 0) continue;
        *first = !m->seen[k];
        m->seen[k] = 1;
        if ((uint32_t)(now - m->next[k]) >= DCC_MEASURE_PERIOD_MS) {      /* a pause: start anew, 40 s apart again */
            *first = 1;
            m->next[k] = now + DCC_MEASURE_PERIOD_MS + k * DCC_MEASURE_STEP_MS;
        } else m->next[k] += DCC_MEASURE_PERIOD_MS;
        return (int)k;
    }
    return -1;
}

/* beta.45: the kind that is due and may be written, or -1. The rule of the debug switch (debug: 1 = write, 0 = not known yet, -1 = off) is not asked on
 * every turn of the worker any more: every question counts in that rule while the answer is open, and a caller without a clock ends the search for the
 * marker file after a fixed number of questions - asked on every turn, that number was reached long before the three minutes of the search were over.
 * Now: while the answer is open it is asked every DCC_MEASURE_ASK_MS (the pace at which the rule looks anyway), once it is "off" every period. As long
 * as the rule does not say yes nothing is taken and the plan begins anew, so the first thing after a yes is a starting point and the three kinds are
 * 40 s apart as before. */
#define DCC_MEASURE_ASK_MS 2000u
static inline int dcc_measure_turn(struct dcc_measure *m, uint32_t now, int *first, int (*debug)(uint32_t))
{
    int kind, state;
    if (!now) return -1;
    if (m->hold && (int32_t)(now - m->hold_until) < 0) return -1;
    kind = dcc_measure_due(m, now, first);
    if (kind < 0) return -1;
    state = debug(now);
    if (state == 1) { m->hold = 0; return kind; }
    m->started = 0;
    m->hold = 1;
    m->hold_until = now + (state ? DCC_MEASURE_PERIOD_MS : DCC_MEASURE_ASK_MS);
    return -1;
}

/* 0.5.1.6: the brightness of the first picture of every phone connection, and of one picture DCC_LUMANOTE_LATER_MS later, as two lines of the event
 * log. A report from a car (wireless adapter) had a black cluster although pictures arrived; the two-minute measurement came too late to say what
 * the phone had drawn. Only with the debug file: debug is asked by the caller when the connection number changes, never in between.
 * Returns 0 = nothing, 1 = drop an old value and ask for the next picture to be measured, 2 = `have` is the first picture's value (+1): write it,
 * 3 = `have` is the later picture's value (+1): write it. have = the value waiting (0 = none), only looked at while a picture is waited for. */
#define DCC_LUMANOTE_LATER_MS 8000u
struct dcc_lumanote { uint32_t conn, stage, at; };
static inline int dcc_lumanote_step(struct dcc_lumanote *n, uint32_t now, uint32_t connections, int debug, uint32_t have)
{
    if (!n) return 0;
    if (connections != n->conn) { n->conn = connections; n->stage = debug ? 1u : 0u; return debug ? 1 : 0; }
    switch (n->stage) {
    case 1u: if (!have) return 0; n->stage = 2u; n->at = now + DCC_LUMANOTE_LATER_MS; return 2;
    case 2u: if ((int32_t)(now - n->at) < 0) return 0; n->stage = 3u; return 1;
    case 3u: if (!have) return 0; n->stage = 0u; return 3;
    default: return 0;
    }
}

/* 0.5.1.2: why a processor time was not read, as bits for the word "why" of the cpu line: 1 the call ClockId was not found, 2 ClockTime was not
 * found, 4 ClockId refused (returned -1), 8 ClockTime refused. id_result and time_result are only looked at as far as the calls before them worked. */
static inline uint32_t dcc_measure_cpu_why(int have_id, int have_time, int id_result, int time_result)
{
    if (!have_id || !have_time) return (have_id ? 0u : 1u) | (have_time ? 0u : 2u);
    if (id_result == -1) return 4u;
    return time_result == -1 ? 8u : 0u;
}

/* "t=<ms> <kind> ms=<covered> name=value ...\n" into out, returns the length. Bit i of known = value i was read; otherwise "-" is written. */
static inline unsigned dcc_measure_line(char *out, unsigned cap, uint32_t now, const char *kind, uint32_t covered,
                                        const char *const *names, const uint32_t *values, unsigned count, uint32_t known)
{
    unsigned n = 0, i;
    if (cap < 48u) return 0;
    n = dcc_stage_text(out, cap, n, "t=");
    n = dcc_stage_number(out, cap, n, now);
    n = dcc_stage_text(out, cap, n, " ");
    n = dcc_stage_text(out, cap, n, kind);
    n = dcc_stage_text(out, cap, n, " ms=");
    n = dcc_stage_number(out, cap, n, covered);
    for (i = 0; i < count; ++i) {
        unsigned len = 0;
        while (names[i][len]) ++len;
        if (n + len + 14u >= cap) break;          /* no room for " name=4294967295" and the line end: the line ends before this value */
        n = dcc_stage_text(out, cap, n, " ");
        n = dcc_stage_text(out, cap, n, names[i]);
        n = dcc_stage_text(out, cap, n, "=");
        if (known & (1u << i)) n = dcc_stage_number(out, cap, n, values[i]);
        else n = dcc_stage_text(out, cap, n, "-");
    }
    out[n++] = '\n';
    return n;
}

/* Appends one line; nothing once the file has reached its limit. */
static inline void dcc_measure_append(const char *line, unsigned n)
{
    int fd;
    off_t end;
    if (!n) return;
    fd = open(DCC_MEASURE_FILE, O_WRONLY | O_CREAT, 0666);
    if (fd < 0) return;
    end = lseek(fd, 0, SEEK_END);
    if (end >= 0 && end < DCC_MEASURE_LIMIT) (void)write(fd, line, n);
    close(fd);
}

/* Nanoseconds to milliseconds without a 64-bit division (the libraries carry none): n * 4295 / 2^32. That is 7.6 millionths too much (a quarter of a
 * second in ten hours); the lines carry differences over two minutes, where it is less than a millisecond. */
static inline uint32_t dcc_measure_ns_ms(uint64_t ns)
{
    return (uint32_t)(((ns >> 16) * 4295u) >> 16);
}

#endif
