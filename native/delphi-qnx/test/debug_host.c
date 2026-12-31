/* Host test (hosted libc, no radio): the debug switch of include/dcc_stage.h. Counter files and events are written only when the marker file is found;
 * events from the time before the answer is known are kept and written then; without a marker in the first three minutes nothing is written at all.
 * Run without an argument for "the marker comes", with one for "no marker", with two for "the marker comes late while the measurement runs" (beta.45),
 * with three to six for the questions without a clock (beta.51). Any other number fails. */
#include "../include/dcc_qnx.h"
extern int puts(const char *);
static int marker, opens, stage_writes;
static char events[4096];
static unsigned events_n;
static int same(const char *a, const char *b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
static int fk_open(const char *path, int flags, ...)
{
    ++opens;
    if (same(path, "/sdc2/mst2-eu-debug.txt")) return marker ? 7 : -1;
    if (same(path, "/dev/shmem/mst2-eu-stage-events.log")) return 8;
    if (same(path, "/dev/shmem/mst2-eu-stage-test.txt")) return (flags & O_CREAT) ? 9 : -1;
    return -1;
}
static int fk_close(int fd) { (void)fd; return 0; }
static off_t fk_lseek(int fd, off_t at, int whence) { (void)fd; (void)at; (void)whence; return (off_t)events_n; }
static ssize_t fk_write(int fd, const void *data, size_t n)
{
    size_t i;
    if (fd == 9) { ++stage_writes; return (ssize_t)n; }
    for (i = 0; i < n && events_n < sizeof events - 1u; ++i) events[events_n++] = ((const char *)data)[i];
    return (ssize_t)n;
}
#define open fk_open
#define close fk_close
#define lseek fk_lseek
#define write fk_write
#define DCC_DEBUG_TEST
#include "../include/dcc_stage.h"
#include "../include/dcc_measure.h"
static unsigned asked;
static int rule(uint32_t ms) { ++asked; return dcc_debug_state(ms); }

static int failures;
static void check(int ok, const char *text) { if (!ok) { ++failures; puts(text); } }
static int has(const char *text)
{
    unsigned i, k;
    for (i = 0; i < events_n; ++i) { for (k = 0; text[k] && i + k < events_n && events[i + k] == text[k]; ++k) {} if (!text[k]) return 1; }
    return 0;
}

int main(int argc, char **argv)
{
    struct dcc_stage_item item = { "n", 1 };
    (void)argv;
    if (argc == 1) {
        dcc_stage_event("test", 1000u, "first", 0, 0);
        dcc_stage_write("test", 1100u, &item, 1);
        check(events_n == 0 && stage_writes == 0, "FAIL: written before the marker was found");
        marker = 1;
        dcc_stage_event("test", 1500u, "second", 0, 0);
        check(events_n == 0, "FAIL: looked again within two seconds");
        dcc_stage_event("test", 3100u, "third", 1, 5u);
        check(has("t=1000 test first\nt=1500 test second\nt=3100 test third 5\n"), "FAIL: the kept events were not written in order");
        dcc_stage_write("test", 3200u, &item, 1);
        check(stage_writes == 1, "FAIL: counter file not written after the marker");
        marker = 0; opens = 0;
        dcc_stage_event("test", 9000u, "later", 0, 0);
        check(has("t=9000 test later\n") && opens == 1, "FAIL: found once must stay on without looking again");
        check(dcc_debug_on(), "FAIL: the small logs do not follow");
    } else if (argc == 3) {
        /* The worker turns every 20 ms and asks the measurement; a part without a clock asks three times a second; the card with the marker file is there
         * after 100 s, inside the three minutes of the search. The marker must be found within the next two seconds, the rule may be asked every two
         * seconds only (not on every turn), the first thing after the marker is a starting point, never a line, and the kinds stay 40 s apart. */
        struct dcc_measure plan = { 0, { 0 }, { 0 }, 0, 0 };
        uint32_t now, found_at = 0, last_at = 0;
        int first = 0, kind, starts = 0, lines_before_start = 0, close = 0, seen[DCC_MEASURE_KINDS] = { 0, 0, 0 };
        for (now = 1000u; now < 400000u; now += 20u) {
            if (now >= 100000u) marker = 1;
            kind = dcc_measure_turn(&plan, now, &first, rule);
            if (kind >= 0) {
                if (!found_at) found_at = now;
                else if (now - last_at < 39000u) ++close;
                last_at = now;
                if (first) { ++starts; seen[kind] = 1; } else if (!seen[kind]) ++lines_before_start;
            }
            if (now % 320u == 0u) (void)dcc_debug_on();
        }
        check(found_at >= 100000u && found_at < 100000u + 2100u, "FAIL: marker that comes after 100 s not found by the measurement within two seconds");
        check(asked <= 100u, "FAIL: the debug rule was asked more often than every two seconds");
        check(starts == DCC_MEASURE_KINDS && lines_before_start == 0, "FAIL: a line without a starting point after the marker came");
        check(close == 0, "FAIL: two kinds less than 40 s apart after the marker came");
        check(dcc_debug_on(), "FAIL: the small logs do not follow the late marker");
    } else if (argc == 4) {
        /* beta.51: a program WITH a clock asks often (2000 questions in 4 s), then a part without a clock asks: that question must not end the search,
         * the three minutes are not over. The card comes later and is still found. */
        uint32_t now;
        unsigned i;
        for (now = 1000u; now < 5000u; now += 2u) (void)dcc_debug_state(now);
        check(dcc_debug_state(0) == 0, "FAIL: a question without a clock ended the search after 4 s in a program that has a clock");
        for (i = 0; i < 200u; ++i) (void)dcc_debug_state(0);
        check(dcc_debug_state(5000u) == 0, "FAIL: the search ended before the three minutes although the program has a clock");
        marker = 1;
        for (i = 0; i < 16u; ++i) (void)dcc_debug_state(0);
        check(dcc_debug_on(), "FAIL: the marker that came later was not found by the questions without a clock");
    } else if (argc == 5) {
        /* a program without any clock: its own questions are the measure, as before: still looking at question 1440, given up at 1441 */
        unsigned i;
        for (i = 0; i < 1440u; ++i) (void)dcc_debug_state(0);
        check(dcc_debug_state(0) == -1, "FAIL: a program without a clock did not give up after 1440 questions");
        marker = 1;
        check(!dcc_debug_on(), "FAIL: off must stay off");
    } else if (argc == 6) {
        unsigned i;
        for (i = 0; i < 1439u; ++i) (void)dcc_debug_state(0);
        check(dcc_debug_state(0) == 0, "FAIL: a program without a clock gave up before question 1441");
        marker = 1;
        for (i = 0; i < 16u; ++i) (void)dcc_debug_state(0);
        check(dcc_debug_on(), "FAIL: marker not found at the last look of a program without a clock");
    } else if (argc == 7) {
        /* a program with a clock in which a part without a clock asks very often (2000 questions in the first seconds): the search goes on, the
         * questions without a clock stop opening files after 1440 of them, and the card that comes after 60 s is found by the clock side */
        uint32_t now;
        unsigned i, before;
        for (now = 1000u; now < 5000u; now += 2u) { (void)dcc_debug_state(now); (void)dcc_debug_state(0); }
        check(dcc_debug_state(5000u) == 0, "FAIL: 2000 questions without a clock ended the search in a program that has a clock");
        before = (unsigned)opens;
        for (i = 0; i < 500u; ++i) (void)dcc_debug_state(0);
        check((unsigned)opens == before, "FAIL: questions without a clock still open files after 1440 of them");
        marker = 1;
        check(dcc_debug_state(60000u) == 1 && dcc_debug_on(), "FAIL: the marker that came after 60 s was not found");
    } else if (argc == 2) {
        unsigned before;
        dcc_stage_event("test", 1000u, "first", 0, 0);
        dcc_stage_event("test", 1000u + DCC_DEBUG_LOOK_MS - 1u, "second", 0, 0);
        check(dcc_debug_state(1000u + DCC_DEBUG_LOOK_MS - 1u) == 0, "FAIL: given up too early");
        dcc_stage_event("test", 1000u + DCC_DEBUG_LOOK_MS, "third", 0, 0);
        check(dcc_debug_state(1000u + DCC_DEBUG_LOOK_MS) == -1, "FAIL: not given up after the time");
        marker = 1; before = (unsigned)opens;
        dcc_stage_event("test", 400000u, "fourth", 0, 0);
        dcc_stage_write("test", 400000u, &item, 1);
        check(events_n == 0 && stage_writes == 0 && (unsigned)opens == before && !dcc_debug_on(), "FAIL: off must stay off and write nothing");
    } else {
        check(0, "FAIL: unknown test mode (number of arguments)");
    }
    puts(failures ? "DEBUG SWITCH HOST TEST FAILED" : "debug switch ok");
    return failures ? 1 : 0;
}
