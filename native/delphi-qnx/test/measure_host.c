/* Host test (no radio): the measurement over time of include/dcc_measure.h (beta.44). The three kinds of lines come every two minutes each and 40 s
 * apart from each other, never two at the same moment; the first time and after a pause only a starting point is taken; a line carries only what was
 * read; the file ends at its limit. */
#include "../include/dcc_qnx.h"
extern int puts(const char *);
static char file[8192];
static unsigned file_n;
static long file_size;          /* what lseek answers; -2 = the real length of the text kept here */
static int open_fails, opens;
static int fk_open(const char *path, int flags, ...) { (void)path; (void)flags; ++opens; return open_fails ? -1 : 5; }
static int fk_close(int fd) { (void)fd; return 0; }
static off_t fk_lseek(int fd, off_t at, int whence) { (void)fd; (void)at; (void)whence; return file_size == -2 ? (off_t)file_n : (off_t)file_size; }
static ssize_t fk_write(int fd, const void *data, size_t n)
{
    size_t i;
    (void)fd;
    for (i = 0; i < n && file_n < sizeof file - 1u; ++i) file[file_n++] = ((const char *)data)[i];
    return (ssize_t)n;
}
#define open fk_open
#define close fk_close
#define lseek fk_lseek
#define write fk_write
#include "../include/dcc_measure.h"

static int failures;
static void check(int ok, const char *text) { if (!ok) { ++failures; puts(text); } }
static int same(const char *a, const char *b, unsigned n) { unsigned i; for (i = 0; i < n; ++i) if (a[i] != b[i]) return 0; return !b[n]; }

