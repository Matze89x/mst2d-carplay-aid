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
 * mst2-eu-boot-nojournal says so. The installer refuses to install in that case unless the card carries schutz-optional.txt.
 *
 * beta.25, confirmation: the confirmation of a boot is no longer tried only once. One failed write (full or busy partition, a fsync that
 * fails) used to leave this boot unconfirmed for good, and a few such boots in a row tripped the breaker although nothing was wrong with the
 * parts. Now a failed attempt is repeated (DCC_BOOT_RETRY_MS at the earliest after the last one, DCC_BOOT_RETRY_MAX attempts per process), in
 * the tick of the caller, never in a loop that waits. After the last attempt the process says "boot confirm gave up" once. The decision "may I
 * try now" and the bookkeeping are plain functions (struct dcc_boot_retry) so that the host test can run them with a fake clock.
 * beta.25, visibility: a tripped breaker is written as ONE line "PROTECTION TRIPPED: <reason>" per process (log /dev/shmem/mst2-eu-rgi.log
 * and event log /dev/shmem/mst2-eu-stage-events.log; the SD logger copies both), so that nobody has to piece it together from the notes of the
 * parts. The thresholds, the journal format and the order of the processes are unchanged. */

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
/* beta.41: 12 instead of 3. A car that wakes the radio for a moment while it is parked (charging, timer, an app; reported from a plug-in
 * hybrid) starts it again and again for less than the time the HMI bundle needs to come up, so those starts can neither be confirmed nor
 * taken back (PowerOff, Guard.takeBack), and the fourth one switched every part off although nothing had crashed. An install that was
 * confirmed once has shown that its parts start; what is left for the breaker in this phase is a fault early in a start, and that one is
 * still stopped, after 12 starts instead of 3. Faults of a phone connection are stopped by the ladder of dcc_ap.h, not here.
 * The trial phase after an install is unchanged (DCC_BOOT_RUNS_PROBE). */
#define DCC_BOOT_RUNS_OK 12u
/* beta.43: a start that did not stay up is counted only when there is a sign of a crash. The radio's own crash writer (dumper) leaves
 * /persistence/coredumps/<program>.core when a program dies; seen on a radio for NavigationServer and MediaHandler. The journal is written
 * at the start of every boot, so a crash file of one of the programs our parts run in that is as new as the journal or newer says: that
 * boot crashed. No such file: the boot simply ended (ignition off, a short wake-up while charging), and the next boot takes it back from
 * the count, exactly as the HMI bundle does when it sees the radio being switched off (Guard.takeBack), with the same digit in the reason
 * field and the same limit: after DCC_BOOT_TAKE_BACKS in a row without one confirmed boot the boots count again, so a fault that leaves no
 * crash file (a hang, a reset by the watchdog) is still stopped. Only in the confirmed phase; the trial run after an install is unchanged.
 * Whenever the times cannot be read, the boot counts as before. */
#define DCC_BOOT_TAKE_BACKS 9u
#ifndef DCC_BOOT_CORE_DIR
#define DCC_BOOT_CORE_DIR "/persistence/coredumps/"
#endif
#define DCC_BOOT_STABLE_MS 120000u
#define DCC_BOOT_WAIT_MS 1500
#define DCC_BOOT_RECORD 15u
#define DCC_BOOT_RETRY_MS 10000u    /* a confirmation that failed is tried again after this long at the earliest (measured from the end of the failed attempt) */
#define DCC_BOOT_RETRY_MAX 12u      /* attempts per process, the first one included; then it gives up and says so */
#define DCC_BOOT_TRIP_TEXT "PROTECTION TRIPPED: "   /* the line the diagnosis looks for */

struct dcc_boot_record {
    char phase;       /* 'P', 'O' or 'T' */
    unsigned boots;   /* 0..99 */
    char reason;      /* '-' none, 'B' too many unconfirmed boots */
};

static int dcc_boot_cached = -1;   /* per process: this boot's decision (-1 = not asked yet) */
static int dcc_boot_confirmed;
static int dcc_boot_dirty;         /* per process: a confirmation of this process was written but did not go through (fsync or read-back failed): the file may hold the record in the cache only */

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

