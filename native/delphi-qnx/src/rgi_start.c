/* Sender for "StartRouteGuidanceUpdate" (iAP2 message 0x5200), runs inside the CarPlay process (libmst2_eu_airplay.so).
 *
 * Why: the iPhone sends route guidance (0x5201/0x5202/0x5204) only AFTER the car has sent 0x5200. Announcing the IDs in iap2.cfg and
 * offering the "Instrument Cluster" component in the identification (libmst2_eu_ipod.so) is not enough; the stock Delphi driver never
 * sends it either. The TechniSat project perkthefox/mst2-cluster-nav does exactly this from its SAL process.
 *
 * How (Delphi P0879D, read from the firmware of the radio): /bin/CarPlay imports
 * libiap2client.so.1 and calls iap2_connect(<fixed path>, 0). iap2_raw_msg_send (0x16e8) sends the frame to mm-ipod with MsgSendv
 * type 0x3000. We open a short-lived client of our own, send one 12-byte frame, disconnect. The path /dev/ipod0 is the string the
 * CarPlay binary contains; that this exact string is passed at the call sites was not resolved down to the address.
 *
 * WHEN (this part is new): the request is sent once per iAP2 session, but not before the stock driver has sent its first
 * LocationInformation (0xFFFB) to the phone in that session. It then asks five times, 2 s apart, and after that once per 30 s, until a valid
 * 0x52xx message has arrived. The relay (relay.c, in mm-ipod) reads the decoded iAP2 log and tells us through two small RAM files:
 *   /dev/shmem/mst2-eu-rgi-loc      "1" as soon as a "[FFFB] LocationInformation" line was seen in the log of the running session, else "0"
 *   /dev/shmem/mst2-eu-rgi-session  the number of the running session (decimal, from 1); a new number means a new session
 * A new session number resets the attempt counter and the time base, so every session is asked afresh (before, the counter belonged to the
 * CarPlay process: after 10 tries the later sessions of that process were only asked every 30 s). If the loc file never says "1" (the
 * relay is older, or the radio sends no location at all), the request goes out anyway RGI_LOC_WAIT_MS after the start of the session
 * (counter loc_fallback_used), so the sender can never be blocked for good.
 * Evidence: [read from public reference projects, facts only] a 0x5200 sent before the first location update, or into a stalled link,
 * gets no answer until the phone is plugged in again; they send it after the first location update and retry 10 times, 2 s apart, then
 * once per 30 s. The 5 quick tries here (RGI_FAST_TRIES) are an own value. [measured in the car, earlier runs] the first request followed the first location update in three runs and went out before
 * it in one; answers came in only one of the four runs. That this timing is the cause of the silence in the other runs is UNPROVEN (a
 * route that was not running on the phone, or the second display stream, are not excluded): this part removes one candidate, no more.
 *
 * Safety:
 *  - Sends only while the ipod hook says "offered" (/dev/shmem/mst2-eu-rgi-ready). After a rejection the hook writes "omitted", before
 *    the first identification "pending": then nothing is sent.
 *  - Stops as soon as the relay marks the first valid 0x52xx as seen (/dev/shmem/mst2-eu-rgi-seen = "1").
 *  - Sends only while the CarPlay hook has written "1" into /dev/shmem/mst2-eu-rgi-send (beta.18: level 2 and up of the attempt journal, see
 *    dcc_ap.h; the hook writes "0" for every connection that runs at a lower level, and the file does not exist before the first connection).
 *  - A file /dev/shmem/mst2-eu-rgi-nosend switches the sender off (RAM only, gone after a restart); so does the kill switch (dcc_guard_killed).
 *  - The switch of the whole arrow chain, /dev/shmem/mst2-eu-feat-arrows (RAM only): a first character '0' means OFF, anything else, an empty
 *    file or no file means ON (dcc_switch.h). While it is OFF no 0x5200 is sent (as with nosend; counter switch_off_active in the file of the part
 *    "rgisend"); when it goes back ON the sender goes on where the cadence of the session stands. The file is read at most once per second
 *    (one open, one read of one byte, one close), never inside a hook, never blocking.
 *  - Everything runs in its own thread; every function pointer is checked before use. The only writes are small RAM files (the log, the
 *    event log and the counter file /dev/shmem/mst2-eu-stage-rgisend.txt); nothing is written to /persistence.
 *  - The decisions live in rgi_start_decide(): a function of the file contents, the clock and its own state. It never sends and never
 *    touches a file, so test/rgi_start_host.c can run it with any inputs. rgi_start_step() reads the files and does the I/O.
 *  - A change of the session (or of "seen" from 1 back to 0) is a restart: in that tick nothing is sent, the next tick looks at fresh
 *    file contents. That also covers the instant in which the relay has written the new session number but not yet the new loc value,
 *    and a read of a file that was caught in the middle of a rewrite. */
