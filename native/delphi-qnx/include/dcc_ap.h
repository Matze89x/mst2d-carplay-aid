#ifndef DCC_AP_H
#define DCC_AP_H

#include "dcc_stage.h"

/* Attempt journal and persistent log of the CarPlay hooks (beta.18).
 *
 * Why: beta.17 was the first radio run in which the AirPlay hooks acted (beta.15/16 never installed them), and the CarPlay connection broke
 * ("App-Connect: Verbindung abgebrochen"). Nothing on the unit could say why: the counters and events of dcc_stage.h live in RAM and are gone after
 * a reset, and nothing tells the next start that the last attempt went wrong, so the same description was offered to the phone again and again.
 * "Factory CarPlay first": the mod must never leave the radio worse than it is without it, and what happened must survive on the persistence
 * partition (the SD logger copies it).
 *
 * Levels (what the hooks do while a connection runs):
 *   '0'  pass-through: the hooks are installed, every answer stays the stock one, only observations are recorded
 *   '1'  the second display of schema A is offered (the form that further sources point to), stream 111 is received, showUI/forceKeyFrame sent
 *   '2'  as '1' plus the 0x5200 route-guidance start request (iAP2) from our own thread
 *   '3'  as '2' plus the map options in the URL of the second display (showETA, showSpeedLimit, maneuverLayout)
 *   'X'  off: the hooks are not installed at all (the state of beta.16)
 * A fresh install starts at '0': the first connection only observes and changes nothing (the hooks that are installed are the one thing that no radio
 * has run with a connection yet), and every good connection takes the next one a level up, so a failure always belongs to exactly one level.
 *
 * Journal (19 bytes of ASCII, "A1 1 3 0 0 07 3F2A\n"): format tag, level, cap, strikes, open, process starts, 16-bit check value.
 *   level   the level the NEXT connection runs at
 *   cap     the level promotion may reach, '0'..'3' (a level that failed is not tried again until the install is renewed, or, in the AID2 build, until six
 *           connections in a row went well at the lowered one: a cable that was pulled twice right after the start must not take the map away for good)
 *   strikes attempts in a row that did not end well at this level (0..4); 5..9 = good connections in a row at a lowered cap (AID2 build)
 *   open    1 = an attempt has begun and has not been judged yet
 *   starts  how many times a process started with the hooks (0..99, wraps), repeated in every log line so lines can be told apart
 *
 * An attempt is one phone connection: it begins with the first /info or SETUP of the connection (the journal says "open" BEFORE the answer is
 * changed, fsync and read-back) and ends with the TearDown of the whole session.
 * beta.26: the hooks (/info, SETUP, TearDown) run in the stack thread of the phone's connection and no longer wait for the flash: they write and read back the
 * journal and the log lines as before, and the fsync follows at once from a thread of its own (struct dcc_ap_run: defer / sync_due, dcc_ap_run_flush()). The
 * order and the levels are unchanged; only the flush to the partition is behind the answer by the time a thread needs to start.
 *   good   the connection stayed up DCC_AP_STABLE_MS (or ended after that): strikes cleared, the level goes one up if it is below the cap
 *   bad    the phone ended the connection sooner than that: one strike
 *   open   a process that starts and finds "open" in the journal: the last attempt never ended (crash, reset, power off in the first seconds): one strike
 * DCC_AP_STRIKES_MAX strikes in a row take the level one down ('0' goes to 'X') and set the cap to the new level. Nothing here goes back up by
 * itself except after good attempts; 'X' stays off; a renewed installation removes the journal and starts afresh.
 *
 * Log (text, "s07 t=123456 L1 text 42"): the start count, the radio's monotonic time in ms (0 in the start code), the level in the journal, the event.
 * Appended, never read by the mod, moved to the same name + ".1" at the start of a process once it is bigger than DCC_AP_LOG_LIMIT, and no line is
 * written once the file has DCC_AP_LOG_HARD bytes (the early lines are the interesting ones). Key lines are flushed with fsync so that they survive a
 * reset of the radio.
 *
 * beta.25, visibility: when the ladder stands at 'X' (the protection has tripped for the CarPlay hooks) the log says so in ONE line, "PROTECTION TRIPPED:
 * CarPlay hooks off ...": once when the level goes down to 'X', and once per process start while it stays there. That line may use a small reserve
 * (DCC_AP_LOG_RESERVE) beyond DCC_AP_LOG_HARD, so a full log cannot swallow it. The thresholds and the ladder are unchanged.
 *
 * No usable journal at the start of a process (it can be neither read nor written): the hooks are not installed at all. The ladder is what limits the
 * damage of a bad level; without it the radio keeps its stock CarPlay. A journal that fails in the middle of a run leaves the running connection at
 * level 0 (nothing changes) and stops the records.
 *
 * Nothing here carries picture data, positions or names; never blocks; a failing write is ignored (the journal functions say whether it worked). */