/* beta.25: the one visible line of a tripped breaker: "PROTECTION TRIPPED: <before><number><after>" into the guard log and into the event
 * log (time 0: this runs in the start code, where the clock is not asked). The line is kept below the 160 bytes of dcc_guard_note(). */
static int dcc_boot_trip_said;   /* per process: its one PROTECTION TRIPPED line is written */

static inline void dcc_boot_tripped(const char *before, int have_number, unsigned number, const char *after)
{
    char text[136];
    unsigned n = dcc_stage_text(text, sizeof(text), 0, DCC_BOOT_TRIP_TEXT);
    dcc_boot_trip_said = 1;
    n = dcc_stage_text(text, sizeof(text), n, before);
    if (have_number) n = dcc_stage_number(text, sizeof(text), n, number);
    n = dcc_stage_text(text, sizeof(text), n, after);
    text[n] = 0;
    dcc_guard_note("boot", text);
    dcc_stage_event("boot", 0, text, 0, 0);
}

/* A process that does not decide but finds the breaker tripped (the kill file the deciding process made, or the state file): its one line. */
static inline void dcc_boot_tripped_seen(void)
{
    if (dcc_boot_trip_said) return;
    dcc_boot_tripped("the boot-loop breaker holds every part off in this boot (decided by the first process, journal phase T)", 0, 0, "");
}

/* 1 = the RAM kill file is the one of the breaker (its text starts with "boot-loop"), not a switch somebody put there */
static inline int dcc_boot_kill_is_ours(void)
{
    return dcc_guard_first(DCC_BOOT_KILL) == 'b';
}

/* Time of the last change of a file as the radio's file system tells it: the later of mtime and ctime (words 8 and 10 of struct stat of
 * QNX 6.5, the same layout relay.c uses). 0 = no such file or not readable. */
static inline uint32_t dcc_boot_changed(const char *path)
{
    uint32_t st[32];
    unsigned i;
    int fd = open(path, O_RDONLY), rc;
    if (fd < 0) return 0;
    for (i = 0; i < 32u; ++i) st[i] = 0;
    rc = fstat(fd, st);
    close(fd);
    if (rc < 0) return 0;
    return st[8] > st[10] ? st[8] : st[10];
}

/* 1 = the boot the journal was last written in ended without a crash file of one of the four programs our parts run in.
 * 0 = there is such a file from that boot, or it cannot be told (journal time not readable): the boot counts. */
static inline int dcc_boot_ended_quietly(void)
{
    static const char *const names[] = { "NavigationServer.core", "MediaHandler.core", "CarPlay.core", "mm-ipod.core" };
    char path[96];
    uint32_t journal = dcc_boot_changed(DCC_BOOT_JOURNAL), core;
    unsigned i;
    if (!journal) return 0;
    for (i = 0; i < 4u; ++i) {
        dcc_guard_cat(path, sizeof(path), DCC_BOOT_CORE_DIR, names[i]);
        core = dcc_boot_changed(path);
        if (core && core >= journal) return 0;
    }
    return 1;
}

/* The deciding process only. 1 = parts may run. */
static inline int dcc_boot_decide(void)
{
    struct dcc_boot_record r;
    int rc = dcc_boot_read(&r);
    unsigned limit;
    if (rc == 1 && r.phase == 'T') {
        dcc_boot_tripped("journal phase T (earlier boot, boots counted: ", 1, r.boots, "): every part stays off, reinstall or rearm file ends it");
        dcc_guard_put(DCC_BOOT_KILL, "boot-loop breaker tripped\n");
        return 0;
    }
    if (rc != 1) {   /* no journal yet, or a damaged one: trial phase again */
        r.phase = 'P'; r.boots = 0; r.reason = '-';
        if (rc == 0) dcc_guard_note("boot", "journal damaged, trial phase restarted");
    }
    if (rc == 1 && r.phase == 'O' && r.boots >= 1u) {   /* beta.43: the boot before this one was not confirmed: did it crash, or did it just end? */
        unsigned before = (r.reason >= '1' && r.reason <= '9') ? (unsigned)(r.reason - '0') : 0u;
        if (before < DCC_BOOT_TAKE_BACKS && dcc_boot_ended_quietly()) {
            r.boots--;
            r.reason = (char)('1' + before);
            dcc_guard_note("boot", "the boot before ended without a crash file: not counted");
        }
    }
    limit = r.phase == 'P' ? DCC_BOOT_RUNS_PROBE : DCC_BOOT_RUNS_OK;
    r.boots++;
    if (r.boots > limit) {
        r.phase = 'T'; r.reason = 'B';
        if (dcc_boot_write(&r)) dcc_boot_tripped("boot ", 1, r.boots, " in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)");
        else dcc_boot_tripped("boot ", 1, r.boots, " in a row did not stay up: every part off for THIS boot (journal not written)");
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
        if (c == '1' || c == '0') {
            dcc_boot_cached = (c == '1');
            if (!dcc_boot_cached) dcc_boot_tripped_seen();
            return dcc_boot_cached;
        }
        delay(10);
    }
    dcc_boot_cached = 0;   /* the deciding process did not finish: stay out of the way */
    return 0;
}

