#ifndef DCC_STAGE_H
#define DCC_STAGE_H

#include "dcc_qnx.h"

/* Stage counters and events for the diagnosis (beta.15).
 *
 * Why: when a test in the car shows nothing, the logs of beta.14 could not say WHERE the chain stopped (no phone message, no AirPlay setup,
 * no key, no video frame, no isoTX, no block written). Every part now counts what it saw at each step and writes the counters into small
 * RAM files, and appends a few one-time events (first config, first frame, first block, every switch of the map ownership with its reason)
 * to one shared event file. The SD logger copies every mst2-eu-* file, tools/diagnose.cjs reads them on the computer and names the first step
 * that did not happen.
 *
 *   /dev/shmem/mst2-eu-stage-<part>.txt     "# mst2-eu stage v1 <part> t=<ms>" then one name=value per line, rewritten as a whole
 *   /dev/shmem/mst2-eu-stage-events.log     "t=<ms> <part> <text>[ <number>]" per line, append only, stops at DCC_STAGE_EVENT_LIMIT bytes
 *
 * Nothing here carries picture data, positions or names; only counts, sizes and the codec configuration of the stream (profile, level, SPS/PPS
 * bytes). It never blocks, never allocates, and a failing write is ignored. The clock is the radio's monotonic clock (only differences are used);
 * 0 means there is none.
 *
 * Do not call dcc_stage_ms() from inside a hooked open/close/write (dlsym may use them): hooked paths pass the time they already have. */

#define DCC_STAGE_EVENTS "/dev/shmem/mst2-eu-stage-events.log"
#define DCC_STAGE_EVENT_LIMIT 96000   /* 0.5.1.2: was 24000; a drive with nine connections filled that after the fourth one (report of 0.5.0). RAM only, and only with the debug file. */
#define DCC_STAGE_DIR "/dev/shmem/mst2-eu-stage-"

/* The debug switch (beta.35): counter files and events are written only when a marker file is found, so a radio in daily use writes nothing.
 * Marker: a file named mst2-eu-debug (or mst2-eu-debug.txt) in the top folder of the SD card, or /dev/shmem/mst2-eu-debug (RAM, for a test without a
 * card; from beta.51 the HMI bundle leaves the RAM file when it finds the file on the card, so every part comes to the same answer).
 * Each process looks for it from its first counter or event on, at most every two seconds, for DCC_DEBUG_LOOK_MS (the card is mounted some time
 * after the start); found once, it stays on until the process ends; not found in that time, it stays off. Events that happen while the answer is still
 * open are kept in a small buffer and written when the marker is found, so the first events of a start are not lost.
 * Files other parts need to work (rgi.state, carrier.state, rate.state, instructions, ...) are not touched by this switch.
 * On a computer (host tests) the switch is always on; DCC_DEBUG_TEST makes the real rule testable there. */
#define DCC_DEBUG_RAM "/dev/shmem/mst2-eu-debug"
#define DCC_DEBUG_LOOK_MS 180000u
#define DCC_DEBUG_PENDING 3072u

static inline int dcc_debug_marker(void)
{
    static const char *const at[] = { DCC_DEBUG_RAM, "/sdc1/mst2-eu-debug", "/sdc1/mst2-eu-debug.txt", "/sdc2/mst2-eu-debug", "/sdc2/mst2-eu-debug.txt",
        "/sdc0/mst2-eu-debug", "/sdc0/mst2-eu-debug.txt" };
    unsigned i;
    for (i = 0; i < sizeof at / sizeof at[0]; ++i) {
        int fd = open(at[i], O_RDONLY);
        if (fd >= 0) { close(fd); return 1; }
    }
    return 0;
}