#ifndef DCC_AP_JOURNAL
#define DCC_AP_JOURNAL "/persistence/mst2-eu-ap.dat"
#endif
#ifndef DCC_AP_LOG
#define DCC_AP_LOG "/persistence/mst2-eu-ap.log"
#endif
#define DCC_AP_LOG_OLD DCC_AP_LOG ".1"
#define DCC_AP_RECORD 19u
#define DCC_AP_STRIKES_MAX 2u
#define DCC_AP_HEAL 5u            /* the strikes digit from here to 9: good connections in a row at a lowered cap (AID2 build) */
#define DCC_AP_STABLE_MS 15000u
#define DCC_AP_LOG_LIMIT 6000
#define DCC_AP_LOG_HARD 12000
#define DCC_AP_LOG_RESERVE 400   /* only the PROTECTION TRIPPED line may go beyond DCC_AP_LOG_HARD, by this much */
#define DCC_AP_LEVEL_OFF 'X'
#ifndef DCC_AP_START_LEVEL   /* the host test of the rung mechanics defines '0' */
#define DCC_AP_START_LEVEL '3'   /* beta.22: a fresh install starts at the top level at once (no more rungs 0..2); two bad attempts in a row still take it down */
#endif
#define DCC_AP_TOP_LEVEL '3'

struct dcc_ap_state {
    char level;        /* '0'..'3' or 'X' */
    char cap;          /* '0'..'3' */
    unsigned strikes;  /* 0..9 */
    unsigned open;     /* 0 or 1 */
    unsigned starts;   /* 0..99 */
};

static inline unsigned dcc_ap_check(const char *text, unsigned length)
{
    unsigned h = 0xA5A5u, i;   /* another start value than dcc_boot_check(): the two files cannot be mistaken for each other */
    for (i = 0; i < length; ++i) h = (h * 31u + (unsigned char)text[i]) & 0xFFFFu;
    return h;
}

/* out must hold DCC_AP_RECORD + 1 bytes; returns DCC_AP_RECORD */
static inline unsigned dcc_ap_format(char *out, const struct dcc_ap_state *s)
{
    static const char hex[] = "0123456789ABCDEF";
    unsigned strikes = s->strikes > 9u ? 9u : s->strikes, starts = s->starts > 99u ? 99u : s->starts, h;
    out[0] = 'A'; out[1] = '1'; out[2] = ' ';
    out[3] = s->level; out[4] = ' ';
    out[5] = s->cap; out[6] = ' ';
    out[7] = (char)('0' + strikes); out[8] = ' ';
    out[9] = s->open ? '1' : '0'; out[10] = ' ';
    out[11] = (char)('0' + starts / 10u); out[12] = (char)('0' + starts % 10u); out[13] = ' ';
    h = dcc_ap_check(out, 14u);
    out[14] = hex[(h >> 12) & 15u]; out[15] = hex[(h >> 8) & 15u]; out[16] = hex[(h >> 4) & 15u]; out[17] = hex[h & 15u];
    out[18] = '\n'; out[19] = 0;
    return DCC_AP_RECORD;
}