/* Results of dcc_boot_confirm(). Only the negative ones are worth another attempt. */
#define DCC_BOOT_CONFIRM_DONE 1        /* confirmed (now, or it was already) */
#define DCC_BOOT_CONFIRM_NOTHING 0     /* nothing to confirm in this process, and there will be nothing later either: no allowed boot, no usable journal, journal tripped */
#define DCC_BOOT_CONFIRM_NOWRITE (-1)  /* the journal could not be written (or not read back) */
#define DCC_BOOT_CONFIRM_NOREAD (-2)   /* the journal could not be read, or what is in it is not a valid record (the other confirmer may be writing it just now) */

/* The radio has stayed up: confirm this install. Only after an allowed boot, only an existing valid journal, idempotent. Never creates a journal,
 * never touches a tripped one (phase T is only left by a reinstall or the rearm file, never by a boot that stayed up). */
static inline int dcc_boot_confirm(void)
{
    struct dcc_boot_record r;
    int rc;
    if (dcc_boot_confirmed) return DCC_BOOT_CONFIRM_DONE;
    if (dcc_boot_cached != 1 || dcc_guard_exists(DCC_BOOT_NOJOURNAL)) return DCC_BOOT_CONFIRM_NOTHING;
    rc = dcc_boot_read(&r);   /* every attempt looks first: a tripped journal is never touched and a journal that is gone (reinstall, uninstall) is never created, also after a failed write of our own */
    if (rc == 1 && r.phase == 'T') return DCC_BOOT_CONFIRM_NOTHING;
    if (rc < 0) return DCC_BOOT_CONFIRM_NOREAD;
    if (!dcc_boot_dirty) {   /* after a write of our own that did not go through the record may already read "confirmed" from the cache (or be cut): it still has to be flushed, so write again */
        if (rc != 1) return DCC_BOOT_CONFIRM_NOREAD;
        /* beta.51: only a clean record is "already confirmed". After a take-back the record reads "O 00 <digit>"; a boot that then stays up
         * has to clear that digit, or the nine take-backs are used up for good after nine boots (seen in a tester's journal). */
        if (r.phase == 'O' && r.boots == 0 && r.reason == '-') { dcc_boot_confirmed = 1; return DCC_BOOT_CONFIRM_DONE; }
    }
    r.phase = 'O'; r.boots = 0; r.reason = '-';
    if (!dcc_boot_write(&r)) { dcc_boot_dirty = 1; return DCC_BOOT_CONFIRM_NOWRITE; }
    dcc_boot_dirty = 0;
    dcc_boot_confirmed = 1;
    dcc_guard_note("boot", "boot confirmed (stayed up)");
    return DCC_BOOT_CONFIRM_DONE;
}

/* ---- beta.25: the confirmation is repeated until it works (bounded) ----
 * One of these per process, zero-initialised = active, nothing tried yet. The caller looks at it in a tick it already has and calls
 * dcc_boot_retry_step(); nothing here waits, loops or sleeps. A failed attempt is a single dcc_boot_confirm() (one read, one write with fsync). */
#define DCC_BOOT_RETRY_ACTIVE 0        /* still to confirm */
#define DCC_BOOT_RETRY_CONFIRMED 1
#define DCC_BOOT_RETRY_NOTHING 2       /* there was nothing to confirm here: not tried again */
#define DCC_BOOT_RETRY_GAVE_UP 3       /* DCC_BOOT_RETRY_MAX attempts failed */