#include "dcc_qnx.h"
#include "dcc_resolve.h"
#include "dcc_guard.h"
#include "dcc_stage.h"
#include "dcc_switch.h"

#define RGI_READY "/dev/shmem/mst2-eu-rgi-ready"
#define RGI_SEEN "/dev/shmem/mst2-eu-rgi-seen"
#define RGI_LOC "/dev/shmem/mst2-eu-rgi-loc"
#define RGI_SESSION "/dev/shmem/mst2-eu-rgi-session"
#define RGI_NOSEND "/dev/shmem/mst2-eu-rgi-nosend"
#define RGI_ARROWS "/dev/shmem/mst2-eu-feat-arrows"
#define RGI_PERMIT "/dev/shmem/mst2-eu-rgi-send"
#define RGI_LOG "/dev/shmem/mst2-eu-rgi.log"
#define RGI_CLIENT_LIB "libiap2client.so.1"
#define RGI_DEVICE "/dev/ipod0"
#define RGI_LOG_LIMIT 3000
#define RGI_TICK_MS 500u

/* The timing, in one place (the host test checks every value). A try is made at the start, then FAST_TRIES - 1 more at FAST_GAP_MS; the gap after
 * the FAST_TRIES-th try is SLOW_GAP_MS. LOC_WAIT_MS counts from the start of the session as the sender noticed it. */
#define RGI_LOC_WAIT_MS 20000ul
#define RGI_FAST_TRIES 5u
#define RGI_FAST_GAP_MS 2000ul
#define RGI_SLOW_GAP_MS 30000ul
/* The shared event log (7000 bytes, dcc_stage.h) and the guard log (3000 bytes) are small: this thread writes at most this many lines of each
 * kind in the life of the process, so a long drive with many sessions can not push the other parts' lines out. */
#define RGI_EVENT_BUDGET 20u
#define RGI_NOTE_BUDGET 12u

typedef struct {
    void *(*connect_client)(const char *, int);
    int (*raw_send)(void *, const void *, unsigned);
    int (*disconnect_client)(void *);
} RgiStartOps;

/* What the files said in this tick (filled by rgi_start_step, or by a test). */
typedef struct {
    int blocked;                /* nosend file present or kill switch */
    int arrows_off;             /* the arrow switch file starts with '0' (read at most once per second, see rgi_arrows_off) */
    int permit;                 /* RGI_PERMIT starts with "1" */
    int offered;                /* RGI_READY starts with "offered" */
    int seen;                   /* RGI_SEEN starts with "1": the phone already answered */
    int loc;                    /* RGI_LOC starts with "1": the stock location update was sent to the phone in this session */
    unsigned long session;      /* RGI_SESSION as a number; 0 = file missing, empty or not a number */
} RgiStartInputs;