/* 1 = valid record */
static inline int dcc_ap_parse(const char *text, unsigned length, struct dcc_ap_state *s)
{
    char again[DCC_AP_RECORD + 1];
    struct dcc_ap_state t;
    unsigned i;
    if (length != DCC_AP_RECORD) return 0;
    if (text[0] != 'A' || text[1] != '1' || text[2] != ' ' || text[4] != ' ' || text[6] != ' ' || text[8] != ' ' || text[10] != ' ' ||
        text[13] != ' ' || text[18] != '\n') return 0;
    if ((text[3] < '0' || text[3] > DCC_AP_TOP_LEVEL) && text[3] != DCC_AP_LEVEL_OFF) return 0;
    if (text[5] < '0' || text[5] > DCC_AP_TOP_LEVEL) return 0;
    if (text[7] < '0' || text[7] > '9' || (text[9] != '0' && text[9] != '1') || text[11] < '0' || text[11] > '9' || text[12] < '0' || text[12] > '9') return 0;
    t.level = text[3];
    t.cap = text[5];
    t.strikes = (unsigned)(text[7] - '0');
    t.open = (unsigned)(text[9] - '0');
    t.starts = (unsigned)(text[11] - '0') * 10u + (unsigned)(text[12] - '0');
    dcc_ap_format(again, &t);
    for (i = 0; i < DCC_AP_RECORD; ++i) if (again[i] != text[i]) return 0;
    *s = t;
    return 1;
}

/* the state of a fresh install: the first connection runs at level '0' (the hooks only watch, every answer stays the stock one), promotion may reach '3' */
static inline void dcc_ap_fresh(struct dcc_ap_state *s)
{
    s->level = DCC_AP_START_LEVEL; s->cap = DCC_AP_TOP_LEVEL; s->strikes = 0; s->open = 0; s->starts = 0;
}

/* 1 = valid record, 0 = file there but not a valid record, -1 = no file / not readable */
static inline int dcc_ap_load(struct dcc_ap_state *s)
{
    char buf[DCC_AP_RECORD + 4];
    int fd = open(DCC_AP_JOURNAL, O_RDONLY);
    int n;
    if (fd < 0) return -1;
    n = (int)read(fd, buf, sizeof(buf));
    close(fd);
    if (n <= 0) return 0;
    return dcc_ap_parse(buf, (unsigned)n, s);
}

/* 1 = written, (flushed when sync = 1) and read back identically. sync = 0 (beta.26) is for the callers that must not wait for the partition (the hooks in the
 * stack thread of the phone's connection): the record is written and read back as before, the flush follows at once from another thread (dcc_ap_run_flush). */