struct dcc_boot_retry {
    unsigned tries;      /* attempts made so far */
    uint32_t last_ms;    /* the clock at the end of the last attempt */
    int state;           /* DCC_BOOT_RETRY_* */
    int failure;         /* what the last failed attempt could not do (DCC_BOOT_CONFIRM_NOWRITE / _NOREAD), 0 = none yet */
};

static inline void dcc_boot_retry_init(struct dcc_boot_retry *s)
{
    s->tries = 0; s->last_ms = 0; s->state = DCC_BOOT_RETRY_ACTIVE; s->failure = 0;
}

/* 1 = an attempt may be made now: the boot has been up DCC_BOOT_STABLE_MS, none is pending, the first one at once, a repeat only DCC_BOOT_RETRY_MS
 * after the end of the last one, never more than DCC_BOOT_RETRY_MAX. now = the radio's monotonic milliseconds. */
static inline int dcc_boot_retry_due(const struct dcc_boot_retry *s, uint32_t now)
{
    if (s->state != DCC_BOOT_RETRY_ACTIVE || s->tries >= DCC_BOOT_RETRY_MAX) return 0;
    if (s->tries == 0) return now >= DCC_BOOT_STABLE_MS;   /* the 120 s only decide the first attempt; a repeat is judged by the pause alone (also right across a wrap of the clock) */
    return (uint32_t)(now - s->last_ms) >= DCC_BOOT_RETRY_MS;
}

/* The result of an attempt that ended at time now. Returns 1 exactly once: when this was the last attempt and it failed (the state is GAVE_UP). */
static inline int dcc_boot_retry_note(struct dcc_boot_retry *s, int result, uint32_t now)
{
    if (s->state != DCC_BOOT_RETRY_ACTIVE) return 0;
    ++s->tries;
    s->last_ms = now;
    if (result == DCC_BOOT_CONFIRM_DONE) { s->state = DCC_BOOT_RETRY_CONFIRMED; return 0; }
    if (result == DCC_BOOT_CONFIRM_NOTHING) { s->state = DCC_BOOT_RETRY_NOTHING; return 0; }
    s->failure = result;
    if (s->tries >= DCC_BOOT_RETRY_MAX) { s->state = DCC_BOOT_RETRY_GAVE_UP; return 1; }
    return 0;
}

/* the one line that says the confirmation was given up (guard log and event log) */
static inline void dcc_boot_retry_gave_up(const struct dcc_boot_retry *s, uint32_t now)
{
    char text[136];
    unsigned n = dcc_stage_text(text, sizeof(text), 0, "boot confirm gave up after ");
    n = dcc_stage_number(text, sizeof(text), n, s->tries);
    n = dcc_stage_text(text, sizeof(text), n, s->failure == DCC_BOOT_CONFIRM_NOREAD ? " attempts (journal not readable)" : " attempts (journal not written)");
    n = dcc_stage_text(text, sizeof(text), n, ", this boot stays unconfirmed, the next boot counts one more");
    text[n] = 0;
    dcc_guard_note("boot", text);
    dcc_stage_event("boot", now, text, 0, 0);
}

/* One look from the tick of a thread that has a clock. clock = the clock again (the attempt, a fsync, took its time and the pause counts from its
 * end), or NULL. Returns 0 = nothing was due, 1 = an attempt was made (see s->state). */
static inline int dcc_boot_retry_step(struct dcc_boot_retry *s, uint32_t now, uint32_t (*clock)(void))
{
    int result;
    uint32_t after;
    if (!dcc_boot_retry_due(s, now)) return 0;
    result = dcc_boot_confirm();
    after = clock ? clock() : 0u;
    if (after && (uint32_t)(after - now) < 0x80000000u) now = after;   /* a clock that fails (0) must not make the next attempt due at once */
    if (dcc_boot_retry_note(s, result, now)) dcc_boot_retry_gave_up(s, now);
    else if (result < 0 && s->tries == 1u) dcc_guard_note("boot", "boot confirm failed, trying again every 10 s (at most 12 attempts)");
    else if (result == DCC_BOOT_CONFIRM_DONE && s->tries > 1u) dcc_guard_note("boot", "boot confirm worked after an earlier failed attempt");
    return 1;
}

#endif