typedef struct {
    /* cadence of the current session */
    unsigned attempts;          /* tries since the start of the session (a try that failed counts as well) */
    unsigned long last_ms;      /* time of the last try */
    int was_seen;               /* "seen" was 1 in an earlier tick */
    /* session and location wait */
    int session_known;          /* the first tick has happened */
    unsigned long session;      /* number of the session we act on (0 = none was ever announced) */
    unsigned long session_ms;   /* time base of the location wait: when this session began for us */
    int released;               /* the location wait is over in this session (loc seen, or the fallback) */
    /* counters, written to /dev/shmem/mst2-eu-stage-rgisend.txt */
    uint32_t tx_total;          /* frames really sent (all sessions) */
    uint32_t tx_in_session;     /* frames really sent since the start of the current session */
    uint32_t tx_failed;         /* tries that failed (connect or raw send) */
    uint32_t wait_loc_active;   /* 1 while the sender is held back only by the location wait */
    uint32_t loc_fallback_used; /* sessions in which the wait ended by time and not by the location update */
    uint32_t sessions_seen;     /* session numbers (> 0) the sender has acted on */
    uint32_t loc_wait_last_ms;  /* how long the last location wait lasted until the request was released */
    DccSwitch sw;               /* the arrow switch: when it was read last, and what it said */
    uint32_t switch_off_active; /* 1 while the arrow switch holds the sender back */
    uint32_t switch_changes;    /* how often the arrow switch changed (the first reading counts when it says OFF) */
    int dirty;                  /* counters changed since the last write */
    unsigned events_left;
    unsigned notes_left;
} RgiStartState;

/* Flags of rgi_start_decide(). */
#define RGI_D_SEND 0x01u        /* a try is due now */
#define RGI_D_NEW_SESSION 0x02u /* a session number was noticed (the first one, or a different one) */
#define RGI_D_RESTART 0x04u     /* "seen" went back to 0 in the same session: the phone has to be asked again */
#define RGI_D_LOC 0x08u         /* the location wait ended because the location update was seen */
#define RGI_D_FALLBACK 0x10u    /* the location wait ended because RGI_LOC_WAIT_MS passed */
#define RGI_D_SWITCH 0x20u      /* the arrow switch changed (state->switch_off_active says to what) */

/* iAP2 control frame: 0x4040, length 12, message 0x5200, one parameter (id 0, 6 bytes): component 0x0010 (our component). Unchanged. */
static const uint8_t rgi_start_frame[12] = {0x40, 0x40, 0x00, 0x0c, 0x52, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x10};

static void rgi_start_state_init(RgiStartState *state)
{
    state->attempts = 0;
    state->last_ms = 0;
    state->was_seen = 0;
    state->session_known = 0;
    state->session = 0;
    state->session_ms = 0;
    state->released = 0;
    state->tx_total = 0;
    state->tx_in_session = 0;
    state->tx_failed = 0;
    state->wait_loc_active = 0;
    state->loc_fallback_used = 0;
    state->sessions_seen = 0;
    state->loc_wait_last_ms = 0;
    dcc_switch_init(&state->sw);
    state->switch_off_active = 0;
    state->switch_changes = 0;
    state->dirty = 1;           /* the counter file is written once at the first tick, so it shows that the sender runs */
    state->events_left = RGI_EVENT_BUDGET;
    state->notes_left = RGI_NOTE_BUDGET;
}

static void rgi_note(RgiStartState *state, const char *text)
{
    int fd;
    off_t end;
    if (!state->notes_left) return;
    state->notes_left--;
    if (!dcc_debug_on()) return;
    fd = open(RGI_LOG, O_WRONLY | O_CREAT, 0666);
    if (fd < 0) return;
    end = lseek(fd, 0, SEEK_END);
    if (end > RGI_LOG_LIMIT) {
        close(fd);
        fd = open(RGI_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd < 0) return;
    }
    write(fd, text, strlen(text));
    close(fd);
}

static void rgi_event(RgiStartState *state, const char *text, uint32_t number)
{
    if (!state->events_left) return;
    state->events_left--;
    dcc_stage_event("rgisend", dcc_stage_ms(), text, 1, number);
}

/* Does the file exist and start with the given text? */
static int rgi_file_starts(const char *path, const char *text)
{
    char buffer[16];
    int fd = open(path, O_RDONLY), ok = 1;
    ssize_t n;
    size_t i, want = strlen(text);
    if (fd < 0) return 0;
    n = read(fd, buffer, sizeof(buffer));
    close(fd);
    if (n < 0 || (size_t)n < want) return 0;
    for (i = 0; i < want; ++i)
        if (buffer[i] != text[i]) ok = 0;
    return ok;
}