static inline int dcc_ap_store_ex(const struct dcc_ap_state *s, int sync)
{
    char text[DCC_AP_RECORD + 1];
    struct dcc_ap_state back;
    int fd, ok;
    dcc_ap_format(text, s);
    fd = open(DCC_AP_JOURNAL, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 0;
    ok = write(fd, text, DCC_AP_RECORD) == (ssize_t)DCC_AP_RECORD;
    if (ok && sync && fsync(fd) != 0) ok = 0;
    if (close(fd) != 0) ok = 0;
    if (!ok) return 0;
    return dcc_ap_load(&back) == 1 && back.level == s->level && back.cap == s->cap && back.strikes == s->strikes &&
           back.open == s->open && back.starts == s->starts;
}

/* 1 = written, flushed and read back identically */
static inline int dcc_ap_store(const struct dcc_ap_state *s)
{
    return dcc_ap_store_ex(s, 1);
}

/* Flushes an existing file to the partition (fsync on a write-only descriptor; nothing is created, truncated or changed). 1 = flushed, 0 = no such file or the
 * flush failed. */
static inline int dcc_ap_sync_file(const char *path)
{
    int fd = open(path, O_WRONLY);
    int ok;
    if (fd < 0) return 0;
    ok = fsync(fd) == 0;
    if (close(fd) != 0) ok = 0;
    return ok;
}

/* One more bad attempt in a row. A count of good connections (the digits from DCC_AP_HEAL on) ends with it. */
static inline void dcc_ap_strike(struct dcc_ap_state *s)
{
    if (s->level != DCC_AP_LEVEL_OFF && s->strikes >= DCC_AP_HEAL) s->strikes = 0;
    s->strikes = s->strikes < 9u ? s->strikes + 1u : 9u;
}

/* DCC_AP_STRIKES_MAX strikes: one level down ('0' goes to 'X'), the cap follows, the strikes start again. 1 = the level went down. */
static inline int dcc_ap_apply(struct dcc_ap_state *s)
{
    if (s->level == DCC_AP_LEVEL_OFF || s->strikes < DCC_AP_STRIKES_MAX) return 0;
    s->strikes = 0;
    if (s->level == '0') { s->level = DCC_AP_LEVEL_OFF; s->cap = '0'; }
    else { s->level = (char)(s->level - 1); s->cap = s->level; }
    return 1;
}

/* A process starts with the hooks and has read the state. Returns bit 0 = the journal said "open" (the last attempt never ended: one strike),
 * bit 1 = the strike took the level down. Counts the start. */
static inline unsigned dcc_ap_start(struct dcc_ap_state *s)
{
    unsigned r = 0;
    if (s->open) {
        s->open = 0;
        dcc_ap_strike(s);
        r |= 1u;
        if (dcc_ap_apply(s)) r |= 2u;
    }
    s->starts = (s->starts + 1u) % 100u;
    return r;
}

static inline void dcc_ap_begin(struct dcc_ap_state *s)
{
    s->open = 1;
}

/* The attempt ended well. 1 = the level went one up (for the next connection). Below the top and at the cap the good ones are counted (digits 5 to 9); the one after
 * that lifts cap and level by one, with one strike already on it: a single bad attempt there leads straight back down. */
static inline int dcc_ap_good(struct dcc_ap_state *s)
{
    int up = 0;
    s->open = 0;
    if (s->level != DCC_AP_LEVEL_OFF && s->level == s->cap && s->cap < DCC_AP_TOP_LEVEL) {
        if (s->strikes < DCC_AP_HEAL) s->strikes = DCC_AP_HEAL;
        else if (s->strikes < 9u) ++s->strikes;
        else { s->cap = (char)(s->cap + 1); s->level = s->cap; s->strikes = DCC_AP_STRIKES_MAX - 1u; up = 1; }
        return up;
    }
    s->strikes = 0;
    if (s->level != DCC_AP_LEVEL_OFF && s->level < s->cap) { s->level = (char)(s->level + 1); up = 1; }
    return up;
}

/* The attempt ended badly (the phone ended the connection too soon). 1 = the level went down. */
static inline int dcc_ap_bad(struct dcc_ap_state *s)
{
    s->open = 0;
    dcc_ap_strike(s);
    return dcc_ap_apply(s);
}

/* The verdict on a connection: 1 = good (it stayed up long enough), 0 = bad (it ended sooner), -1 = cannot be told yet (still running, not long enough).
 * Times are the radio's monotonic milliseconds, only differences count. */
static inline int dcc_ap_judge(uint32_t start_ms, uint32_t now_ms, int ended)
{
    if ((uint32_t)(now_ms - start_ms) >= DCC_AP_STABLE_MS) return 1;
    return ended ? 0 : -1;
}

/* Called once at the start of a process: a log that has grown past DCC_AP_LOG_LIMIT is moved to ".1" (the older one is replaced). */
static inline void dcc_ap_log_rotate(void)
{
    off_t end;
    int fd = open(DCC_AP_LOG, O_RDONLY);
    if (fd < 0) return;
    end = lseek(fd, 0, SEEK_END);
    close(fd);
    if (end <= DCC_AP_LOG_LIMIT) return;
    if (rename(DCC_AP_LOG, DCC_AP_LOG_OLD) != 0) {   /* no rename: start the file again rather than let it grow */
        fd = open(DCC_AP_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) close(fd);
    }
}

/* Appends one line while the file is shorter than limit bytes. sync = 1: flushed to the partition (fsync) before returning. */
static inline void dcc_ap_log_to(const struct dcc_ap_state *s, uint32_t ms, const char *text, int have_number, uint32_t number, int sync, int limit)
{
    char line[200];
    unsigned n = 0;
    int fd;
    off_t end;
    line[n++] = 's';
    n = dcc_stage_number(line, sizeof(line), n, s->starts);
    n = dcc_stage_text(line, sizeof(line), n, " t=");
    n = dcc_stage_number(line, sizeof(line), n, ms);
    n = dcc_stage_text(line, sizeof(line), n, " L");
    line[n++] = s->level;
    line[n++] = ' ';
    n = dcc_stage_text(line, sizeof(line) - 16u, n, text);   /* room is kept for a blank, ten digits and the line end */
    if (have_number) { line[n++] = ' '; n = dcc_stage_number(line, sizeof(line), n, number); }
    line[n++] = '\n';
    if (!dcc_debug_on()) return;
    fd = open(DCC_AP_LOG, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return;
    end = lseek(fd, 0, SEEK_END);
    if (end >= 0 && end < limit) {
        (void)write(fd, line, n);
        if (sync) (void)fsync(fd);
    }
    close(fd);
}

/* Appends one line. sync = 1: flushed to the partition (fsync) before returning. */
static inline void dcc_ap_log(const struct dcc_ap_state *s, uint32_t ms, const char *text, int have_number, uint32_t number, int sync)
{
    dcc_ap_log_to(s, ms, text, have_number, number, sync, DCC_AP_LOG_HARD);
}

/* The line of a tripped ladder (see the texts below): allowed a small reserve beyond the hard limit. A following line with sync = 1 flushes it too
 * (same file), so a caller that writes one right after does not need sync here. */
static inline void dcc_ap_log_trip(const struct dcc_ap_state *s, uint32_t ms, const char *text, int sync)
{
    dcc_ap_log_to(s, ms, text, 0, 0, sync, DCC_AP_LOG_HARD + DCC_AP_LOG_RESERVE);
}

/* beta.25: the texts of the PROTECTION TRIPPED line of the ladder. */
#define DCC_AP_TRIP_DOWN "PROTECTION TRIPPED: CarPlay hooks off from the next connection on (ladder level X): two bad attempts in a row, reinstall or rearm file ends it"
#define DCC_AP_TRIP_START_OPEN "PROTECTION TRIPPED: CarPlay hooks off (ladder level X): the last attempt never ended and was the second strike, reinstall or rearm file ends it"
#define DCC_AP_TRIP_START_STORED "PROTECTION TRIPPED: CarPlay hooks stay off (ladder level X from an earlier connection), reinstall or rearm file ends it"

/* After dcc_ap_run_start(): NULL when the ladder does not stand at 'X', else the text of the one line this process writes. bits = what dcc_ap_start() said. */
static inline const char *dcc_ap_trip_start_text(unsigned bits, const struct dcc_ap_state *s)
{
    if (s->level != DCC_AP_LEVEL_OFF) return NULL;
    return (bits & 2u) ? DCC_AP_TRIP_START_OPEN : DCC_AP_TRIP_START_STORED;
}

/* ---- what one process knows about its connections (the part that runs in the hooks) ---- */

struct dcc_ap_run {
    struct dcc_ap_state st;   /* the journal as this process knows it */
    int ok;                   /* the journal could be stored: attempts are recorded and the levels apply */
    volatile char level;      /* the level the running connection acts at: '0'..'3', or 'X' (not set yet, or off) */
    volatile int begun;       /* 1 from the first hook of a connection until the TearDown of the whole session */
    volatile int ready;       /* the level of this connection is set (a second hook of the same connection waits for it) */
    volatile int open;        /* an attempt is open in the journal */
    volatile int done;        /* the whole session was torn down; the attempt is judged at the next chance */
    volatile int lock;        /* one thread judges at a time */
    uint32_t start_ms, end_ms;
    uint32_t good, bad, up, down, store_fail, begins, seconds, unfinished;
    /* beta.26: the hooks run in the stack thread of the phone's connection and must not wait for the flash. defer = 1: the journal is written and read back at once
     * but not flushed (no fsync); sync_due says a flush is owed, and the caller does it from another thread right after (dcc_ap_run_flush). The order is
     * unchanged: the journal says "open" (in the file, visible to every later start of the process) BEFORE the answer is changed; what is delayed is only the
     * flush to the partition, by the time a thread needs to start. A reset of the radio inside that moment can lose the mark; a crash of the process cannot. */
    volatile int defer;
    volatile int sync_due;
};

#define DCC_AP_GOOD 1u            /* flags of a judgement */
#define DCC_AP_BAD 2u
#define DCC_AP_UP 4u              /* the level for the next connection went up / down */
#define DCC_AP_DOWN 8u
#define DCC_AP_STORE_FAILED 16u   /* the journal could not be written: from now on no records and no levels */

/* After a judgement (DCC_AP_* flags): 1 = this judgement took the level down to 'X', the caller writes DCC_AP_TRIP_DOWN, once. A judgement that
 * does not lower the level, or lowers it to 1..3, is not a trip. */
static inline int dcc_ap_tripped_by(unsigned flags, const struct dcc_ap_state *s)
{
    return (flags & DCC_AP_DOWN) != 0 && s->level == DCC_AP_LEVEL_OFF;
}

static inline void dcc_ap_run_init(struct dcc_ap_run *r)
{
    memset(r, 0, sizeof(*r));
    r->level = DCC_AP_LEVEL_OFF;
}

/* Once per process, before the hooks are installed: reads the journal, counts this start (an attempt that is still "open" in it never ended: one
 * strike), stores the result. *read_result = what dcc_ap_load() said, *start_result = the bits of dcc_ap_start(). Returns 1 = the hooks may be
 * installed. No usable journal (it can be neither read nor written, r->ok is 0): 0 as well. Without the journal nothing limits the damage of a bad
 * level, so the hooks stay out and the radio runs stock CarPlay (the state of beta.16). */
static inline int dcc_ap_run_start(struct dcc_ap_run *r, int *read_result, unsigned *start_result)
{
    int rc;
    unsigned bits;
    dcc_ap_log_rotate();
    rc = dcc_ap_load(&r->st);
    if (rc != 1) dcc_ap_fresh(&r->st);
    bits = dcc_ap_start(&r->st);
    r->ok = dcc_ap_store(&r->st);
    *read_result = rc;
    *start_result = bits;
    if (!r->ok) { ++r->store_fail; return 0; }
    r->unfinished = (bits & 1u) ? 1u : 0u;
    return r->st.level != DCC_AP_LEVEL_OFF;
}

/* The journal of the running process: with the flush now (defer = 0) or owed (defer = 1). 1 = written and read back. */
static inline int dcc_ap_run_store(struct dcc_ap_run *r)
{
    int ok = dcc_ap_store_ex(&r->st, r->defer ? 0 : 1);
    if (ok && r->defer) r->sync_due = 1;
    return ok;
}

/* The flush that dcc_ap_run_store() owes (defer = 1). 0 = nothing was owed, 1 = flushed, -1 = the flush failed: the journal is treated like one that cannot
 * be written (r->ok = 0: no more levels or records, the running connection stays as it is). Called from a thread that may wait. */
static inline int dcc_ap_run_flush(struct dcc_ap_run *r)
{
    if (!r->sync_due) return 0;
    r->sync_due = 0;
    __sync_synchronize();
    if (dcc_ap_sync_file(DCC_AP_JOURNAL)) return 1;
    ++r->store_fail;
    r->ok = 0;
    return -1;
}

/* Judges the running attempt with the lock already taken. */
static inline unsigned dcc_ap_run_judge_locked(struct dcc_ap_run *r, uint32_t now)
{
    unsigned flags = 0;
    __sync_synchronize();
    if (r->open) {
        uint32_t until = r->done ? r->end_ms : now;
        int verdict = dcc_ap_judge(r->start_ms, until, r->done);
        if (verdict >= 0) {
            r->seconds = (uint32_t)(until - r->start_ms) / 1000u;
            if (verdict) { flags |= DCC_AP_GOOD; ++r->good; if (dcc_ap_good(&r->st)) { flags |= DCC_AP_UP; ++r->up; } }
            else { flags |= DCC_AP_BAD; ++r->bad; if (dcc_ap_bad(&r->st)) { flags |= DCC_AP_DOWN; ++r->down; } }
            r->open = 0;
            if (!dcc_ap_run_store(r)) { flags |= DCC_AP_STORE_FAILED; ++r->store_fail; r->ok = 0; }
        }
    }
    return flags;
}

/* The attempt is judged if it can be: a connection that stayed up long enough is good, one that ended sooner is bad, one that still runs and is
 * not old enough is left alone. Returns DCC_AP_* flags, 0 = nothing was judged (nothing open, another thread is deciding, not decidable yet). */
static inline unsigned dcc_ap_run_judge(struct dcc_ap_run *r, uint32_t now)
{
    unsigned flags;
    if (!r->open) return 0;
    if (__sync_lock_test_and_set(&r->lock, 1)) return 0;
    flags = dcc_ap_run_judge_locked(r, now);
    __sync_lock_release(&r->lock);
    return flags;
}

/* The first hook of a connection (/info or SETUP). Returns 1 = this call began the connection: r->level is set and the journal says "open" before
 * anything is changed; *judged = the flags of the attempt before it if that one had to be judged now. Returns 0 = another hook of the same
 * connection began it (this call has waited for the result, at most half a second). */
static inline int dcc_ap_run_begin(struct dcc_ap_run *r, uint32_t now, unsigned *judged)
{
    unsigned waited;
    *judged = 0;
    if (__sync_lock_test_and_set(&r->begun, 1)) {
        for (waited = 0; waited < 500u && !r->ready; ++waited) delay(1);
        return 0;
    }
    if (r->open) {   /* the last connection ended without a TearDown of the whole session that we saw: it ends now */
        for (waited = 0; waited < 500u; ++waited) {
            if (!__sync_lock_test_and_set(&r->lock, 1)) {
                if (!r->done) { r->done = 1; r->end_ms = now; }
                *judged = dcc_ap_run_judge_locked(r, now);
                __sync_lock_release(&r->lock);
                break;
            }
            delay(1);
        }
    }
    r->done = 0;
    r->start_ms = now;
    ++r->begins;
    r->level = r->ok ? r->st.level : '0';
    if (r->ok && r->level != DCC_AP_LEVEL_OFF) {
        dcc_ap_begin(&r->st);
        if (dcc_ap_run_store(r)) { __sync_synchronize(); r->open = 1; }
        else { r->st.open = 0; r->ok = 0; ++r->store_fail; r->level = '0'; }
    }
    r->ready = 1;
    return 1;
}

/* TearDown of the whole session: the connection is over. Returns the flags of the judgement (0 if it could not be made now because another thread is
 * deciding: that thread, or the next connection, finishes it). */
static inline unsigned dcc_ap_run_end(struct dcc_ap_run *r, uint32_t now)
{
    unsigned flags;
    if (!r->begun) return 0;
    r->end_ms = now;
    r->done = 1;
    flags = dcc_ap_run_judge(r, now);
    r->ready = 0;
    __sync_lock_release(&r->begun);
    return flags;
}

/* 1 = the hooks change answers at this level (1 to 3); 0 = they pass everything through (level 0, off, or no journal) */
static inline int dcc_ap_run_acts(const struct dcc_ap_run *r)
{
    return r->level >= '1' && r->level <= DCC_AP_TOP_LEVEL;
}

/* 1 = the 0x5200 sender may send (levels 2 and 3) */
static inline int dcc_ap_run_sender(const struct dcc_ap_run *r)
{
    return r->level == '2' || r->level == '3';
}

#endif