/* 1 = write, 0 = not yet known (keep events), -1 = off for this process */
static inline int dcc_debug_state(uint32_t ms)
{
#if (defined(__arm__) && !defined(DCC_DEBUG_ALWAYS)) || defined(DCC_DEBUG_TEST)
    static int state;
    static uint32_t first, looked, calls, blind;
    if (state) return state;
    ++calls;
    if (ms && !first) first = ms;          /* callers without a clock pass 0: they count their own calls instead */
    if (!ms) ++blind;
    /* beta.51: in a program that has a clock only the clock ends the search. Before, every question was counted, so one question without a clock
     * could end the search for good long before the three minutes were over (and before the card was mounted). Questions without a clock look
     * at every 16th of their own, at most 1440 of them (a bounded number of open() calls); a program that never has a clock gives up there. */
    if (calls == 1u || (ms ? (uint32_t)(ms - looked) >= 2000u || (first && (uint32_t)(ms - first) >= DCC_DEBUG_LOOK_MS)
                           : (blind & 15u) == 1u && (!first || blind <= 1440u))) {
        if (ms) looked = ms;
        if (dcc_debug_marker()) return state = 1;
        if (ms && first ? (uint32_t)(ms - first) >= DCC_DEBUG_LOOK_MS : !first && blind > 1440u) return state = -1;
    }
    return 0;
#else
    (void)ms;
    return 1;
#endif
}

/* For the small logs beside the counters (rgi.log, rgi.trace, the factory capture, ap.log, colour.log): 1 = write. Without a clock on purpose, so it can
 * be asked from inside hooked calls; a line that comes before the marker is found is not kept. */
static inline int dcc_debug_on(void) { return dcc_debug_state(0) == 1; }

struct dcc_stage_item {
    const char *name;
    uint32_t value;
};

typedef int (*dcc_stage_clock_fn)(int, void *);

/* Milliseconds of a CLOCK_MONOTONIC reading. The layout of struct timespec is detected instead of assumed: the buffer is pre-filled and a
 * 32-bit {sec, nsec} leaves the upper words untouched. */
static inline uint32_t dcc_stage_clock_ms(dcc_stage_clock_fn clock)
{
    uint32_t w[4];
    if (!clock) return 0;
    w[0] = w[1] = w[2] = w[3] = 0xa5a5a5a5u;
    if (clock(2, w) != 0) return 0;   /* CLOCK_MONOTONIC on QNX 6.5 */
    if (w[2] == 0xa5a5a5a5u && w[3] == 0xa5a5a5a5u) return w[0] * 1000u + (uint32_t)(((uint64_t)w[1] * 4295u) >> 32);
    return w[0] * 1000u + (uint32_t)(((uint64_t)w[2] * 4295u) >> 32);
}

static inline uint32_t dcc_stage_ms(void)
{
    static dcc_stage_clock_fn clock;
    if (!clock) clock = (dcc_stage_clock_fn)dlsym(RTLD_DEFAULT, "clock_gettime");
    return dcc_stage_clock_ms(clock);
}

/* digits of v at out, returns their number (no terminator) */
static inline unsigned dcc_stage_u32(char *out, uint32_t v)
{
    char tmp[10];
    unsigned n = 0, i;
    if (!v) { out[0] = '0'; return 1; }
    while (v && n < sizeof(tmp)) { tmp[n++] = (char)('0' + v % 10u); v /= 10u; }
    for (i = 0; i < n; ++i) out[i] = tmp[n - 1u - i];
    return n;
}

static inline unsigned dcc_stage_text(char *out, unsigned cap, unsigned at, const char *text)
{
    while (text && *text && at + 1u < cap) out[at++] = *text++;
    return at;
}

static inline unsigned dcc_stage_number(char *out, unsigned cap, unsigned at, uint32_t v)
{
    if (at + 12u >= cap) return at;
    return at + dcc_stage_u32(out + at, v);
}

/* Writes a counter file at an explicit path: the first line names the part and the time of this write, then one name=value per line. The file
 * is rewritten as a whole (truncated first), so a reader never sees a mix of two writes longer than one write() call. */
static inline void dcc_stage_write_to(const char *file, const char *part, uint32_t ms, const struct dcc_stage_item *items, unsigned count)
{
    char text[8192];   /* beta.25: the airplay file has about 215 counters (about 5 KB with small values, 6.4 KB with all of them at 10 digits): 6144 could cut the newest ones */
    unsigned n = 0, i;
    int fd;
    n = dcc_stage_text(text, sizeof(text), 0, "# mst2-eu stage v1 ");
    n = dcc_stage_text(text, sizeof(text), n, part);
    n = dcc_stage_text(text, sizeof(text), n, " t=");
    n = dcc_stage_number(text, sizeof(text), n, ms);
    text[n++] = '\n';
    for (i = 0; i < count; ++i) {
        n = dcc_stage_text(text, sizeof(text), n, items[i].name);
        if (n + 14u >= sizeof(text)) break;
        text[n++] = '=';
        n = dcc_stage_number(text, sizeof(text), n, items[i].value);
        text[n++] = '\n';
    }
    fd = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return;
    (void)write(fd, text, n);
    close(fd);
}

