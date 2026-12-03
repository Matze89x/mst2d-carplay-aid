#ifndef DCC_BOOT_H
#define DCC_BOOT_H

/* Boot-loop breaker with a trial run (beta.14). Included by dcc_guard.h after its helpers (dcc_guard_exists, dcc_guard_first,
 * dcc_guard_put, dcc_guard_note); do not include it alone.
 *
 * Why: a crash in a hooked process makes the radio reset itself, and the hooks are preloaded on EVERY boot, so a fault that is hit
 * early in a boot repeats forever. The RAM marks of dcc_guard.h cannot see that (RAM is gone after a reset), and the SD kill switch only
 * helps if the radio gets far enough. This file keeps a tiny journal on the persistence partition, counts boots that were not
 * confirmed and takes ALL parts out of the way before they act when too many unconfirmed boots follow each other.
 *
 * Journal (15 bytes of ASCII, "J1 P 01 - 3F2A\n"): format tag, phase, unconfirmed boots, reason, 16-bit check value.
 *   phase  P  trial: after an install (or after the journal is missing/damaged) until the first boot is confirmed
 *          O  confirmed: a boot of this install stayed up long enough
 *          T  tripped: too many unconfirmed boots in a row; every part stays off until the install is renewed (or the journal is removed)
 *   boots  boots started since the last confirmation, including the running one
 *   A boot is confirmed when the radio has been up DCC_BOOT_STABLE_MS (the HMI bundle writes it, the video worker as a second way).
 *
 * Boot N: the first part to start (in any of our processes) takes the lock file in RAM, reads the journal, counts this boot and writes it
 * (fsync, read-back) BEFORE any part acts. Trial phase: DCC_BOOT_RUNS_PROBE unconfirmed boots may run, the next one trips. Confirmed phase:
 * DCC_BOOT_RUNS_OK. A tripped breaker creates the RAM kill file, so parts already running stand down at their next decision and the HMI bundle
 * does nothing. The other parts read the decision from /dev/shmem/mst2-eu-boot-state.
 * No usable journal (partition not writable): the parts run as before beta.14 (RAM marks and the SD kill switch only) and the RAM file
 * mst2-eu-boot-nojournal says so. The installer refuses to install in that case unless the card carries schutz-optional.txt. */

#ifndef DCC_BOOT_JOURNAL
#define DCC_BOOT_JOURNAL "/persistence/mst2-eu-boot.dat"
#endif
#ifndef DCC_BOOT_RAM
#define DCC_BOOT_RAM "/dev/shmem/mst2-eu-boot"
#endif
#define DCC_BOOT_LOCK DCC_BOOT_RAM "-lock"
#define DCC_BOOT_STATE DCC_BOOT_RAM "-state"
#define DCC_BOOT_NOJOURNAL DCC_BOOT_RAM "-nojournal"
#define DCC_BOOT_KILL "/dev/shmem/mst2-eu-disable"
#define DCC_BOOT_RUNS_PROBE 2u
#define DCC_BOOT_RUNS_OK 3u
#define DCC_BOOT_STABLE_MS 120000u
#define DCC_BOOT_WAIT_MS 1500
#define DCC_BOOT_RECORD 15u

struct dcc_boot_record {
    char phase;       /* 'P', 'O' or 'T' */
    unsigned boots;   /* 0..99 */
    char reason;      /* '-' none, 'B' too many unconfirmed boots */
};

static int dcc_boot_cached = -1;   /* per process: this boot's decision (-1 = not asked yet) */
static int dcc_boot_confirmed;

static inline unsigned dcc_boot_check(const char *text, unsigned length)
{
    unsigned h = 0x5A5Au, i;
    for (i = 0; i < length; ++i) h = (h * 31u + (unsigned char)text[i]) & 0xFFFFu;
    return h;
}

/* out must hold DCC_BOOT_RECORD + 1 bytes; returns DCC_BOOT_RECORD */
static inline unsigned dcc_boot_format(char *out, const struct dcc_boot_record *r)
{
    static const char hex[] = "0123456789ABCDEF";
    unsigned boots = r->boots > 99u ? 99u : r->boots, h;
    out[0] = 'J'; out[1] = '1'; out[2] = ' ';
    out[3] = r->phase; out[4] = ' ';
    out[5] = (char)('0' + boots / 10u); out[6] = (char)('0' + boots % 10u); out[7] = ' ';
    out[8] = r->reason; out[9] = ' ';
    h = dcc_boot_check(out, 10u);
    out[10] = hex[(h >> 12) & 15u]; out[11] = hex[(h >> 8) & 15u]; out[12] = hex[(h >> 4) & 15u]; out[13] = hex[h & 15u];
    out[14] = '\n'; out[15] = 0;
    return DCC_BOOT_RECORD;
}