static int rgi_file_exists(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    close(fd);
    return 1;
}

/* The decimal number at the start of a small file ("3\n" is 3). A missing or empty file, text that does not start with a digit and more than
 * nine digits all read as 0. */
static unsigned long rgi_file_number(const char *path)
{
    char buffer[16];
    int fd = open(path, O_RDONLY);
    ssize_t n, i;
    unsigned long value = 0;
    unsigned digits = 0;
    if (fd < 0) return 0;
    n = read(fd, buffer, sizeof(buffer));
    close(fd);
    if (n <= 0) return 0;
    for (i = 0; i < n && buffer[i] >= '0' && buffer[i] <= '9'; ++i) {
        if (++digits > 9u) return 0;
        value = value * 10ul + (unsigned long)(buffer[i] - '0');
    }
    return value;
}

/* The first byte of a small file: 0..255, DCC_SWITCH_MISSING (no file, or empty), DCC_SWITCH_ERROR (a read failed). */
static int rgi_file_first(const char *path)
{
    char c;
    int fd = open(path, O_RDONLY);
    ssize_t n;
    if (fd < 0) return DCC_SWITCH_MISSING;
    n = read(fd, &c, 1);
    close(fd);
    if (n < 0) return DCC_SWITCH_ERROR;
    return n == 0 ? DCC_SWITCH_MISSING : (unsigned char)c;
}

/* The arrow switch, read when it is due (dcc_switch.h: at most once per DCC_SWITCH_PERIOD_MS of the sender's clock). now_ms only needs to grow. */
static int rgi_arrows_off(RgiStartState *state, unsigned long now_ms)
{
    uint32_t now = (uint32_t)now_ms;
    if (dcc_switch_due(&state->sw, now)) (void)dcc_switch_note(&state->sw, now, rgi_file_first(RGI_ARROWS));
    return state->sw.off;
}

static void rgi_start_wait(RgiStartState *state, uint32_t active)
{
    if (state->wait_loc_active != active) {
        state->wait_loc_active = active;
        state->dirty = 1;
    }
}

/* A new session (or a new identification inside the same session number): ask afresh. */
static void rgi_start_restart(RgiStartState *state, unsigned long now_ms)
{
    state->attempts = 0;
    state->last_ms = 0;
    state->session_ms = now_ms;
    state->released = 0;
    state->tx_in_session = 0;
    state->dirty = 1;
}

/* The decision of one tick. Pure apart from the state: no file, no clock, no send. now_ms only needs to grow. Returns RGI_D_* flags; RGI_D_SEND
 * means a try is due now (the attempt counter and the time of the try are already updated). */
