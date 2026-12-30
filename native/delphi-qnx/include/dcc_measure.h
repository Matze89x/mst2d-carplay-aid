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
 *             new pictures and the time the decoder worked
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