/* Rewrites the counter file of one part (/dev/shmem/mst2-eu-stage-<part>.txt). */
static inline void dcc_stage_write(const char *part, uint32_t ms, const struct dcc_stage_item *items, unsigned count)
{
    char path[64];
    unsigned n;
    if (dcc_debug_state(ms) != 1) return;
    n = dcc_stage_text(path, sizeof(path), 0, DCC_STAGE_DIR);
    n = dcc_stage_text(path, sizeof(path), n, part);
    n = dcc_stage_text(path, sizeof(path), n, ".txt");
    path[n] = 0;
    dcc_stage_write_to(path, part, ms, items, count);
}

/* Appends one event line. have_number = 0: only the text. Stops (silently) once the file has DCC_STAGE_EVENT_LIMIT bytes, so the early
 * events, which are the interesting ones, are never overwritten. */
static inline void dcc_stage_event(const char *part, uint32_t ms, const char *text, int have_number, uint32_t number)
{
    char line[256];
    unsigned n;
    int fd;
    off_t end;
    n = dcc_stage_text(line, sizeof(line), 0, "t=");
    n = dcc_stage_number(line, sizeof(line), n, ms);
    line[n++] = ' ';
    n = dcc_stage_text(line, sizeof(line), n, part);
    line[n++] = ' ';
    n = dcc_stage_text(line, sizeof(line), n, text);
    if (have_number) { line[n++] = ' '; n = dcc_stage_number(line, sizeof(line), n, number); }
    line[n++] = '\n';
    {
        static char pending[DCC_DEBUG_PENDING];
        static unsigned held;
        int debug = dcc_debug_state(ms);
        if (debug < 0) { held = 0; return; }
        if (!debug) {          /* not known yet: kept for the moment the marker is found */
            unsigned i;
            if (held + n <= sizeof(pending)) { for (i = 0; i < n; ++i) pending[held + i] = line[i]; held += n; }
            return;
        }
        fd = open(DCC_STAGE_EVENTS, O_WRONLY | O_CREAT, 0666);
        if (fd < 0) return;
        end = lseek(fd, 0, SEEK_END);
        if (end >= 0 && end < DCC_STAGE_EVENT_LIMIT) {
            if (held) (void)write(fd, pending, held);
            (void)write(fd, line, n);
        }
        held = 0;
        close(fd);
    }
}

/* Appends "<text> <hex of up to max bytes of data>" (configuration bytes of a stream: SPS/PPS, a PAT/PMT packet). */
static inline void dcc_stage_event_hex(const char *part, uint32_t ms, const char *text, const uint8_t *data, unsigned length, unsigned max)
{
    static const char digits[] = "0123456789abcdef";
    char line[512];
    unsigned n, i;
    int fd;
    off_t end;
    if (!data) return;
    if (length > max) length = max;
    if (length > 200u) length = 200u;
    n = dcc_stage_text(line, sizeof(line), 0, "t=");
    n = dcc_stage_number(line, sizeof(line), n, ms);
    line[n++] = ' ';
    n = dcc_stage_text(line, sizeof(line), n, part);
    line[n++] = ' ';
    n = dcc_stage_text(line, sizeof(line), n, text);
    line[n++] = ' ';
    n = dcc_stage_text(line, sizeof(line), n, "n=");
    n = dcc_stage_number(line, sizeof(line), n, length);
    n = dcc_stage_text(line, sizeof(line), n, " hex=");
    for (i = 0; i < length && n + 3u < sizeof(line); ++i) { line[n++] = digits[data[i] >> 4]; line[n++] = digits[data[i] & 15u]; }
    line[n++] = '\n';
    if (dcc_debug_state(ms) != 1) return;
    fd = open(DCC_STAGE_EVENTS, O_WRONLY | O_CREAT, 0666);
    if (fd < 0) return;
    end = lseek(fd, 0, SEEK_END);
    if (end >= 0 && end < DCC_STAGE_EVENT_LIMIT) (void)write(fd, line, n);
    close(fd);
}

#endif