static unsigned rgi_start_decide(RgiStartState *state, const RgiStartInputs *in, unsigned long now_ms)
{
    unsigned flags = 0;
    int restarted = 0;
    unsigned long interval, waited;

    /* The session first, whatever the gates below say: the time base is the start of the session, not the moment the permit arrived.
     * The first number we see is adopted (no restart: there is no earlier session of ours). A different non-zero number is a new session.
     * 0 (the file is missing or was caught while being rewritten) never ends a session that has a number. */
    if (!state->session_known) {
        state->session_known = 1;
        state->session = in->session;
        state->session_ms = now_ms;
        state->dirty = 1;
        if (in->session) {
            state->sessions_seen++;
            flags |= RGI_D_NEW_SESSION;
        }
    } else if (in->session && in->session != state->session) {
        state->session = in->session;
        state->sessions_seen++;
        rgi_start_restart(state, now_ms);
        restarted = 1;
        flags |= RGI_D_NEW_SESSION;
    }

    /* The arrow switch is shown whatever the gates below say. */
    if ((uint32_t)(in->arrows_off != 0) != state->switch_off_active) {
        state->switch_off_active = in->arrows_off != 0;
        state->switch_changes++;
        state->dirty = 1;
        flags |= RGI_D_SWITCH;
    }

    if (in->seen) {             /* the phone answered: done for this session */
        state->was_seen = 1;
        rgi_start_wait(state, 0);
        return flags;
    }
    if (state->was_seen) {      /* the phone has to be asked again (new identification) */
        state->was_seen = 0;
        if (!restarted) {
            rgi_start_restart(state, now_ms);
            restarted = 1;
            flags |= RGI_D_RESTART;
        }
    }

    if (in->blocked || in->arrows_off || !in->permit || !in->offered) {
        rgi_start_wait(state, 0);
        return flags;
    }

    if (!state->released) {
        waited = now_ms - state->session_ms;
        if (restarted) {        /* not in the tick of a restart: the next tick reads the files again */
            rgi_start_wait(state, 1);
            return flags;
        }
        if (in->loc) {
            flags |= RGI_D_LOC;
        } else if (waited >= RGI_LOC_WAIT_MS) {
            flags |= RGI_D_FALLBACK;
            state->loc_fallback_used++;
        } else {
            rgi_start_wait(state, 1);
            return flags;
        }
        state->released = 1;
        state->loc_wait_last_ms = (uint32_t)waited;
        state->dirty = 1;
        rgi_start_wait(state, 0);
    }

    interval = state->attempts < RGI_FAST_TRIES ? RGI_FAST_GAP_MS : RGI_SLOW_GAP_MS;
    if (state->attempts && now_ms - state->last_ms < interval) return flags;
    state->last_ms = now_ms;
    state->attempts++;
    return flags | RGI_D_SEND;
}

/* The counter file of the "rgisend" part (dcc_stage.h format). Written when something changed, never more often than once per tick. */
static void rgi_start_flush(RgiStartState *state)
{
    struct dcc_stage_item items[10];
    unsigned n = 0;
#define RGI_ITEM(label, val) do { items[n].name = (label); items[n].value = (uint32_t)(val); ++n; } while (0)
    RGI_ITEM("tx_5200_total", state->tx_total);
    RGI_ITEM("tx_5200_in_session", state->tx_in_session);
    RGI_ITEM("wait_loc_active", state->wait_loc_active);
    RGI_ITEM("loc_fallback_used", state->loc_fallback_used);
    RGI_ITEM("sessions_seen", state->sessions_seen);
    RGI_ITEM("session_no", state->session);
    RGI_ITEM("tx_5200_failed", state->tx_failed);
    RGI_ITEM("loc_wait_last_ms", state->loc_wait_last_ms);
    RGI_ITEM("switch_off_active", state->switch_off_active);
    RGI_ITEM("switch_changes", state->switch_changes);
#undef RGI_ITEM
    dcc_stage_write("rgisend", dcc_stage_ms(), items, n);
    state->dirty = 0;
}

/* One step. now_ms only needs to grow; it is counted from the thread's own ticks (so it never runs ahead of the real time: a late tick only
 * makes the fallback a little later, never earlier). Returns 1 when a frame was sent. */