/* 1 = valid record */
static inline int dcc_boot_parse(const char *text, unsigned length, struct dcc_boot_record *r)
{
    char again[DCC_BOOT_RECORD + 1];
    struct dcc_boot_record t;
    unsigned i;
    if (length != DCC_BOOT_RECORD) return 0;
    if (text[0] != 'J' || text[1] != '1' || text[2] != ' ' || text[4] != ' ' || text[7] != ' ' || text[9] != ' ' || text[14] != '\n') return 0;
    if (text[3] != 'P' && text[3] != 'O' && text[3] != 'T') return 0;
    if (text[5] < '0' || text[5] > '9' || text[6] < '0' || text[6] > '9') return 0;
    t.phase = text[3];
    t.boots = (unsigned)(text[5] - '0') * 10u + (unsigned)(text[6] - '0');
    t.reason = text[8];
    dcc_boot_format(again, &t);
    for (i = 0; i < DCC_BOOT_RECORD; ++i) if (again[i] != text[i]) return 0;
    *r = t;
    return 1;
}

/* 1 = valid record, 0 = file there but not a valid record, -1 = no file / not readable */
static inline int dcc_boot_read(struct dcc_boot_record *r)
{
    char buf[DCC_BOOT_RECORD + 4];
    int fd = open(DCC_BOOT_JOURNAL, O_RDONLY);
    int n;
    if (fd < 0) return -1;
    n = (int)read(fd, buf, sizeof(buf));
    close(fd);
    if (n <= 0) return 0;
    return dcc_boot_parse(buf, (unsigned)n, r);
}

/* 1 = written, flushed and read back identically */
static inline int dcc_boot_write(const struct dcc_boot_record *r)
{
    char text[DCC_BOOT_RECORD + 1];
    struct dcc_boot_record back;
    int fd, ok;
    dcc_boot_format(text, r);
    fd = open(DCC_BOOT_JOURNAL, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 0;
    ok = write(fd, text, DCC_BOOT_RECORD) == (ssize_t)DCC_BOOT_RECORD;
    if (ok && fsync(fd) != 0) ok = 0;
    if (close(fd) != 0) ok = 0;
    if (!ok) return 0;
    return dcc_boot_read(&back) == 1 && back.phase == r->phase && back.boots == r->boots && back.reason == r->reason;
}

/* The deciding process only. 1 = parts may run. */
static inline int dcc_boot_decide(void)
{
    struct dcc_boot_record r;
    int rc = dcc_boot_read(&r);
    unsigned limit;
    if (rc == 1 && r.phase == 'T') {
        dcc_guard_note("boot", "breaker tripped earlier: every part stays off");
        dcc_guard_put(DCC_BOOT_KILL, "boot-loop breaker tripped\n");
        return 0;
    }
    if (rc != 1) {   /* no journal yet, or a damaged one: trial phase again */
        r.phase = 'P'; r.boots = 0; r.reason = '-';
        if (rc == 0) dcc_guard_note("boot", "journal damaged, trial phase restarted");
    }
    limit = r.phase == 'P' ? DCC_BOOT_RUNS_PROBE : DCC_BOOT_RUNS_OK;
    r.boots++;
    if (r.boots > limit) {
        r.phase = 'T'; r.reason = 'B';
        (void)dcc_boot_write(&r);
        dcc_guard_note("boot", "too many boots in a row that did not stay up: breaker tripped, every part off");
        dcc_guard_put(DCC_BOOT_KILL, "boot-loop breaker tripped\n");
        return 0;
    }
    if (!dcc_boot_write(&r)) {
        dcc_guard_put(DCC_BOOT_NOJOURNAL, "no usable journal\n");
        dcc_guard_note("boot", "no usable journal: only RAM marks and the SD kill switch protect this boot");
        return 1;
    }
    dcc_guard_note("boot", r.phase == 'P' ? "trial boot counted" : "boot counted");
    return 1;
}

/* 1 = this boot's parts may act. Asked by every part at its start; the first one decides, the others read the result. */
static inline int dcc_boot_allowed(void)
{
    int fd, waited;
    char c;
    if (dcc_boot_cached >= 0) return dcc_boot_cached;
    fd = open(DCC_BOOT_LOCK, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd >= 0) {
        close(fd);
        dcc_boot_cached = dcc_boot_decide();
        dcc_guard_put(DCC_BOOT_STATE, dcc_boot_cached ? "1" : "0");
        return dcc_boot_cached;
    }
    for (waited = 0; waited < DCC_BOOT_WAIT_MS; waited += 10) {
        c = (char)dcc_guard_first(DCC_BOOT_STATE);
        if (c == '1' || c == '0') { dcc_boot_cached = (c == '1'); return dcc_boot_cached; }
        delay(10);
    }
    dcc_boot_cached = 0;   /* the deciding process did not finish: stay out of the way */
    return 0;
}

/* The radio has stayed up: confirm this install. Only after an allowed boot, only an existing valid journal, idempotent. */
static inline void dcc_boot_confirm(void)
{
    struct dcc_boot_record r;
    if (dcc_boot_confirmed || dcc_boot_cached != 1 || dcc_guard_exists(DCC_BOOT_NOJOURNAL)) return;
    if (dcc_boot_read(&r) != 1 || r.phase == 'T') return;
    if (r.phase == 'O' && r.boots == 0) { dcc_boot_confirmed = 1; return; }
    r.phase = 'O'; r.boots = 0; r.reason = '-';
    if (dcc_boot_write(&r)) { dcc_boot_confirmed = 1; dcc_guard_note("boot", "boot confirmed (stayed up)"); }
}

#endif