int main(void)
{
    static const char *const names[] = { "nav", "dec", "idle" };
    static const char *const many[] = { "in", "dec", "put", "out", "gaps", "gap_sum", "gap_max", "gaps200", "work_sum", "lost" };
    struct dcc_measure m = { 0, { 0 }, { 0 }, 0, 0 };
    uint32_t v[10] = { 12u, 99u, 7u, 4294967295u, 4294967295u, 4294967295u, 4294967295u, 4294967295u, 4294967295u, 4294967295u };
    uint32_t now, last[3] = { 0, 0, 0 }, last_any = 0, lines = 0, starts = 0;
    char line[320];
    unsigned n, cap;
    int first = 0, kind, bad_gap = 0, bad_period = 0, bad_first = 0;

    /* no clock: never due, and nothing is started */
    check(dcc_measure_due(&m, 0u, &first) == -1 && !m.started, "FAIL: due without a clock");

    /* 30 minutes in steps of 250 ms, as the worker turns */
    for (now = 1000u; now < 1000u + 1800000u; now += 250u) {
        kind = dcc_measure_due(&m, now, &first);
        if (kind < 0) continue;
        if (dcc_measure_due(&m, now, &first) != -1) bad_gap = 1;                       /* never two kinds in the same turn */
        if (last_any && now - last_any < 39000u) bad_gap = 1;
        last_any = now;
        if (!last[kind]) { if (!first) bad_first = 1; ++starts; }
        else { if (first) bad_first = 1; if (now - last[kind] != 120000u) bad_period = 1; ++lines; }
        last[kind] = now;
    }
    check(!bad_gap, "FAIL: two kinds of lines less than 39 s apart");
    check(!bad_period, "FAIL: a kind did not come every 120 s");
    check(!bad_first, "FAIL: the first look of a kind must only take the starting point, the later ones must write");
    check(starts == 3u && lines == 42u, "FAIL: 30 minutes must give 3 starting points and 42 lines");

    /* a pause of more than a period (the worker rested): all three start anew, 40 s apart again, the next line of each only after a full period */
    now += 500000u;
    {
        int k0, k1, k2, f0 = 0, f1 = 0, f2 = 0;
        k0 = dcc_measure_due(&m, now, &f0); k1 = dcc_measure_due(&m, now + 1u, &f1); k2 = dcc_measure_due(&m, now + 2u, &f2);
        check(k0 == 0 && k1 == 1 && k2 == 2 && f0 && f1 && f2, "FAIL: after a pause every kind must take a new starting point");
        check(dcc_measure_due(&m, now + 3u, &first) == -1, "FAIL: after a pause a kind came twice");
        check(dcc_measure_due(&m, now + 119999u, &first) == -1, "FAIL: a line too early after a pause");
        check(dcc_measure_due(&m, now + 120000u, &first) == 0 && !first, "FAIL: cpu line after a pause");
        check(dcc_measure_due(&m, now + 160000u, &first) == -1 && dcc_measure_due(&m, now + 160001u, &first) == 1 && !first, "FAIL: pictures line after a pause not 40 s later");
        check(dcc_measure_due(&m, now + 200001u, &first) == -1 && dcc_measure_due(&m, now + 200002u, &first) == 2 && !first, "FAIL: delay line after a pause not 40 s later");
    }

    /* the line: only what was read is a number */
    n = dcc_measure_line(line, sizeof line, 5u, "cpu", 120000u, names, v, 3u, 5u);
    check(same(line, "t=5 cpu ms=120000 nav=12 dec=- idle=7\n", n), "FAIL: line with a value that was not read");
    {   /* 0.5.1.6: brightness of the first picture of a connection and of one later */
        struct dcc_lumanote ln = { 0u, 0u, 0u };
        check(dcc_lumanote_step(&ln, 100u, 0u, 1, 50u) == 0, "FAIL: brightness note without a connection");
        check(dcc_lumanote_step(&ln, 200u, 1u, 0, 50u) == 0 && ln.conn == 1u && !ln.stage, "FAIL: brightness note without the debug file");
        check(dcc_lumanote_step(&ln, 300u, 1u, 1, 50u) == 0, "FAIL: brightness note started in the middle of a connection");
        check(dcc_lumanote_step(&ln, 1000u, 2u, 1, 50u) == 1 && ln.stage == 1u, "FAIL: brightness note: a new connection with the debug file asks for a picture");
        check(dcc_lumanote_step(&ln, 1100u, 2u, 0, 0u) == 0, "FAIL: brightness note: no picture yet");
        check(dcc_lumanote_step(&ln, 1500u, 2u, 0, 17u) == 2 && ln.stage == 2u, "FAIL: brightness note: first picture");
        check(dcc_lumanote_step(&ln, 1500u + DCC_LUMANOTE_LATER_MS - 1u, 2u, 0, 17u) == 0, "FAIL: brightness note: the later picture too early");
        check(dcc_lumanote_step(&ln, 1500u + DCC_LUMANOTE_LATER_MS, 2u, 0, 17u) == 1 && ln.stage == 3u, "FAIL: brightness note: the later picture is asked for");
        check(dcc_lumanote_step(&ln, 1600u + DCC_LUMANOTE_LATER_MS, 2u, 0, 0u) == 0 && dcc_lumanote_step(&ln, 1700u + DCC_LUMANOTE_LATER_MS, 2u, 0, 70u) == 3 && !ln.stage, "FAIL: brightness note: the later picture");
        check(dcc_lumanote_step(&ln, 900000u, 2u, 0, 70u) == 0, "FAIL: brightness note: more than two per connection");
        check(dcc_lumanote_step(&ln, 900100u, 3u, 1, 0u) == 1 && dcc_lumanote_step(&ln, 900200u, 4u, 1, 0u) == 1 && ln.stage == 1u, "FAIL: brightness note: a connection that ends early starts the next one anew");
    }
    /* 0.5.1.2: the reason a processor time was not read */
    check(dcc_measure_cpu_why(1, 1, 100, 0) == 0u && dcc_measure_cpu_why(0, 1, 0, 0) == 1u && dcc_measure_cpu_why(1, 0, 0, 0) == 2u && dcc_measure_cpu_why(0, 0, -1, -1) == 3u
          && dcc_measure_cpu_why(1, 1, -1, 0) == 4u && dcc_measure_cpu_why(1, 1, -1, -1) == 4u && dcc_measure_cpu_why(1, 1, 7, -1) == 8u, "FAIL: reason for a processor time that was not read");
    {
        static const char *const four[] = { "nav", "dec", "idle", "why" };
        uint32_t w[4] = { 0u, 0u, 0u, 12u };
        n = dcc_measure_line(line, sizeof line, 9u, "cpu", 120000u, four, w, 4u, 8u);
        check(same(line, "t=9 cpu ms=120000 nav=- dec=- idle=- why=12\n", n), "FAIL: cpu line with the reason");
    }
    n = dcc_measure_line(line, sizeof line, 4294967295u, "pictures", 4294967295u, many, v + 3, 7u, 0x7fu);
    check(n > 100u && n < sizeof line && line[n - 1u] == '\n', "FAIL: line with the largest numbers");
    /* a buffer that is too small ends the line before a value, never inside one */
    for (cap = 48u; cap < 200u; ++cap) {
        unsigned i, eq = 0, sp = 0;
        char small[200];
        for (i = 0; i < sizeof small; ++i) small[i] = '#';
        n = dcc_measure_line(small, cap, 4294967295u, "pictures", 4294967295u, many, v + 3, 7u, 0x55u);
        if (!n || n > cap || small[n - 1u] != '\n' || small[cap < sizeof small ? cap : sizeof small - 1u] != '#') { check(0, "FAIL: small buffer overrun or no line end"); break; }
        for (i = 0; i < n; ++i) { if (small[i] == '=') ++eq; if (small[i] == ' ') ++sp; }
        if (eq != sp || small[n - 2u] == '=') { check(0, "FAIL: small buffer cut a value in two"); break; }
    }
    check(dcc_measure_line(line, 40u, 1u, "cpu", 1u, names, v, 3u, 7u) == 0, "FAIL: a buffer without room for the head must give nothing");

    /* the file: appended below the limit, nothing at the limit, nothing when it cannot be opened */
    file_size = -2;
    dcc_measure_append("a=1\n", 4u); dcc_measure_append("b=2\n", 4u);
    check(file_n == 8u && same(file, "a=1\nb=2\n", 8u), "FAIL: lines not appended");
    file_size = DCC_MEASURE_LIMIT;
    dcc_measure_append("c=3\n", 4u);
    check(file_n == 8u, "FAIL: written at the limit");
    file_size = DCC_MEASURE_LIMIT - 1;
    dcc_measure_append("d=4\n", 4u);
    check(file_n == 12u, "FAIL: not written just below the limit");
    open_fails = 1;
    dcc_measure_append("e=5\n", 4u);
    check(file_n == 12u, "FAIL: written without a file");
    opens = 0;
    dcc_measure_append("f=6\n", 0u);
    check(opens == 0, "FAIL: an empty line opened the file");

    /* nanoseconds to milliseconds */
    {
        uint32_t a = dcc_measure_ns_ms(120000000000ull), b = dcc_measure_ns_ms(36000000000000ull), c = dcc_measure_ns_ms(999999ull);
        check(a >= 119999u && a <= 120001u, "FAIL: 120 s of processor time");
        check(b >= 35999999u && b <= 36000300u, "FAIL: 10 h of processor time");      /* 7.6 millionths too much: 274 ms in ten hours */
        check(c <= 1u, "FAIL: less than a millisecond");
    }
    puts(failures ? "MEASURE HOST TEST FAILED" : "measure ok");
    return failures ? 1 : 0;
}