static int rgi_start_step(RgiStartState *state, unsigned long now_ms, const RgiStartOps *ops)
{
    RgiStartInputs in;
    unsigned flags, attempt;
    int result, sent = 0;
    void *client;
    if (!state || !ops || !ops->connect_client || !ops->raw_send || !ops->disconnect_client) return 0;
    in.blocked = rgi_file_exists(RGI_NOSEND) || dcc_guard_killed();
    in.arrows_off = rgi_arrows_off(state, now_ms);
    in.permit = rgi_file_starts(RGI_PERMIT, "1");
    in.offered = rgi_file_starts(RGI_READY, "offered");
    /* The order of the reads matters. Expected order of the relay's writes for a new session: loc "0", the session number, seen "0". Read in the
     * order seen, loc, session, a new session is then either seen completely or the session number gives it away (restart tick). With another
     * order on the relay's side, a stale loc "1" can be read in a window of microseconds: one request goes out a little early, as before. */
    in.seen = rgi_file_starts(RGI_SEEN, "1");
    in.loc = rgi_file_starts(RGI_LOC, "1");
    in.session = rgi_file_number(RGI_SESSION);

    flags = rgi_start_decide(state, &in, now_ms);

    if (flags & RGI_D_NEW_SESSION) rgi_event(state, "0x5200 sender: iAP2 session noticed, session", (uint32_t)state->session);
    if (flags & RGI_D_RESTART) rgi_event(state, "0x5200 sender: route messages gone (new identification), asking again, session", (uint32_t)state->session);
    if (flags & RGI_D_LOC) rgi_event(state, "0x5200 sender: stock location update seen, waited ms", state->loc_wait_last_ms);
    if (flags & RGI_D_FALLBACK) rgi_event(state, "0x5200 sender: no stock location update, asking anyway after the wait, waited ms", state->loc_wait_last_ms);
    if ((flags & RGI_D_SWITCH) && state->switch_changes <= 4u)   /* only the first changes: the shared event log is small */
        rgi_event(state, state->switch_off_active ? "0x5200 sender: arrow switch OFF (file mst2-eu-feat-arrows starts with 0), nothing is sent, change no"
                                                  : "0x5200 sender: arrow switch ON again, change no", state->switch_changes);

    if (flags & RGI_D_SEND) {
        attempt = state->attempts;
        client = ops->connect_client(RGI_DEVICE, 0);
        if (!client) {
            state->tx_failed++;
            if (attempt == 1 || attempt == RGI_FAST_TRIES || attempt == 10) rgi_event(state, "0x5200: iap2_connect failed, attempt", attempt);
            if (attempt <= 3 || attempt == 10) rgi_note(state, "0x5200: iap2_connect failed, will retry\n");
        } else {
            result = ops->raw_send(client, rgi_start_frame, (unsigned)sizeof(rgi_start_frame));
            (void)ops->disconnect_client(client);
            if (result < 0) {
                state->tx_failed++;
            } else {
                state->tx_total++;
                state->tx_in_session++;
                sent = 1;
            }
            if (attempt == 1 || attempt == RGI_FAST_TRIES || attempt == 10 || attempt == 30)
                rgi_event(state, result < 0 ? "0x5200 start request: raw send failed, attempt" : "0x5200 start request sent to the phone, attempt", attempt);
            if (attempt <= 3 || attempt == 10)
                rgi_note(state, result < 0 ? "0x5200: raw send failed, will retry\n" : "0x5200 sent through the stock iAP2 client\n");
        }
        state->dirty = 1;
    }
    if (state->dirty) rgi_start_flush(state);
    return sent;
}

static void *rgi_start_thread(void *unused)
{
    RgiStartOps ops;
    RgiStartState state;
    unsigned long now = 0;
    void *library = NULL;
    int resolved = 0;
    (void)unused;
    rgi_start_state_init(&state);
    ops.connect_client = NULL;
    ops.raw_send = NULL;
    ops.disconnect_client = NULL;
    for (;;) {
        delay(RGI_TICK_MS);
        now += RGI_TICK_MS;
        if (!resolved) {
            /* Resolve only after the ipod hook offered its component: never during process start-up. */
            if (!rgi_file_starts(RGI_READY, "offered")) continue;
            library = dlopen(RGI_CLIENT_LIB, RTLD_LAZY);
            if (library) {
                ops.connect_client = (void *(*)(const char *, int))dlsym(library, "iap2_connect");
                ops.raw_send = (int (*)(void *, const void *, unsigned))dlsym(library, "iap2_raw_msg_send");
                ops.disconnect_client = (int (*)(void *))dlsym(library, "iap2_disconnect");
            }
            if (!ops.connect_client || !ops.raw_send || !ops.disconnect_client) {
                rgi_note(&state, "0x5200: libiap2client functions not found; sender off\n");
                return NULL;
            }
            resolved = 1;
        }
        (void)rgi_start_step(&state, now, &ops);
    }
    return NULL;
}

void dcc_rgi_start_init(void)
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, rgi_start_thread, NULL) == 0) (void)pthread_detach(thread);
}
