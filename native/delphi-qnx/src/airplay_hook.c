#include "dcc_airplay_night.h"
#include "dcc_alt111_ingress.h"
#include "dcc_altctl.h"
#include "dcc_ap.h"
#include "dcc_display.h"
#include "dcc_aid.h"
#include "dcc_info_schema.h"
#include "dcc_got_hook.h"
#include "dcc_guard.h"
#include "dcc_mapurl.h"
#include "dcc_zoom.h"
#include "dcc_mainscale.h"
#include "dcc_viewarea.h"
#include "dcc_playkey.h"
#include "dcc_night.h"
#include "dcc_appear.h"
#include "dcc_colour.h"
#include "dcc_silence.h"
#include "dcc_phone_sps.h"
#include "dcc_qnx.h"
#include "dcc_ratelimit.h"
#include "dcc_resolve.h"
#include "dcc_runtime_hook.h"
#include "dcc_setup_id.h"
#include "dcc_stage.h"

typedef void *AirPlayReceiverSessionRef;

#define CF_UTF8 0x08000100u
#define STREAM_ALT 111
#define AF_INET_VALUE 2
#define AF_INET6_VALUE 24   /* QNX 6.5 <sys/socket.h> */
#define SESSION_PEER_FAMILY_OFFSET 73   /* sa_family of the session's peer address; the stock code reads this byte before every ServerSocketOpen (measured in libAirPlay.so of P0879D) */
#define EAGAIN_VALUE 11
#define EINTR_VALUE 4
#define SOCK_STREAM_VALUE 1
#define IPPROTO_TCP_VALUE 6
#define ALT_PORT 7001
#define ALT_BUFFER 65536   /* beta.22: the stock-like 64 KiB of the working Delphi system (before: 512 KiB) */

typedef CFDictionaryRef (*server_info_fn)(AirPlayReceiverSessionRef, CFArrayRef,
                                          uint8_t *, OSStatus *);
typedef OSStatus (*setup_fn)(AirPlayReceiverSessionRef, CFDictionaryRef,
                             CFDictionaryRef *);
typedef void (*teardown_fn)(AirPlayReceiverSessionRef, CFDictionaryRef,
                            OSStatus, Boolean *);
typedef OSStatus (*cbc_init_fn)(void *, const uint8_t *, const uint8_t *, Boolean);
typedef OSStatus (*server_socket_fn)(int, int, int, int, int *, int, int *);
typedef OSStatus (*platform_control_fn)(AirPlayReceiverSessionRef, uint32_t, CFStringRef, CFTypeRef, CFDictionaryRef, CFDictionaryRef *);
typedef void (*command_done_fn)(OSStatus, CFDictionaryRef, void *);
typedef OSStatus (*send_command_fn)(AirPlayReceiverSessionRef, CFDictionaryRef, command_done_fn, void *);
typedef OSStatus (*night_mode_fn)(AirPlayReceiverSessionRef, uint32_t, command_done_fn, void *);   /* AirPlayReceiverSessionSetNightMode(session, Boolean night, completion, context) */

static struct dcc_airplay_hook_target exact;
static server_info_fn stock_server_info;
static setup_fn stock_setup;
static teardown_fn stock_teardown;
static cbc_init_fn stock_cbc_init;
static server_socket_fn server_socket_open;
static platform_control_fn stock_platform_control;
static send_command_fn send_command;
static night_mode_fn stock_night_mode;

static CFStringRef (*cf_string)(void *, const char *, uint32_t);
static void (*cf_release)(CFTypeRef);
static CFTypeRef (*cf_dict_get)(CFDictionaryRef, CFTypeRef);
static void (*cf_dict_set)(CFMutableDictionaryRef, CFTypeRef, CFTypeRef);
static int64_t (*cf_dict_get_i64)(CFDictionaryRef, CFTypeRef, OSStatus *);
static void (*cf_dict_set_i64)(CFMutableDictionaryRef, CFTypeRef, int64_t);
static void (*cf_dict_remove)(CFMutableDictionaryRef, CFTypeRef);
static CFIndex (*cf_dict_count)(CFDictionaryRef);
static void (*cf_dict_pairs)(CFDictionaryRef, const void **, const void **);
static CFMutableDictionaryRef (*cf_dict_new)(void *, CFIndex, const void *, const void *);
static CFIndex (*cf_array_count)(CFArrayRef);
static CFTypeRef (*cf_array_get)(CFArrayRef, CFIndex);
static void (*cf_array_append)(CFMutableArrayRef, CFTypeRef);
static CFMutableArrayRef (*cf_array_new)(void *, CFIndex, const void *);
static CFMutableArrayRef (*cf_array_copy)(void *, CFIndex, CFArrayRef);
static CFTypeRef (*cf_retain)(CFTypeRef);
static Boolean (*cf_string_get)(CFStringRef, char *, CFIndex, uint32_t);
static CFTypeRef (*cf_data_new)(void *, const uint8_t *, CFIndex);      /* these three are optional: without them the buttons of the radio stay as they are */
static const uint8_t *(*cf_data_bytes)(CFTypeRef);
static CFIndex (*cf_data_length)(CFTypeRef);
static const void *dict_key_callbacks;
static const void *dict_value_callbacks;
static const void *array_callbacks;

/* /info schema: A = the one inherited from the US fork (clone of display 0 with eight keys removed, see add_display), B = the one of
 * perkthefox/mst2-cluster-nav, C = the one of 1mikew/mst2-altscreen-carplay. beta.18: ONE schema per connection, and it is A.
 * beta.17 tried C, B, A one after the other on a radio for the first time and the connection broke; which of the three did it was never found out.
 * Further sources point to A, so it is the default; B and C stay for tests: the RAM file SCHEMA_FILE, if its first character is a/b/c (written by
 * hand over Telnet; read at every /info and SETUP, so removing it switches back), wins. No schema rotates by itself any more: what happens after a
 * failed connection is decided by the levels of dcc_ap.h (back to the stock answers, never to another description). */
#define SCHEMA_FILE "/dev/shmem/mst2-eu-rgi-infoschema"
#define URL_FILE "/dev/shmem/mst2-eu-rgi-url"
#define CLUSTER_UUID "b7e6c5a0-2222-4000-8000-000000000002"
#define URL_BASE "maps:/car/instrumentcluster"
#define URL_MAP "maps:/car/instrumentcluster/map"
#define URL_CARD "maps:/car/instrumentcluster/instructioncard"
/* The numbers of the display offered to the phone (pixels, millimetres, safe area, frame rate) are not fixed in the code any more (beta.26): disp holds them, the
 * standard (dcc_display.h) unless the file mst2-eu-display.conf says otherwise; it is read at every /info (display_load). The ceiling of the frame rate
 * is derived as the working Delphi system does: a value from 1 to 19 stays, anything else becomes 20 (dcc_alt111_offer_fps); the same number goes to
 * dcc_alt111_ingress_set_fps(). Before: 25 (beta.18), 30 (A and C before that). */
static struct dcc_display disp_wide;   /* 0.5.1.12: the second view area for the wide view of the cluster (dcc_viewarea.h) */
static int disp_wide_on;               /* this connection was told two view areas */
static struct dcc_display disp = { 1010u, 376u, 244u, 91u, 365u, 46u, 280u, 280u, 20u };   /* = dcc_display_default(); the init and every /info set it again */
#define CLUSTER_MAX_FPS dcc_alt111_offer_fps((int)disp.fps)
static const CFTypeRef *cf_true;
static const CFTypeRef *cf_false;
static DccCfApi cf_api;
static const char *const suggest_urls[3] = { URL_BASE, URL_MAP, URL_CARD };
static uint32_t schema_now;
static const char *alt_url_now = URL_BASE;

static char first_char_of(const char *path)
{
    char c = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    if (read(fd, &c, 1) != 1) c = 0;
    close(fd);
    return c;
}

/* 0 = no file (or another first character), 1 = A, 2 = B, 3 = C */
static uint32_t schema_file(void)
{
    char c = first_char_of(SCHEMA_FILE);
    return (c == 'a' || c == 'A') ? 1u : (c == 'b' || c == 'B') ? 2u : (c == 'c' || c == 'C') ? 3u : 0u;
}

static uint32_t pick_schema(void)
{
    uint32_t file = schema_file();
    return file ? file : 1u;
}

/* The URL the display starts with and showUI names: C uses the base URL (the reference's default), A and B the map URL they always used.
 * The RAM file URL_FILE (b = base, m = map, c = instruction card) overrides it. */
static const char *url_for(uint32_t schema)
{
    char c = first_char_of(URL_FILE);
    if (c == 'b' || c == 'B') return URL_BASE;
    if (c == 'm' || c == 'M') return URL_MAP;
    if (c == 'c' || c == 'C') return URL_CARD;
    return schema == 3u ? URL_BASE : URL_MAP;
}

/* Level 3: what the second display shows is chosen by parameters of its URL (see dcc_mapurl.h): map or instruction cards, showETA, showSpeedLimit,
 * maneuverLayout. Their effect on the phone is measured only in other vehicles. The values come from option files, one per option, read from a RAM file
 * (/dev/shmem/mst2-eu-<name>) first and from a persistent copy (/extbin/apps/mst2-eu-carplay-maps/<name>) second: cards.mode, eta.mode, speedlimit.mode,
 * layout.mode (the older names keep working); carplay.cluster starting with "off" = the second display is not offered at all. Read at every /info and every
 * DCC_MAPURL_POLL_MS while a session runs: a change builds the URL again and sends it to the phone with requestUI. The RAM file DCC_MAPURL_SWITCH (first
 * character 0) stops all of it: the URL is then the plain one of URL_FILE / url_for(). The card view is the default (the reference behaviour); cards.mode = m
 * gives the map. The card view can lower the phone's frame rate a lot (measured by other projects). */
static char url_buffer[2][200];
static char url_live[200];          /* written by the controller thread only */
static unsigned url_flip;
static struct dcc_urlwatch urlwatch;
static uint32_t st_mode_auto;   /* 0.5.2.10: 1 = the menu row "Map view" says automatic */
static uint32_t st_mode_cards, st_mode_eta, st_mode_speed, st_mode_layout, st_mode_word, st_mode_built, st_mode_off_info, st_mode_off_setup, st_mode_polls;
static uint32_t st_mode_switch_off;

/* beta.25: what the HMI is told about the URL the second display was offered: the RAM file DCC_MAPURL_INSTRUCTIONS_FILE holds "native" for the map form
 * (.../map) and "carplay" for everything else. Written when the answer to /info is built (always: a new connection is a new situation, the file may be gone)
 * and when the option files change the URL (only when the word changed). A failed write is counted and nothing else happens. */
#define NO_DISPLAY_URL DCC_MAPURL_BASE "/map"   /* no display offered: the phone draws no cards, the same word as for the map alone */
static int instr_state = -1;           /* -1 nothing written yet, 0 "carplay", 1 "native" */
static uint32_t st_instr_writes, st_instr_errors, st_instr_native;
static void instructions_write(const char *url, int force)
{
    const char *word = dcc_mapurl_instructions_word(url);
    int state = dcc_mapurl_is_map(url) ? 1 : 0;
    size_t n = strlen(word);
    int fd;
    if (!force && state == instr_state) return;
    instr_state = state;
    st_instr_native = (uint32_t)state;
    fd = open(DCC_MAPURL_INSTRUCTIONS_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) { ++st_instr_errors; return; }
    if (write(fd, word, n) != (ssize_t)n) ++st_instr_errors; else ++st_instr_writes;
    close(fd);
}

/* the content (up to cap bytes) of a file; -1 = no such file, 0 = empty */
static int read_text(const char *path, char *buf, unsigned cap)
{
    int fd = open(path, O_RDONLY);
    ssize_t n;
    if (fd < 0) return -1;
    n = read(fd, buf, cap);
    close(fd);
    return n < 0 ? 0 : (int)n;
}

/* one option: the RAM file first (even if its content is not understood), else the persistent copy; -1 = neither exists */
static int read_option(const char *name, char *buf, unsigned cap)
{
    char path[96];
    unsigned n = dcc_stage_text(path, sizeof(path), 0, DCC_MAPURL_RAM);
    int got;
    n = dcc_stage_text(path, sizeof(path), n, name);
    path[n] = 0;
    got = read_text(path, buf, cap);
    if (got >= 0) return got;
    n = dcc_stage_text(path, sizeof(path), 0, DCC_MAPURL_DIR);
    n = dcc_stage_text(path, sizeof(path), n, name);
    path[n] = 0;
    return read_text(path, buf, cap);
}

static void read_modes(struct dcc_mapmode *m)
{
    char t[8];
    int n;
    dcc_mapurl_default(m);
    n = read_option("cards.mode", t, sizeof(t));
    st_mode_auto = 0;
    if (n > 0) {
        char c = dcc_mapurl_parse_cards(t, (unsigned)n);
        if (c) m->cards = c;
        else if (dcc_mapurl_parse_auto(t, (unsigned)n)) {   /* 0.5.2.10: "auto": what the HMI bundle says right now (RAM only), the cards without it */
            st_mode_auto = 1;
            m->cards = 'c';
            n = read_text(DCC_MAPURL_RAM "cards.auto", t, sizeof(t));
            if (n > 0 && dcc_mapurl_parse_cards(t, (unsigned)n) == 'm') m->cards = 'm';
        }
    }
    n = read_option("eta.mode", t, sizeof(t));
    if (n > 0) { int f = dcc_mapurl_parse_flag(t, (unsigned)n); if (f >= 0) m->eta = (uint32_t)f; }
    /* 0.5.2.9: the speed limit sign of the phone is not offered any more (the radio and the car show their own): the file speedlimit.mode of an earlier
     * version is not read, m->speed stays 0 and every URL says showSpeedLimit=no */
    if (dcc_display_none(first_char_of(DCC_DISPLAY_SIDE_FILE))) { m->cards = 'm'; st_mode_auto = 0; }   /* 0.5.3.21: "Display position: Off" = the map alone */
    /* 0.5.3.22: the row "Instruction position" left the menu (its Left / Right are choices of "Display position" now): layout.mode of an earlier version
     * is not read, the instruction stays at the top of the area */
    dcc_mapurl_settle(m);
}

static void note_modes(const struct dcc_mapmode *m)
{
    st_mode_cards = m->cards == 'c' ? 1u : 0u;
    st_mode_eta = m->eta;
    st_mode_speed = m->speed;
    st_mode_layout = m->layout == 'l' ? 1u : m->layout == 'r' ? 2u : 0u;
    st_mode_word = dcc_mapurl_word(m);
}

/* 1 = carplay.cluster says off: the second display is not offered */
static int cluster_off(void)
{
    char t[8];
    int n = read_option("carplay.cluster", t, sizeof(t));
    return n > 0 && dcc_mapurl_cluster_off(t, (unsigned)n);
}

/* a RAM switch file: no file = on; a file = on unless its first character is 0 (the same rule as the night switch) */
static int appear_wanted(void)
{
    char c = 0;
    int fd = open(DCC_APPEAR_FILE, O_RDONLY);
    int have = 0;
    if (fd >= 0) { have = read(fd, &c, 1) == 1; close(fd); }
    return dcc_appear_wanted(have, c);
}

static int switch_on(const char *path)
{
    char c = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return dcc_night_switch(0, 0);
    if (read(fd, &c, 1) != 1) c = 0;
    close(fd);
    return dcc_night_switch(1, c);
}

static int url_overridden(void)
{
    char c = first_char_of(URL_FILE);
    return c == 'b' || c == 'B' || c == 'm' || c == 'M' || c == 'c' || c == 'C';
}

/* beta.26: the numbers of the display offered to the phone (dcc_display.h). The file mst2-eu-display.conf is looked for in four places, the first one that exists
 * decides (even when it is refused: then the standard applies, never a half-read file); it is read at every /info, so a change takes effect with the next
 * connection. State words of st_disp_state: 0 no file (the standard), 1 file applied, 100 + status the file was refused (dcc_display.h DCC_DISPLAY_*). */
static void air_event(uint32_t ms, const char *text, int have_number, uint32_t number);
static uint32_t st_disp_direct;   /* beta.38: 1 = the menu switch "picture directly" was on when the numbers were chosen (the rate of the 10.25" cluster goes by it) */
static uint32_t st_view_areas_told;   /* 0.5.1.12: answers that named the second view area */
static uint32_t st_disp_side;   /* 0.5.2.4: 0 = automatic, else the letter of the chosen position (108 l, 112 p, 114 r) */
static uint32_t st_mainscale_percent = 100u, st_mainscale_done, st_mainscale_failed, st_mainscale_mm_w, st_mainscale_mm_h;   /* 0.5.2.3: display scaling of the main screen */
static uint32_t st_disp_kind;   /* the cluster the numbers without a file were chosen for: 0 = not known yet (12.3" numbers), 1 = 12.3", 2 = 10.25" */
static uint32_t st_disp_loads, st_disp_source, st_disp_state, st_disp_line, st_disp_keys, st_disp_last_state, st_disp_last_source, st_disp_last_sig;

static int display_read(char *text, unsigned capacity, uint32_t *source)
{
    static const char *const paths[4] = { DCC_DISPLAY_FILE_RAM, DCC_DISPLAY_FILE_SD1, DCC_DISPLAY_FILE_SD0, DCC_DISPLAY_FILE_KEEP };
    unsigned i;
    for (i = 0; i < 4u; ++i) {
        int n = read_text(paths[i], text, capacity);
        if (n >= 0) { *source = i + 1u; return n; }
    }
    return -1;
}

/* a number that changes when any of the offered numbers does (to log a change once, not every connection) */
static uint32_t display_signature(void)
{
    return disp.width * 7u + disp.height * 13u + disp.mm_w * 31u + disp.mm_h * 61u + disp.safe_x * 101u + disp.safe_y * 211u + disp.safe_w * 307u + disp.safe_h * 401u + disp.fps * 503u;
}

/* Loads the numbers; returns 1 when they are worth a log line (one of the first three connections, or something changed since the last one). */
static int display_load(void)
{
    static char text[DCC_DISPLAY_MAX_BYTES + 8];
    struct dcc_display_result r;
    uint32_t source = 0, top = 0, bottom_rows = 0;
    int n, news, own_top = 0, own_bottom = 0;
    char side = first_char_of(DCC_DISPLAY_SIDE_FILE);   /* 0.5.2.4: l, p or r = the displays of the phone left, in the middle or right (dcc_display_side) */
    ++st_disp_loads;
    {   /* beta.49: the upper edge chosen in the menu (dcc_display_top); "auto" or no file = the rule of the sign below */
        char t[8];
        int fd = open(DCC_DISPLAY_TOP_FILE, O_RDONLY);
        if (fd >= 0) {
            int got = (int)read(fd, t, sizeof(t));
            close(fd);
            if (got > 0) own_top = dcc_display_top_read(t, (size_t)got, &top);
        }
        fd = open(DCC_DISPLAY_BOTTOM_FILE, O_RDONLY);      /* 0.5.1.10: the lower edge chosen in the menu (dcc_display_bottom) */
        if (fd >= 0) {
            int got = (int)read(fd, t, sizeof(t));
            close(fd);
            if (got > 0) own_bottom = dcc_display_top_read(t, (size_t)got, &bottom_rows);
        }
    }
    st_disp_kind = dcc_aid_read();
    {   /* beta.36: without a file the numbers of the cluster in this car; beta.38: the rate goes by the way of the picture (menu switch "direct") */
        int fd = open("/dev/shmem/mst2-eu-feat-direct", O_RDONLY);
        if (fd >= 0) close(fd);
        st_disp_direct = fd >= 0 ? 1u : 0u;
        dcc_display_for(&disp, st_disp_kind, fd >= 0);
    }
    /* 0.5.2.8: the switch of the speed limit sign moves no edge any more (was: row 108 on the 12.3" cluster, dcc_display.h) */
    st_disp_state = 0; st_disp_line = 0; st_disp_keys = 0; st_disp_source = 0;
    r.status = DCC_DISPLAY_OK; r.safe = 0;
    n = display_read(text, sizeof(text), &source);
    if (n >= 0) {
        st_disp_source = source;
        dcc_display_parse_for(text, (size_t)n, &disp, &r, st_disp_kind);   /* on any error disp keeps the standard */
        if (r.status != DCC_DISPLAY_OK) {
            st_disp_state = 100u + (uint32_t)r.status;
            st_disp_line = r.error_line;
        } else {
            st_disp_state = 1u;
            st_disp_keys = r.keys;
        }
    }
    if (own_top && !(n >= 0 && r.status == DCC_DISPLAY_OK && r.safe)) (void)dcc_display_top(&disp, top);   /* a file with its own safe_* keys decides */
    if (own_bottom && !(n >= 0 && r.status == DCC_DISPLAY_OK && r.safe)) (void)dcc_display_bottom(&disp, bottom_rows);
    st_disp_side = 0;
    if (!(n >= 0 && r.status == DCC_DISPLAY_OK && r.safe) && dcc_display_side(&disp, st_disp_kind, side)) st_disp_side = (uint32_t)side;
    /* 0.5.3.20: 10.25 inch without a choice: the window between the dials (dcc_display_between); recorded as 'b' */
    else if (!(n >= 0 && r.status == DCC_DISPLAY_OK && r.safe) && dcc_display_between(&disp, st_disp_kind)) st_disp_side = (uint32_t)'b';
    /* 0.5.1.12: a second area for the wide view of the cluster. 0.5.2.16: on every radio, but only when the cluster has named its view (dcc_viewarea_allowed());
     * a radio whose cluster says nothing tells the phone what it told before */
    disp_wide_on = dcc_viewarea_allowed(first_char_of(DCC_VIEWAREA_SWITCH), first_char_of(DCC_VIEWAREA_CAR_FILE)) && dcc_display_wide(&disp, st_disp_kind, &disp_wide);
    news = st_disp_loads <= 3u || st_disp_state != st_disp_last_state || st_disp_source != st_disp_last_source || display_signature() != st_disp_last_sig;
    if (news) {
        if (st_disp_state >= 100u) {
            air_event(dcc_stage_ms(), "display file mst2-eu-display.conf REFUSED (the standard numbers are used), status", 1, st_disp_state - 100u);
            if (st_disp_line) air_event(dcc_stage_ms(), "display file: first error in line", 1, st_disp_line);
        } else if (st_disp_state == 1u) {
            air_event(dcc_stage_ms(), "display file mst2-eu-display.conf applied, keys", 1, st_disp_keys);
        }
    }
    st_disp_last_state = st_disp_state;
    st_disp_last_source = st_disp_source;
    st_disp_last_sig = display_signature();
    return news;
}

/* one line of the numbers offered to the phone: pixels, millimetres, safe area, frame rate */
static void display_note(void)
{
    char text[128];
    unsigned n = 0;
#define PUT(label, v) do { n = dcc_stage_text(text, sizeof(text), n, label); n = dcc_stage_number(text, sizeof(text), n, (uint32_t)(v)); } while (0)
    n = dcc_stage_text(text, sizeof(text), n, "display offered:");
    PUT(" px=", disp.width); PUT("x", disp.height); PUT(" mm=", disp.mm_w); PUT("x", disp.mm_h);
    PUT(" safe=", disp.safe_x); PUT(",", disp.safe_y); PUT(",", disp.safe_w); PUT(",", disp.safe_h); PUT(" fps=", CLUSTER_MAX_FPS);
#undef PUT
    text[n] = 0;
    air_event(dcc_stage_ms(), text, 0, 0);
}

/* the URL for the option files into the next of the two buffers; NULL = it could not be built */
static const char *url_from_modes(uint32_t *word)
{
    struct dcc_mapmode m;
    char *out = url_buffer[(url_flip++) & 1u];   /* two buffers: the controller thread may still read the one of the last connection */
    read_modes(&m);
    note_modes(&m);
    ++st_mode_built;
    if (!dcc_mapurl_build(&m, out, sizeof(url_buffer[0]))) return NULL;
    if (word) *word = dcc_mapurl_word(&m);
    return out;
}

static volatile int enabled;
static int guarded;                 /* the guard let this part start */
static volatile int sender_started;  /* the 0x5200 sender starts with the first phone, not in DT_INIT */
static void start_sender_once(void);
static volatile int receiver_stop;
static int listen_fd = -1;
static int client_fd = -1;
static pthread_t receiver_worker;
static int receiver_started;
static uint8_t master_key[16];
static int master_valid;
static uint64_t receive_ms;
static volatile uint32_t recv_connected;   /* the phone has connected to the stream port of the current receiver */

/* Diagnosis counters (beta.15, see dcc_stage.h): what this part saw, step by step. Written to /dev/shmem/mst2-eu-stage-airplay.txt. */
static uint32_t st_setup_alt_bad_id;   /* beta.25: SETUP held stream 111 but its streamConnectionID was missing, unreadable or 0 */
static uint32_t st_info, st_info_added, st_setup, st_setup_alt, st_recv_ok, st_recv_fail, st_fail_code, st_accept, st_reads, st_end;
static uint32_t st_key_at_setup, st_conn_id, st_killed;
/* beta.16: how the hooks were installed. st_attempts = tries to bind the target, st_res_via = how the first symbol was found (see struct dcc_airplay_resolve_info),
 * st_res_code/index/delta/word0/word1 = reason of the LAST failed check (struct dcc_airplay_resolve_info), st_cf_missing = see resolve_cf. */
static uint32_t cf_missing;   /* 1-based number of the first CoreFoundation symbol that was not found (0 = none), see resolve_cf() */
static uint32_t st_attempts, st_res_via, st_res_code, st_res_index, st_res_delta, st_res_word0, st_res_word1;
/* beta.17: how every hook was installed (index 0 = ServerInfo, 1 = Setup, 2 = TearDown). Layer 1 = the GOT slot of the PLT stub (data only, see
 * dcc_got_hook.h), layer 2 = the code patch of the function's first two words (only for a hook that layer 1 could not do, see dcc_runtime_hook.h).
 * The masks have one bit per hook. st_via_* count the calls that really arrived through each layer: the proof of which layer works. */
static uint32_t hg_step[3], hg_value[3], hg_err[3], hg_kind[3];
static uint32_t hp_step[3], hp_err[3], hp_flags[3], hp_sync[3];
static uint32_t got_mask, patch_mask, st_via_got, st_via_patch, st_slots_changed;
/* beta.17: the fourth hook (PlatformControl, GOT layer only), which schema was offered, TearDown, and the controller of the second display. */
static uint32_t hg_step3, hg_value3, hg_err3, hg_kind3;
static uint32_t st_schema_info[4], st_schema_alt[4];
static uint32_t st_td_full, st_td_alt, st_td_alt_only, st_td_stripped;
static uint32_t st_pc_calls, st_pc_suggest, st_pc_forced, st_pc_status;
static uint32_t st_ctl_started, st_ctl_fail;
static struct dcc_altctl ctl;   /* the controller of the second display (see below); its recovery counters are part of the diagnosis */
static uint32_t st_show_sent, st_show_refused, st_show_ok, st_show_failed, st_show_status;
static uint32_t st_key_sent, st_key_refused, st_key_ok, st_key_failed, st_key_status;
/* Night mode of the second display (dcc_night.h), the rate limiter of the receiver (dcc_ratelimit.h), and the commands the controller sends besides those of
 * dcc_altctl.h (setNightMode, requestUI for a changed URL): one at a time, each given up after DCC_ALTCTL_PENDING_MS. */
static struct dcc_night night;
static struct dcc_appear appear;               /* AID2 build: light or dark for the map of the second display, apart from setNightMode (dcc_appear.h) */
static uint32_t st_appear_display;
static struct dcc_colour colour;               /* AID2 build: the colour test of the menu (dcc_colour.h) */
static uint32_t colour_form;                   /* the form in which this connection was offered the display */
static int colour_want;                         /* the menu says "test" (looked at once a second) */
static int colour_wait;                        /* the action of the test whose answer is awaited */
static char colour_file[] = DCC_COLOUR_PICTURE;
static int appear_on = 0;
static struct dcc_night radio_night;           /* AID2 build: what the radio itself says; `night` holds the value that counts (night_decide()) */
static uint32_t st_night_by, st_night_told, st_night_shown, st_night_display, st_night_car, st_night_car_told;
static struct dcc_silence silence;             /* AID2 build: is a picture that stands still lost? (dcc_silence.h) */
static uint32_t st_silence_file;
static uint32_t st_night_nocf, st_night_unreadable, st_night_norm, st_night_switch_off, st_night_events;
/* beta.25: the fifth hook, AirPlayReceiverSessionSetNightMode (dcc_airplay_night.h), GOT layer only, in the slot of the CarPlay program. Bit 4 of the mask. */
static struct dcc_night_hook_target night_target;
static struct dcc_night_resolve_info night_res;
static uint32_t hg_step_n, hg_value_n, hg_err_n, hg_kind_n;
static uint32_t st_night_hook_calls, st_night_hook_off, st_night_hook_events, st_night_hook_changes, st_night_hook_last;
static struct dcc_rate rate;
/* AID2 build: the zoom keys of the steering wheel for the phone's map (dcc_zoom.h) */
static struct dcc_zoom zoom;
static struct dcc_viewarea viewarea;   /* 0.5.1.12: the second view area for the wide view of the cluster (dcc_viewarea.h) */
static char view_car;                  /* first character of DCC_VIEWAREA_CAR_FILE, read once a second */
static char zoom_mode = 'n';
static uint32_t st_zoom_last;
/* AID2 build: play and pause for the phone (dcc_playkey.h) */
static struct dcc_playkey playkey;
static char playkey_uuid[64];                 /* the button device whose descriptor was changed in the last /info; empty = none */
static uint32_t st_playkey_info, st_playkey_unlike, st_playkey_nocf, st_playkey_off;
static volatile uint32_t extra_busy;
static uint32_t extra_sent_at;
/* beta.18: the levels and the attempt journal (dcc_ap.h). run.level is the level the running connection acts at: '0' the answers stay the stock ones,
 * '1' schema A + second display, '2' + sender, '3' + map options, 'X' nothing (not set yet, or off). */
#define RGI_PERMIT "/dev/shmem/mst2-eu-rgi-send"   /* "1" while the 0x5200 sender may send (rgi_start.c reads it) */
static struct dcc_ap_run run = { .level = DCC_AP_LEVEL_OFF };
static volatile int watch_started;
static uint32_t ap_fallback_ms, st_ap_watch_fail, st_fail_detail, st_family, st_accept_waits, st_read_waits;
/* beta.26: the stream of the phone as its first picture showed it (dcc_phone_sps.h), the requestUI the receiver thread sends itself, and the flushes of the journal
 * and the log that are done by a thread of their own (see "deferred flush" below) */
static uint32_t st_ph_logged, st_ph_profile, st_ph_flags, st_ph_level, st_ph_width, st_ph_height, st_ph_refs, st_ph_unreadable, st_ph_noconfig;
static uint32_t st_show_direct, st_show_direct_late, st_show_direct_skipped;
static uint32_t st_flush_threads, st_flush_inline, st_flush_failed, st_flush_runs;
static uint32_t level_number(char level) { return level == DCC_AP_LEVEL_OFF ? 9u : (uint32_t)(level - '0'); }
/* st_fail_code: 1 no master key captured, 2 ServerSocketOpen missing, 3 ingress begin failed (crypto functions or slot), 4 socket open failed,
 * 5 thread start failed. st_end: 1 accept failed, 2 phone closed the stream, 3 read error, 4 parser refused data. */

static void stage_flush(void)
{
    struct dcc_alt111_stats g;
    struct dcc_stage_item items[300];
    unsigned n = 0;
#define ITEM(label, val) do { if (n < sizeof(items) / sizeof(items[0])) { items[n].name = (label); items[n].value = (uint32_t)(val); ++n; } } while (0)   /* bounded since beta.25 */
    dcc_alt111_ingress_stats(&g);
    ITEM("hook_enabled", enabled);
    ITEM("info_calls", st_info);
    ITEM("info_with_display", st_info_added);
    ITEM("setup_calls", st_setup);
    ITEM("setup_with_alt_stream", st_setup_alt);
    ITEM("instructions_native", st_instr_native);   /* beta.25: 1 = the offered URL is the map form, the file /dev/shmem/mst2-eu-instructions says "native" */
    ITEM("instructions_writes", st_instr_writes);
    ITEM("instructions_errors", st_instr_errors);
    ITEM("setup_alt_bad_id", st_setup_alt_bad_id);   /* beta.25: stream 111 present, its ID unusable (0 or unreadable) */
    ITEM("master_key_at_setup", st_key_at_setup);
    ITEM("stream_connection_id_low", st_conn_id);
    ITEM("receiver_started", st_recv_ok);
    ITEM("receiver_failed", st_recv_fail);
    ITEM("receiver_family", st_family);   /* beta.19/21: socket family of the stream port (2 IPv4, 24 IPv6) */
    ITEM("receiver_fail_detail", st_fail_detail);   /* beta.19: bit mask of the exact reason when the code is 3 (see alt111_ingress.c) */
    ITEM("receiver_accept_waits", st_accept_waits);   /* beta.21: accept() calls that found no phone yet (the stream port is not blocking) */
    ITEM("receiver_read_waits", st_read_waits);
    ITEM("receiver_fail_code", st_fail_code);
    ITEM("killed_during_setup", st_killed);
    ITEM("hook_attempts", st_attempts);
    ITEM("hook_resolve_via", st_res_via);
    ITEM("hook_resolve_code", st_res_code);
    ITEM("hook_resolve_index", st_res_index);
    ITEM("hook_resolve_delta", st_res_delta);
    ITEM("hook_resolve_word0", st_res_word0);
    ITEM("hook_resolve_word1", st_res_word1);
    ITEM("hook_cf_missing", cf_missing);
    ITEM("hook_got_mask", got_mask);
    ITEM("hook_patch_mask", patch_mask);
    ITEM("hook_calls_via_got", st_via_got);
    ITEM("hook_calls_via_patch", st_via_patch);
    ITEM("hook_slots_changed", st_slots_changed);
    ITEM("hook_got_step_info", hg_step[0]); ITEM("hook_got_step_setup", hg_step[1]); ITEM("hook_got_step_teardown", hg_step[2]);
    ITEM("hook_got_value_info", hg_value[0]); ITEM("hook_got_value_setup", hg_value[1]); ITEM("hook_got_value_teardown", hg_value[2]);
    ITEM("hook_got_errno_info", hg_err[0]); ITEM("hook_got_errno_setup", hg_err[1]); ITEM("hook_got_errno_teardown", hg_err[2]);
    ITEM("hook_got_kind_info", hg_kind[0]); ITEM("hook_got_kind_setup", hg_kind[1]); ITEM("hook_got_kind_teardown", hg_kind[2]);
    ITEM("hook_patch_step_info", hp_step[0]); ITEM("hook_patch_step_setup", hp_step[1]); ITEM("hook_patch_step_teardown", hp_step[2]);
    ITEM("hook_patch_errno_info", hp_err[0]); ITEM("hook_patch_errno_setup", hp_err[1]); ITEM("hook_patch_errno_teardown", hp_err[2]);
    ITEM("hook_patch_flags_info", hp_flags[0]); ITEM("hook_patch_flags_setup", hp_flags[1]); ITEM("hook_patch_flags_teardown", hp_flags[2]);
    ITEM("hook_patch_syncerr_info", hp_sync[0]); ITEM("hook_patch_syncerr_setup", hp_sync[1]); ITEM("hook_patch_syncerr_teardown", hp_sync[2]);
    ITEM("hook_got_step_platform", hg_step3); ITEM("hook_got_value_platform", hg_value3); ITEM("hook_got_errno_platform", hg_err3); ITEM("hook_got_kind_platform", hg_kind3);
    ITEM("hook_got_step_night", hg_step_n); ITEM("hook_got_value_night", hg_value_n); ITEM("hook_got_errno_night", hg_err_n); ITEM("hook_got_kind_night", hg_kind_n);
    ITEM("hook_night_resolve_code", night_res.code); ITEM("hook_night_resolve_delta", night_res.delta);
    ITEM("hook_night_resolve_word0", night_res.word0); ITEM("hook_night_resolve_word1", night_res.word1);
    ITEM("send_command_ready", send_command ? 1u : 0u);
    ITEM("schema_now", schema_now);
    ITEM("schema_file", schema_file());
    ITEM("cluster_max_fps", CLUSTER_MAX_FPS);
    /* beta.26: the display numbers offered to the phone, and where they came from (display_file_source: 0 none, 1 RAM, 2 /sdc1, 3 /sdc0, 4 the persistent copy;
     * display_file_state: 0 no file, 1 applied, 100 + status = refused) */
    ITEM("display_width", disp.width); ITEM("display_height", disp.height); ITEM("display_mm_w", disp.mm_w); ITEM("display_mm_h", disp.mm_h);
    ITEM("display_safe_x", disp.safe_x); ITEM("display_safe_y", disp.safe_y); ITEM("display_safe_w", disp.safe_w); ITEM("display_safe_h", disp.safe_h);
    ITEM("display_file_source", st_disp_source); ITEM("display_file_state", st_disp_state); ITEM("display_file_line", st_disp_line);
    ITEM("display_file_keys", st_disp_keys); ITEM("display_loads", st_disp_loads); ITEM("display_cluster_kind", st_disp_kind); ITEM("display_direct", st_disp_direct);
    /* beta.26: the numbers of the phone's stream from its first picture of the latest session (0 = not read yet; unreadable = the SPS could not be read) */
    ITEM("phone_sps_logged", st_ph_logged); ITEM("phone_sps_profile", st_ph_profile); ITEM("phone_sps_constraint_flags", st_ph_flags);
    ITEM("phone_sps_level", st_ph_level); ITEM("phone_sps_width", st_ph_width); ITEM("phone_sps_height", st_ph_height);
    ITEM("phone_sps_ref_frames", st_ph_refs); ITEM("phone_sps_unreadable", st_ph_unreadable); ITEM("phone_sps_no_config", st_ph_noconfig);
    ITEM("showui_by_receiver", st_show_direct); ITEM("showui_by_receiver_late", st_show_direct_late); ITEM("showui_by_receiver_skipped", st_show_direct_skipped);
    ITEM("journal_flush_threads", st_flush_threads); ITEM("journal_flush_inline", st_flush_inline); ITEM("journal_flush_runs", st_flush_runs); ITEM("journal_flush_failed", st_flush_failed);
    ITEM("ingress_assumed_fps", dcc_alt111_ingress_fps());   /* the same number: step of the picture timeline without time stamps */
    /* beta.18: the levels and the attempt journal (dcc_ap.h); the journal and the persistent log say the same after a reset */
    ITEM("ap_level_next", level_number(run.st.level));
    ITEM("ap_level_running", level_number(run.level));
    ITEM("ap_cap", (uint32_t)(run.st.cap - '0'));
    ITEM("ap_strikes", run.st.strikes);
    ITEM("ap_starts", run.st.starts);
    ITEM("ap_journal_ok", run.ok);
    ITEM("ap_unfinished_found_at_start", run.unfinished);
    ITEM("ap_connections_begun", run.begins);
    ITEM("ap_attempts_good", run.good); ITEM("ap_attempts_bad", run.bad);
    ITEM("ap_level_ups", run.up); ITEM("ap_level_downs", run.down);
    ITEM("ap_store_failed", run.store_fail); ITEM("ap_watch_failed", st_ap_watch_fail);
    ITEM("ap_last_connection_seconds", run.seconds);
    ITEM("info_schema_a", st_schema_info[1]); ITEM("info_schema_b", st_schema_info[2]); ITEM("info_schema_c", st_schema_info[3]);
    ITEM("alt_stream_schema_a", st_schema_alt[1]); ITEM("alt_stream_schema_b", st_schema_alt[2]); ITEM("alt_stream_schema_c", st_schema_alt[3]);
    ITEM("teardown_whole_session", st_td_full);
    ITEM("teardown_with_stream_111", st_td_alt);
    ITEM("teardown_only_stream_111", st_td_alt_only);
    ITEM("teardown_stream_111_stripped", st_td_stripped);
    ITEM("platform_control_calls", st_pc_calls);
    ITEM("platform_suggest_ui", st_pc_suggest);
    ITEM("platform_suggest_ui_made_ok", st_pc_forced);
    ITEM("platform_suggest_ui_stock_status", st_pc_status);
    ITEM("control_started", st_ctl_started);
    ITEM("control_start_failed", st_ctl_fail);
    ITEM("showui_sent", st_show_sent); ITEM("showui_refused", st_show_refused); ITEM("showui_completed_ok", st_show_ok);
    ITEM("showui_completed_failed", st_show_failed); ITEM("showui_last_status", st_show_status);
    ITEM("keyframe_sent", st_key_sent); ITEM("keyframe_refused", st_key_refused); ITEM("keyframe_completed_ok", st_key_ok);
    ITEM("keyframe_completed_failed", st_key_failed); ITEM("keyframe_last_status", st_key_status);
    /* night mode of the second display: the value of the radio's /info, and the setNightMode commands (dcc_night.h) */
    ITEM("night_switch_off_seen", st_night_switch_off);
    ITEM("night_known", night.known); ITEM("night_value", night.value);
    ITEM("night_info_seen", radio_night.seen); ITEM("night_radio_value", radio_night.value); ITEM("night_decided_by", st_night_by); ITEM("night_car_value", st_night_car); ITEM("night_kicks", night.kicks); ITEM("night_in_display", st_night_display); ITEM("night_info_written_back", st_night_norm);
    ITEM("night_info_unreadable", st_night_unreadable); ITEM("night_no_boolean_constants", st_night_nocf);
    ITEM("night_changes", night.changes);
    ITEM("hook_night_calls", st_night_hook_calls); ITEM("hook_night_last_value", st_night_hook_last); ITEM("hook_night_changes", st_night_hook_changes);
    ITEM("hook_night_switch_off_seen", st_night_hook_off);
    ITEM("night_sent", night.sent); ITEM("night_refused", night.refused); ITEM("night_completed_ok", night.ok);
    ITEM("night_completed_failed", night.failed); ITEM("night_last_status", night.status); ITEM("night_given_up", night.gave_up);
    ITEM("appear_in_display", st_appear_display); ITEM("appear_sent", appear.sent); ITEM("appear_refused", appear.refused); ITEM("appear_completed_ok", appear.ok);
    ITEM("appear_completed_failed", appear.failed); ITEM("appear_map_last_status", appear.status[0]); ITEM("appear_ui_last_status", appear.status[1]);
    ITEM("colour_form", colour_form); ITEM("colour_round", colour.round); ITEM("colour_step", colour.step); ITEM("colour_sent", colour.sent); ITEM("colour_refused", colour.refused);
    ITEM("colour_failed", colour.failed); ITEM("colour_pictures", colour.pictures); ITEM("colour_rounds_done", colour.rounds_done);
    ITEM("silence_questions", silence.questions); ITEM("silence_answers", silence.answers); ITEM("silence_shows", silence.shows); ITEM("silence_losses", silence.losses);
    ITEM("silence_lost_now", silence.lost); ITEM("silence_longest_ms", silence.longest_ms); ITEM("silence_file_errors", st_silence_file);
    /* map options of the display (dcc_mapurl.h): the files, the state word, the URL changes while connected */
    ITEM("mode_cards_view", st_mode_cards); ITEM("mode_auto_view", st_mode_auto); ITEM("mode_eta", st_mode_eta); ITEM("mode_speed_limit", st_mode_speed); ITEM("mode_layout", st_mode_layout);
    ITEM("mode_state_word", st_mode_word); ITEM("mode_urls_built", st_mode_built);
    ITEM("mode_switch_off_seen", st_mode_switch_off); ITEM("mode_polls", st_mode_polls);
    ITEM("mode_cluster_off_info", st_mode_off_info); ITEM("mode_cluster_off_setup", st_mode_off_setup);
    ITEM("mode_url_watch_valid", urlwatch.valid); ITEM("mode_url_changes", urlwatch.changes);
    ITEM("mode_url_sent", urlwatch.sent); ITEM("mode_url_refused", urlwatch.refused); ITEM("mode_url_completed_ok", urlwatch.ok);
    ITEM("mode_url_completed_failed", urlwatch.failed); ITEM("mode_url_last_status", urlwatch.status); ITEM("mode_url_keys", urlwatch.keys);
    ITEM("display_side", st_disp_side);
    ITEM("mainscale_percent", st_mainscale_percent); ITEM("mainscale_answers", st_mainscale_done); ITEM("mainscale_not_possible", st_mainscale_failed); ITEM("mainscale_mm_width_told", st_mainscale_mm_w); ITEM("mainscale_mm_height_told", st_mainscale_mm_h);
    ITEM("view_areas_told", st_view_areas_told); ITEM("view_area_wanted", viewarea.want); ITEM("view_area_shown", viewarea.current); ITEM("view_area_changes", viewarea.changes); ITEM("view_area_sent", viewarea.sent); ITEM("view_area_refused", viewarea.refused); ITEM("view_area_ok", viewarea.ok); ITEM("view_area_failed", viewarea.failed); ITEM("view_area_status", viewarea.status); ITEM("view_area_gave_up", viewarea.gave_up);
    ITEM("zoom_steps_seen", zoom.steps_seen); ITEM("zoom_sent", zoom.sent); ITEM("zoom_refused", zoom.refused); ITEM("zoom_completed_ok", zoom.ok);
    ITEM("zoom_completed_failed", zoom.failed); ITEM("zoom_last_status", zoom.status); ITEM("zoom_given_up", zoom.given_up); ITEM("zoom_last_direction", st_zoom_last);
    ITEM("playkey_described", st_playkey_info); ITEM("playkey_not_the_known_device", st_playkey_unlike); ITEM("playkey_no_data_calls", st_playkey_nocf); ITEM("playkey_switch_off", st_playkey_off);
    ITEM("playkey_seen", playkey.seen); ITEM("playkey_sent", playkey.sent); ITEM("playkey_refused", playkey.refused); ITEM("playkey_completed_ok", playkey.ok);
    ITEM("playkey_completed_failed", playkey.failed); ITEM("playkey_last_status", playkey.status); ITEM("playkey_given_up", playkey.given_up);
    /* rate limiter of the receiver (the same four numbers are in /dev/shmem/mst2-eu-rate.state) */
    ITEM("rate_budget_kbps", rate.budget_kbps); ITEM("rate_waits", rate.waits); ITEM("rate_waited_ms", rate.waited_ms);
    ITEM("rate_read_kb", rate.read_kb); ITEM("rate_streams", rate.begins);
    ITEM("recover_step_first_ms", dcc_altctl_rec_wait_ms(0)); ITEM("recover_step_last_ms", dcc_altctl_rec_wait_ms(DCC_ALTCTL_REC_STEPS));
    ITEM("phone_connected_to_stream_port", st_accept);
    ITEM("socket_reads", st_reads);
    ITEM("receiver_end_reason", st_end);
    ITEM("ingress_begins", g.begins);
    ITEM("bytes_fed", g.fed_bytes);
    ITEM("feed_errors", g.feed_errors);
    ITEM("screen_packets", g.packets);
    ITEM("video_configs", g.configs);
    ITEM("video_config_errors", g.config_errors);
    ITEM("avc_profile", g.cfg_profile);
    ITEM("avc_level", g.cfg_level);
    ITEM("video_frames_seen", g.frames);
    ITEM("frames_published", g.published);
    ITEM("key_frames_published", g.idr);
    ITEM("frames_dropped_before_key", g.dropped);
    ITEM("frame_errors", g.frame_errors);
    ITEM("other_errors", g.other_errors);
    ITEM("keepalives", g.keepalives);
    ITEM("keepalive_seen", g.keepalive_seen);                 /* beta.25: keepalive packets of the phone (a picture that stands still sends only these) ... */
    ITEM("keepalive_flag_writes", g.keepalive_flag_writes);   /* ... and the ones whose counter was written into the upper 16 bits of the slot's flags (the sign of life for the HMI) */
    ITEM("largest_frame_bytes", g.max_frame);
    ITEM("last_frame_bytes", g.last_frame);
    /* beta.17: what the phone really sends */
    ITEM("slices_p", g.slices_p); ITEM("slices_b", g.slices_b); ITEM("slices_i", g.slices_i);
    ITEM("slices_sp_si", g.slices_other); ITEM("slices_unreadable", g.slices_unknown);
    ITEM("largest_frame_seen_bytes", g.max_seen_frame);
    ITEM("oversize_frames_dropped", g.oversize_frames);
    ITEM("video_configs_empty", g.empty_configs);
    ITEM("video_configs_repeated", g.same_configs);
    ITEM("config_decrypted_ok", g.config_decrypted);   /* beta.23: configurations accepted only after applying the cipher */
    ITEM("config_loose_ok", g.config_loose);
    ITEM("config_refused_both", g.config_refused);
    ITEM("last_refused_packet_opcode", g.last_fail_opcode);
    ITEM("last_refused_packet_bytes", g.last_fail_size);
    /* beta.17: the way back (recovery after a loss) */
    ITEM("key_requests_from_gate", g.need_events);
    ITEM("key_request_reasons_from_gate", g.need_reasons);
    ITEM("loss_episodes_this_side", g.loss_events);
    /* beta.25: the history of the access units (dcc_video_gop.h), written here, read by the video part */
    ITEM("gop_mapped", g.gop_mapped);
    ITEM("gop_map_fail", g.gop_map_fail);
    ITEM("gop_off", g.gop_off);
    ITEM("gop_appended", g.gop_appended);
    ITEM("gop_restarts", g.gop_restarts);
    ITEM("gop_resets", g.gop_resets);
    ITEM("gop_broken", g.gop_broken);
    ITEM("gop_skipped", g.gop_skipped);
    ITEM("gop_errors", g.gop_errors);
    ITEM("gop_entries_max", g.gop_entries_max);
    ITEM("gop_bytes_max", g.gop_bytes_max);
    ITEM("recover_episodes", ctl.rec_episodes);
    ITEM("recover_requests_sent", ctl.rec_requests);
    ITEM("recover_requests_refused", ctl.rec_refused);
    ITEM("recover_completed_ok", ctl.rec_ok);
    ITEM("recover_completed_failed", ctl.rec_failed);
    ITEM("recover_last_status", ctl.rec_status);
    ITEM("recover_resolved_by_key_frame", ctl.rec_resolved);
    ITEM("recover_given_up", ctl.rec_abandoned);
    ITEM("recover_open_now", ctl.rec_open);
    ITEM("recover_wait_last_ms", ctl.rec_wait_last);
    ITEM("recover_wait_max_ms", ctl.rec_wait_max);
#undef ITEM
    dcc_stage_write("airplay", dcc_stage_ms(), items, n);
}

/* ---- beta.18: levels, attempt journal and persistent log (see dcc_ap.h; the decisions are tested on the host in test/ap_host.c) ---- */

static uint32_t ap_now(void)
{
    uint32_t ms = dcc_stage_ms();
    return ms ? ms : ap_fallback_ms;   /* no clock on this radio: the watch thread counts its seconds instead */
}

/* ---- beta.26: deferred flush. The hooks (/info, SETUP, TearDown) run in the stack thread of the phone's connection; an fsync on the persistence partition there
 * can take a long time and the stack waits for it. Once the hooks are installed (run.defer = 1) the journal and the log lines are written and read back in the
 * hook as before, but the flush to the partition is done by a thread of its own that is started at once (flush_kick) and ends when nothing is owed. The order of
 * the journal is unchanged ("open" is in the file before the answer changes); what a reset of the radio could lose is only the flush of the last moment, and a
 * crash of the process loses nothing. Without a thread (pthread_create fails) the flush is done right in the hook, as before beta.26. ---- */
static volatile int flush_running;
static volatile int log_sync_due;

static void flush_all(void)
{
    ++st_flush_runs;
    if (dcc_ap_run_flush(&run) < 0) {
        ++st_flush_failed;
        dcc_stage_event("airplay", dcc_stage_ms(), "journal flush failed: no more levels or records from now on", 0, 0);
    }
    if (log_sync_due) {
        log_sync_due = 0;
        __sync_synchronize();
        (void)dcc_ap_sync_file(DCC_AP_LOG);
    }
}

static int flush_owed(void)
{
    return run.sync_due || log_sync_due;
}

static void *flush_thread(void *unused)
{
    (void)unused;
    for (;;) {
        while (flush_owed()) flush_all();
        __sync_lock_release(&flush_running);
        __sync_synchronize();
        if (!flush_owed()) break;                                   /* nothing arrived while the flag was being released */
        if (__sync_lock_test_and_set(&flush_running, 1)) break;      /* another thread took it over */
    }
    return NULL;
}

static void flush_kick(void)
{
    pthread_t thread;
    __sync_synchronize();
    if (!run.defer || !flush_owed()) return;
    if (__sync_lock_test_and_set(&flush_running, 1)) return;   /* the running thread looks again after it released the flag */
    if (pthread_create(&thread, NULL, flush_thread, NULL) == 0) { (void)pthread_detach(thread); ++st_flush_threads; return; }
    __sync_lock_release(&flush_running);
    ++st_flush_inline;
    flush_all();   /* no thread: the flush happens here, as it did before beta.26 */
}

/* One event: into the RAM log (dcc_stage.h) and, when the journal works, into the persistent log. sync = 1 flushes the line to the partition (since beta.26 by the
 * flush thread once the hooks run, see above). */
static void air_event_ex(uint32_t ms, const char *text, int have_number, uint32_t number, int sync)
{
    dcc_stage_event("airplay", ms, text, have_number, number);
    if (!run.ok) return;
    if (sync && run.defer) {
        dcc_ap_log(&run.st, ms, text, have_number, number, 0);
        log_sync_due = 1;
        flush_kick();
        return;
    }
    dcc_ap_log(&run.st, ms, text, have_number, number, sync);
}

static void air_event(uint32_t ms, const char *text, int have_number, uint32_t number)
{
    air_event_ex(ms, text, have_number, number, 0);
}

/* beta.25: the ladder stands at 'X': ONE line "PROTECTION TRIPPED: CarPlay hooks off ..." into the event log and (when the journal works) the persistent log,
 * which may use the small reserve beyond the hard limit. The caller writes a line with sync = 1 right after it, which flushes this one as well. */
static void air_trip(uint32_t ms, const char *text)
{
    dcc_stage_event("airplay", ms, text, 0, 0);
    if (run.ok) dcc_ap_log_trip(&run.st, ms, text, 0);
}
static const char *ap_trip_why;   /* set once by ap_start(): why the ladder stands at 'X' at the start of this process (NULL = it does not) */

static int ap_acts(void)
{
    return dcc_ap_run_acts(&run);
}

static int ap_sender_ok(void)
{
    return dcc_ap_run_sender(&run);
}

/* one line of the numbers that tell what the connection did, for the persistent log */
static void ap_summary(uint32_t now)
{
    struct dcc_alt111_stats g;
    char text[128];
    unsigned n = 0;
    dcc_alt111_ingress_stats(&g);
#define PUT(label, v) do { n = dcc_stage_text(text, sizeof(text), n, label); n = dcc_stage_number(text, sizeof(text), n, (uint32_t)(v)); } while (0)
    n = dcc_stage_text(text, sizeof(text), n, "summary so far:");
    PUT(" info=", st_info); PUT(" setup=", st_setup); PUT(" alt=", st_setup_alt); PUT(" recv=", st_recv_ok); PUT(" conn=", st_accept);
    PUT(" frames=", g.published); PUT(" idr=", g.idr); PUT(" end=", st_end); PUT(" show=", st_show_ok); PUT(" key=", st_key_ok);
    PUT(" got=", st_via_got); PUT(" patch=", st_via_patch);
#undef PUT
    text[n] = 0;
    air_event_ex(now, text, 0, 0, 0);
}

/* The records for a judgement that dcc_ap_run_judge() / _begin() / _end() made. */
static void ap_report(uint32_t now, unsigned flags)
{
    if (!flags) return;
    if (flags & DCC_AP_STORE_FAILED) {
        air_event_ex(now, "attempt: the journal could NOT be written, no more levels or records from now on", 0, 0, 0);
        return;
    }
    air_event_ex(now, (flags & DCC_AP_GOOD) ? "attempt GOOD: the connection stayed up, seconds" : "attempt BAD: the phone ended the connection too soon, seconds", 1, run.seconds, 0);
    ap_summary(now);
    if (dcc_ap_tripped_by(flags, &run.st)) air_trip(now, DCC_AP_TRIP_DOWN);   /* once: only the judgement that lowers the level to 'X' says DOWN */
    air_event_ex(now, (flags & DCC_AP_UP) ? "next connection: one level up, level (9 = off)" :
                      (flags & DCC_AP_DOWN) ? "next connection: two bad attempts in a row, one level DOWN, level (9 = off)" : "next connection: the level stays, level (9 = off)",
                 1, level_number(run.st.level), 1);
}

static void *watch_thread(void *unused)
{
    (void)unused;
    for (;;) {
        uint32_t now;
        delay(1000);
        ap_fallback_ms += 1000u;
        now = ap_now();
        ap_report(now, dcc_ap_run_judge(&run, now));
        flush_kick();   /* a judgement stored the journal: its flush is owed */
    }
    return NULL;
}

/* Started by the first connection (never in DT_INIT, see the tests): a connection that stays up must be confirmed even if no hook is called any more. */
static void watch_start_once(void)
{
    pthread_t thread;
    if (__sync_lock_test_and_set(&watch_started, 1)) return;
    if (pthread_create(&thread, NULL, watch_thread, NULL) == 0) (void)pthread_detach(thread);
    else ++st_ap_watch_fail;
}

/* The first /info or SETUP of a connection: the level of this connection is the one in the journal (a level that went up or down between two
 * connections applies to the next one, never in the middle of one), and the journal says "open" BEFORE any answer is changed. */
static void ap_connection_begin(void)
{
    uint32_t now = ap_now();
    unsigned judged = 0;
    if (!dcc_ap_run_begin(&run, now, &judged)) return;
    flush_kick();   /* beta.26: the journal says "open" in the file; its flush starts now in another thread and the hook goes on */
    ap_report(now, judged);
    dcc_guard_put(RGI_PERMIT, ap_sender_ok() ? "1" : "0");
    air_event_ex(now, "connection begins, level (0 pass-through, 1 schema A, 2 + sender, 3 + map options, 9 = off)", 1, level_number(run.level), 1);
    watch_start_once();
}

/* TearDown of the whole session: the connection is over, the attempt can be judged. */
static void ap_connection_end(void)
{
    uint32_t now = ap_now();
    unsigned judged = dcc_ap_run_end(&run, now);
    flush_kick();
    ap_report(now, judged);
}

/* Once per process, before the hooks are installed: 1 = the hooks may be installed, 0 = they stay out: the journal says off, or there is no usable
 * journal (run.ok is 0): without it nothing could limit the damage of a bad level, so the radio keeps its stock CarPlay. */
static int ap_start(void)
{
    int read_result = -1, may_install;
    unsigned bits = 0;
    may_install = dcc_ap_run_start(&run, &read_result, &bits);
    if (!run.ok) return 0;
    dcc_ap_log(&run.st, 0, read_result == 1 ? "start: journal read" : read_result == 0 ? "start: journal damaged, begun afresh" : "start: no journal yet, begun afresh", 0, 0, 0);
    if (bits & 1u) dcc_ap_log(&run.st, 0, "start: the last attempt never ended (crash, reset, or power off in the first seconds): one strike counted, strikes now", 1, run.st.strikes, 0);
    if (bits & 2u) dcc_ap_log(&run.st, 0, "start: two strikes in a row: the level went one down", 0, 0, 0);
    ap_trip_why = dcc_ap_trip_start_text(bits, &run.st);
    if (ap_trip_why) dcc_ap_log_trip(&run.st, 0, ap_trip_why, 0);   /* the line right below flushes it */
    dcc_ap_log(&run.st, 0, "start: level of the next connection (0 pass-through, 1 schema A, 2 + sender, 3 + map options, 9 = off)", 1, level_number(run.st.level), 1);
    return may_install;
}

static CFStringRef string_new(const char *text)
{
    return cf_string ? cf_string(NULL, text, CF_UTF8) : NULL;
}

static CFTypeRef dict_get(CFDictionaryRef dictionary, const char *name)
{
    CFStringRef key = string_new(name);
    CFTypeRef value = key && dictionary ? cf_dict_get(dictionary, key) : NULL;
    if (key) cf_release(key);
    return value;
}

static void dict_set(CFMutableDictionaryRef dictionary, const char *name,
                     CFTypeRef value)
{
    CFStringRef key = string_new(name);
    if (key && dictionary && value) cf_dict_set(dictionary, key, value);
    if (key) cf_release(key);
}

static void dict_set_i64(CFMutableDictionaryRef dictionary, const char *name,
                         int64_t value)
{
    CFStringRef key = string_new(name);
    if (key && dictionary) cf_dict_set_i64(dictionary, key, value);
    if (key) cf_release(key);
}

static void dict_set_string(CFMutableDictionaryRef dictionary, const char *name,
                            const char *value)
{
    CFStringRef string = string_new(value);
    if (string) { dict_set(dictionary, name, string); cf_release(string); }
}

static void dict_remove(CFMutableDictionaryRef dictionary, const char *name)
{
    CFStringRef key = string_new(name);
    if (key && dictionary) cf_dict_remove(dictionary, key);
    if (key) cf_release(key);
}

static CFMutableDictionaryRef dict_clone(CFDictionaryRef source)
{
    const void *keys[64], *values[64];
    CFMutableDictionaryRef result;
    CFIndex count, i;
    if (!source) return NULL;
    count = cf_dict_count(source);
    if (count < 0 || count > 64) return NULL;
    result = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    if (!result) return NULL;
    cf_dict_pairs(source, keys, values);
    for (i = 0; i < count; ++i) cf_dict_set(result, keys[i], values[i]);
    return result;
}

static int dict_i64(CFDictionaryRef dictionary, const char *name, int64_t *out)
{
    CFStringRef key = string_new(name);
    OSStatus error = -1;
    int64_t value = 0;
    if (key && dictionary) value = cf_dict_get_i64(dictionary, key, &error);
    if (key) cf_release(key);
    if (error) return -1;
    *out = value;
    return 0;
}

static void add_features(CFMutableDictionaryRef info)
{
    CFArrayRef old = (CFArrayRef)dict_get(info, "enabledFeatures");
    CFMutableArrayRef features = old ? cf_array_copy(NULL, 0, old) :
                                      cf_array_new(NULL, 0, array_callbacks);
    CFStringRef alt = string_new("altScreen");
    CFStringRef areas = string_new("viewAreas");
    if (features && alt) cf_array_append(features, alt);
    if (features && areas) cf_array_append(features, areas);
    if (features) dict_set(info, "enabledFeatures", features);
    if (areas) cf_release(areas);
    if (alt) cf_release(alt);
    if (features) cf_release(features);
}

/* Schema C (and the reference project): the response names exactly altScreen and viewAreas, whatever it listed before. */
static void set_features(CFMutableDictionaryRef info)
{
    CFMutableArrayRef features = cf_array_new(NULL, 0, array_callbacks);
    CFStringRef alt = string_new("altScreen");
    CFStringRef areas = string_new("viewAreas");
    if (features && alt) cf_array_append(features, alt);
    if (features && areas) cf_array_append(features, areas);
    if (features) dict_set(info, "enabledFeatures", features);
    if (areas) cf_release(areas);
    if (alt) cf_release(alt);
    if (features) cf_release(features);
}

static void set_area(CFMutableDictionaryRef area, int x, int y, int width,
                     int height)
{
    dict_set_i64(area, "originXPixels", x);
    dict_set_i64(area, "originYPixels", y);
    dict_set_i64(area, "widthPixels", width);
    dict_set_i64(area, "heightPixels", height);
}

static void add_display(CFMutableDictionaryRef info, const char *url)
{
    CFArrayRef old = (CFArrayRef)dict_get(info, "displays");
    CFMutableArrayRef displays;
    CFMutableDictionaryRef display;
    CFMutableDictionaryRef view = NULL, safe = NULL, stream = NULL;
    CFMutableArrayRef views = NULL, streams = NULL;
    CFStringRef uuid = NULL;
    if (!old || cf_array_count(old) < 1) return;
    displays = cf_array_copy(NULL, 0, old);
    display = dict_clone((CFDictionaryRef)cf_array_get(old, 0));
    if (!displays || !display) goto done;
    dict_remove(display, "primaryInputDevice");
    dict_remove(display, "edid");
    dict_remove(display, "platformLayer");
    dict_remove(display, "avcc");
    dict_remove(display, "xOffset");
    dict_remove(display, "yOffset");
    dict_remove(display, "windowWidth");
    dict_remove(display, "windowHeight");
    uuid = string_new(CLUSTER_UUID);
    views = cf_array_new(NULL, 0, array_callbacks);
    streams = cf_array_new(NULL, 0, array_callbacks);
    view = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    safe = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    stream = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    if (!uuid || !views || !streams || !view || !safe || !stream) goto done;
    set_area(view, 0, 0, (int)disp.width, (int)disp.height);
    set_area(safe, (int)disp.safe_x, (int)disp.safe_y, (int)disp.safe_w, (int)disp.safe_h);
    if (cf_true) {   /* beta.22: the working Delphi system sets drawUIOutsideSafeArea = true on BOTH the view area and the safe area (until beta.21 only schema B did) */
        dict_set(view, "drawUIOutsideSafeArea", *cf_true);
        dict_set(safe, "drawUIOutsideSafeArea", *cf_true);
    }
    dict_set(view, "safeArea", safe);
    cf_array_append(views, view);
    if (disp_wide_on) {   /* 0.5.1.12: the same picture with wider sides for the cards, chosen later by updateViewArea (dcc_viewarea.h) */
        CFMutableDictionaryRef view2 = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
        CFMutableDictionaryRef safe2 = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
        if (view2 && safe2) {
            set_area(view2, 0, 0, (int)disp_wide.width, (int)disp_wide.height);
            set_area(safe2, (int)disp_wide.safe_x, (int)disp_wide.safe_y, (int)disp_wide.safe_w, (int)disp_wide.safe_h);
            if (cf_true) {
                dict_set(view2, "drawUIOutsideSafeArea", *cf_true);
                dict_set(safe2, "drawUIOutsideSafeArea", *cf_true);
            }
            dict_set(view2, "safeArea", safe2);
            cf_array_append(views, view2);
            ++st_view_areas_told;
        }
        if (safe2) cf_release(safe2);
        if (view2) cf_release(view2);
    }
    dict_set_i64(stream, "originXPixels", 0);
    dict_set_i64(stream, "originYPixels", 0);
    dict_set_i64(stream, "zIndex", 0);
    dict_set(stream, "uuid", uuid);
    cf_array_append(streams, stream);
    dict_set(display, "uuid", uuid);
    dict_set(display, "uid", uuid);
    dict_set_string(display, "name", "Instrument Cluster");
    dict_set_i64(display, "type", STREAM_ALT);
    dict_set_i64(display, "widthPixels", disp.width);
    dict_set_i64(display, "heightPixels", disp.height);
    dict_set_i64(display, "widthPhysical", disp.mm_w);
    dict_set_i64(display, "heightPhysical", disp.mm_h);
    dict_set_i64(display, "maxFPS", CLUSTER_MAX_FPS);
    dict_set_i64(display, "features", 0);
    dict_set(display, "initialVideoStreams", streams);
    dict_set(display, "viewAreas", views);
    dict_set_i64(display, "initialViewArea", 0);
    dict_set_string(display, "initialURL", url);
    cf_array_append(displays, display);
    dict_set(info, "displays", displays);
done:
    if (stream) cf_release(stream);
    if (safe) cf_release(safe);
    if (view) cf_release(view);
    if (streams) cf_release(streams);
    if (views) cf_release(views);
    if (uuid) cf_release(uuid);
    if (display) cf_release(display);
    if (displays) cf_release(displays);
}

/* AID2 build: day or night for the map of the second display: the menu, or the radio's own value = the day/night design of the car (dcc_night_choose()). Told once per change. */
static void night_decide(void)
{
    uint32_t value = 0, by;
    if (!switch_on(DCC_NIGHT_FILE)) return;
    {
        char car = first_char_of(DCC_NIGHT_CAR_FILE);
        uint32_t seen = car == '1' ? 1u : car == '2' ? 2u : 0u;
        if (seen != st_night_car && st_night_car_told < 12u) {      /* for the record: what the car says, whoever decides */
            ++st_night_car_told;
            air_event(dcc_stage_ms(), "map colours: the car's own value changed, now (1 day design, 2 night design, 0 not known)", 1, seen);
        }
        st_night_car = seen;
        by = dcc_night_choose(first_char_of(DCC_NIGHT_FILE), radio_night.known, radio_night.value, car, &value);
    }
    if (!by) return;
    (void)dcc_night_set(&night, value);
    st_night_by = by;
    if (st_night_told != by * 2u + value && st_night_shown < 12u) {
        ++st_night_shown;
        air_event(dcc_stage_ms(), value ? "map colours: night, decided by (1 menu, 2 the car directly, 3 the radio)" : "map colours: day, decided by (1 menu, 2 the car directly, 3 the radio)", 1, by);
    }
    st_night_told = by * 2u + value;
}

static uint32_t appear_value(void) { return dcc_appear_value(night.value, dcc_appear_marking(st_night_by == DCC_NIGHT_BY_MENU)); }

/* AID2 build: the second display says itself whether it is night (a real boolean; a phone reads nothing else). It is the last one of the list, a dictionary of ours. */
static void night_display(CFMutableDictionaryRef info)
{
    CFArrayRef displays = (CFArrayRef)dict_get(info, "displays");
    CFIndex n = displays ? cf_array_count(displays) : 0;
    if (n < 2 || !night.known) return;
    dict_set((CFMutableDictionaryRef)cf_array_get(displays, n - 1), "nightMode", night.value ? *cf_true : *cf_false);
    ++st_night_display;
    if (!appear_wanted()) return;
    {   /* the display knows the separate appearance of the map: without these four the phone ignores mapAppearanceUpdate */
        CFMutableDictionaryRef display = (CFMutableDictionaryRef)cf_array_get(displays, n - 1);
        uint32_t v = appear_value();
        dict_set_i64(display, "uiAppearanceMode", dcc_appear_mode(v));
        dict_set_i64(display, "uiAppearanceSetting", dcc_appear_set(v));
        dict_set_i64(display, "mapAppearanceMode", dcc_appear_mode(v));
        dict_set_i64(display, "mapAppearanceSetting", dcc_appear_set(v));
        ++st_appear_display;
    }
}

/* ---- the colour test (dcc_colour.h) ---- */
static int colour_wanted(void) { char c = first_char_of(DCC_NIGHT_FILE); return c == 't' || c == 'T'; }

static uint32_t colour_round(void)
{
    char c = first_char_of(DCC_COLOUR_ROUND_FILE);
    return c >= '0' && c <= '9' ? (uint32_t)(c - '0') : 0u;
}

static void colour_fields(CFMutableDictionaryRef display)
{
    dict_set_i64(display, "uiAppearanceMode", 0);
    dict_set_i64(display, "uiAppearanceSetting", 1);
    dict_set_i64(display, "mapAppearanceMode", 0);
    dict_set_i64(display, "mapAppearanceSetting", 1);
}

static void colour_note(const char *text, int have_number, uint32_t number)
{
    static uint32_t lines;
    char line[200];
    unsigned n = 0;
    int fd;
    if (++lines > DCC_COLOUR_LOG_LINES) return;
    n = dcc_stage_number(line, sizeof(line), n, dcc_stage_ms());
    n = dcc_stage_text(line, sizeof(line), n, " form ");
    n = dcc_stage_number(line, sizeof(line), n, colour_form);
    n = dcc_stage_text(line, sizeof(line), n, " round ");
    n = dcc_stage_number(line, sizeof(line), n, colour.round);
    n = dcc_stage_text(line, sizeof(line), n, " step ");
    n = dcc_stage_number(line, sizeof(line), n, colour.step);
    n = dcc_stage_text(line, sizeof(line), n, ": ");
    n = dcc_stage_text(line, sizeof(line), n, text);
    if (have_number) { n = dcc_stage_text(line, sizeof(line), n, " "); n = dcc_stage_number(line, sizeof(line), n, number); }
    if (n + 1u >= sizeof(line)) n = (unsigned)sizeof(line) - 2u;
    line[n++] = '\n';
    if (!dcc_debug_on()) return;
    fd = open(DCC_COLOUR_LOG, O_WRONLY | O_CREAT, 0666);
    if (fd < 0) return;
    if (lseek(fd, 0, SEEK_END) >= 0) (void)write(fd, line, n);
    close(fd);
}

/* 1 = this connection gets form 1 or 2: the display is finished here and night_display() has nothing to add. */
static int colour_info(CFMutableDictionaryRef info)
{
    CFArrayRef displays = (CFArrayRef)dict_get(info, "displays");
    CFIndex n = displays ? cf_array_count(displays) : 0;
    colour_form = colour_wanted() ? dcc_colour_form(colour_round()) : 0u;
    if (n < 2) colour_form = 0;
    if (colour_wanted()) colour_note("the phone asked /info; the car says (0 = day, 1 = night, 2 = not known yet)", 1, radio_night.known ? (radio_night.value ? 1u : 0u) : 2u);
    if (!colour_form) return 0;
    dict_set(info, "nightMode", *cf_false);
    if (colour_form == 1u) {
        CFMutableArrayRef list = cf_array_new(NULL, 0, array_callbacks), none = cf_array_new(NULL, 0, array_callbacks);
        CFMutableDictionaryRef main_display = dict_clone((CFDictionaryRef)cf_array_get(displays, 0));
        CFMutableDictionaryRef cluster = dict_clone((CFDictionaryRef)cf_array_get(displays, n - 1));
        CFIndex i;
        if (list && none && main_display && cluster) {
            colour_fields(main_display);
            colour_fields(cluster);
            dict_set_i64(cluster, "features", 10);
            dict_set_i64(cluster, "primaryInputDevice", 3);
            dict_set(cluster, "cornerMasks", *cf_false);
            dict_set(cluster, "adjacentViewAreas", none);
            cf_array_append(list, main_display);
            for (i = 1; i < n - 1; ++i) cf_array_append(list, cf_array_get(displays, i));
            cf_array_append(list, cluster);
            dict_set(info, "displays", list);
        } else colour_form = 2;
        if (cluster) cf_release(cluster);
        if (main_display) cf_release(main_display);
        if (none) cf_release(none);
        if (list) cf_release(list);
    }
    air_event(dcc_stage_ms(), "colour test: the display was offered in form", 1, colour_form);
    return 1;
}

/* The radio's day/night state: the top-level boolean nightMode of the stock /info answer is read, remembered (dcc_night.h) and written back as the plain
 * boolean constant (the value does not change). A changed value is what makes the controller send setNightMode for the second display. Off with the
 * RAM switch DCC_NIGHT_FILE. */
static void night_info(CFMutableDictionaryRef info)
{
    CFTypeRef value;
    uint32_t night_now;
    int changed;
    if (!info) return;
    if (!switch_on(DCC_NIGHT_FILE)) { ++st_night_switch_off; return; }
    if (!cf_true || !cf_false || !*cf_true || !*cf_false) { ++st_night_nocf; return; }
    value = dict_get(info, "nightMode");
    if (value == *cf_true) night_now = 1u;
    else if (value == *cf_false) night_now = 0u;
    else { ++st_night_unreadable; night_decide(); if (!colour_info(info)) night_display(info); return; }
    changed = dcc_night_observe(&radio_night, night_now);
    night_decide();
    if (!colour_info(info)) {
        night_display(info);
        dict_set(info, "nightMode", night_now ? *cf_true : *cf_false);
    }
    ++st_night_norm;
    if (radio_night.seen == 1u) air_event(dcc_stage_ms(), "night mode: the radio's /info says (1 = night)", 1, night_now);
    else if (changed && st_night_events < 6u) { ++st_night_events; air_event(dcc_stage_ms(), "night mode: the value in /info changed, now (1 = night)", 1, night_now); }
}

/* The button device of the radio gets the keys play, pause and play/pause (dcc_playkey.h): a changed copy of the list hidDevices of this /info answer. The list is only
 * in it when the phone's session exists. Everything that is not exactly the known device stays as it is. */
static void playkey_info(CFMutableDictionaryRef info)
{
    uint8_t described[DCC_PLAYKEY_DESCRIPTOR_BYTES];
    char uuid[sizeof(playkey_uuid)];
    CFArrayRef devices;
    CFMutableArrayRef list;
    CFIndex i, count;
    unsigned j;
    int found = 0;
    if (!info) return;
    if (!switch_on(DCC_PLAYKEY_SWITCH)) { ++st_playkey_off; playkey_uuid[0] = 0; return; }
    if (!cf_data_new || !cf_data_bytes || !cf_data_length || !cf_string_get) { ++st_playkey_nocf; return; }
    devices = (CFArrayRef)dict_get(info, "hidDevices");
    if (!devices) return;
    count = cf_array_count(devices);
    if (count <= 0 || count > 32) return;
    list = cf_array_new(NULL, 0, array_callbacks);
    if (!list) return;
    for (i = 0; i < count; ++i) {
        CFDictionaryRef device = (CFDictionaryRef)cf_array_get(devices, i);
        CFTypeRef data = !found && device ? dict_get(device, "hidDescriptor") : NULL;
        CFStringRef name = data ? (CFStringRef)dict_get(device, "uuid") : NULL;
        if (name && dcc_playkey_describe(cf_data_bytes(data), (long)cf_data_length(data), described) && cf_string_get(name, uuid, (CFIndex)sizeof(uuid), CF_UTF8) && uuid[0]) {
            CFMutableDictionaryRef copy = dict_clone(device);
            CFTypeRef changed = copy ? cf_data_new(NULL, described, (CFIndex)sizeof(described)) : NULL;
            if (changed) {
                dict_set(copy, "hidDescriptor", changed);
                cf_release(changed);
                cf_array_append(list, copy);
                cf_release(copy);
                found = 1;
                continue;
            }
            if (copy) cf_release(copy);
        }
        cf_array_append(list, device);
    }
    if (found && cf_array_count(list) == count) {
        dict_set(info, "hidDevices", list);
        for (j = 0; j < sizeof(uuid) - 1u && uuid[j]; ++j) playkey_uuid[j] = uuid[j];
        playkey_uuid[j] = 0;
        if (++st_playkey_info <= 3u) air_event(dcc_stage_ms(), "play keys: the buttons play and pause were offered to the phone, devices in the list", 1, (uint32_t)count);
    } else {
        playkey_uuid[0] = 0;
        if (++st_playkey_unlike <= 3u) air_event(dcc_stage_ms(), "play keys: no device with the known buttons in the list, nothing changed, devices", 1, (uint32_t)count);
    }
    cf_release(list);
}

/* 0.5.2.3: display scaling of the main screen (dcc_mainscale.h). Only with a choice other than 100 in the menu: the first display of the list (the screen
 * of the radio) is replaced by a copy whose size in millimetres is larger; pixels and everything else stay. Without a choice nothing is touched. */
static void main_scale(CFMutableDictionaryRef info)
{
    char text[DCC_MAINSCALE_FILE_BYTES + 1u];
    int got = read_text(DCC_MAINSCALE_FILE, text, sizeof(text));
    unsigned percent = got > 0 ? dcc_mainscale_percent(text, (unsigned)got) : 100u;
    CFArrayRef old;
    CFMutableArrayRef list = NULL;
    CFMutableDictionaryRef main_display = NULL;
    int64_t w = 0, h = 0;
    CFIndex i, n;
    st_mainscale_percent = percent;
    if (percent == 100u) return;
    old = (CFArrayRef)dict_get(info, "displays");
    n = old ? cf_array_count(old) : 0;
    if (n < 1) { ++st_mainscale_failed; return; }
    main_display = dict_clone((CFDictionaryRef)cf_array_get(old, 0));
    list = cf_array_new(NULL, 0, array_callbacks);
    if (main_display && list && !dict_i64(main_display, "widthPhysical", &w) && !dict_i64(main_display, "heightPhysical", &h)
        && dcc_mainscale_mm(w, percent) != w && dcc_mainscale_mm(h, percent) != h) {
        st_mainscale_mm_w = (uint32_t)dcc_mainscale_mm(w, percent);
        st_mainscale_mm_h = (uint32_t)dcc_mainscale_mm(h, percent);
        dict_set_i64(main_display, "widthPhysical", (int64_t)st_mainscale_mm_w);
        dict_set_i64(main_display, "heightPhysical", (int64_t)st_mainscale_mm_h);
        cf_array_append(list, main_display);
        for (i = 1; i < n; ++i) cf_array_append(list, cf_array_get(old, i));
        dict_set(info, "displays", list);
        if (!st_mainscale_done) {
            air_event(dcc_stage_ms(), "main screen scaling: per cent", 1, (uint32_t)percent);
            air_event(dcc_stage_ms(), "main screen scaling: width in mm the radio named", 1, (uint32_t)w);
            air_event(dcc_stage_ms(), "main screen scaling: width in mm told to the phone", 1, st_mainscale_mm_w);
        }
        ++st_mainscale_done;
    } else {
        ++st_mainscale_failed;
    }
    if (list) cf_release(list);
    if (main_display) cf_release(main_display);
}

static CFDictionaryRef hooked_server_info_impl(AirPlayReceiverSessionRef session,
                                           CFArrayRef properties, uint8_t *mac,
                                           OSStatus *error)
{
    CFDictionaryRef result = stock_server_info ?
        stock_server_info(session, properties, mac, error) : NULL;
    ++st_info;
    if (enabled && result && !dcc_guard_killed()) {
        uint32_t schema;
        const char *url;
        int disp_news;
        ap_connection_begin();
        if (!ap_acts()) {   /* level 0 or off: the stock answer goes out untouched */
            instructions_write(NO_DISPLAY_URL, 1);
            if (st_info <= 3u) air_event(dcc_stage_ms(), "phone asked /info: stock answer sent unchanged, level (9 = off)", 1, level_number(run.level));
            return result;
        }
        if (cluster_off()) {   /* carplay.cluster says off: the second display is not offered, the stock /info goes out as it is */
            if (!st_mode_off_info) air_event(dcc_stage_ms(), "carplay.cluster says off: /info answered as the radio made it (no second display)", 0, 0);
            ++st_mode_off_info;
            /* AID2 build: without a picture of the phone the cluster shows the arrows and texts of the radio: they are published, and the phone is asked for its
             * guidance here too. In the car (2026-12-27) the word "carplay" of the connection before was left in the file and held them back. */
            instructions_write(NO_DISPLAY_URL, 1);
            if (ap_sender_ok()) start_sender_once();
            main_scale((CFMutableDictionaryRef)result);   /* 0.5.2.3: the main screen can be scaled without the cluster picture too; 100 = untouched */
            return result;
        }
        disp_news = display_load();   /* beta.26: the numbers of the display (the standard of dcc_display.h unless mst2-eu-display.conf says otherwise) */
        schema = pick_schema();
        url = url_for(schema);
        urlwatch.valid = 0;
        if (run.level == '3' && !url_overridden()) {
            if (!switch_on(DCC_MAPURL_SWITCH)) {
                ++st_mode_switch_off;
            } else {
                uint32_t word = 0;
                const char *built = url_from_modes(&word);
                if (built) {
                    url = built;
                    dcc_urlwatch_applied(&urlwatch, word);
                    if (st_mode_built <= 6u) air_event(dcc_stage_ms(), "display URL built from the option files, state word", 1, word);
                }
            }
        }
        if (ap_sender_ok()) start_sender_once();
        schema_now = schema;
        alt_url_now = url;
        instructions_write(url, 1);
        ++st_schema_info[schema];
        if (!st_info_added) air_event(dcc_stage_ms(), "phone asked /info: our display was offered", 0, 0);
        if (disp_news) display_note();
        if (st_info <= 8u) air_event(dcc_stage_ms(), "phone asked /info: schema offered (1 = A, 2 = B, 3 = C)", 1, schema);
        if (schema == 3u) {
            DccClusterDisplay cluster = {
                CLUSTER_UUID, "Instrument Cluster", url, (int)disp.width, (int)disp.height, (int)disp.mm_w, (int)disp.mm_h, CLUSTER_MAX_FPS,
                (int)disp.safe_x, (int)disp.safe_y, (int)disp.safe_w, (int)disp.safe_h, suggest_urls, 3
            };
            int added = 0;
            CFMutableDictionaryRef copy = dcc_info_schema_c(&cf_api, result, &cluster, &added);
            if (copy) {
                cf_release(result);   /* the stock /info was a copy that is ours to release; the changed copy replaces it */
                result = copy;
                if (added) ++st_info_added;
            } else {
                air_event(dcc_stage_ms(), "schema C could not be built (no memory or a missing CoreFoundation call): stock /info answered", 0, 0);
            }
        } else if (schema == 2u) {
            DccClusterDisplay cluster = {
                CLUSTER_UUID, "Instrument Cluster", url, (int)disp.width, (int)disp.height, (int)disp.mm_w, (int)disp.mm_h, CLUSTER_MAX_FPS,
                (int)disp.safe_x, (int)disp.safe_y, (int)disp.safe_w, (int)disp.safe_h, 0, 0
            };
            if (dcc_info_schema_b(&cf_api, (CFMutableDictionaryRef)result, &cluster)) ++st_info_added;
        } else {
            add_features((CFMutableDictionaryRef)result);
            add_display((CFMutableDictionaryRef)result, url);
            ++st_info_added;
        }
        night_info((CFMutableDictionaryRef)result);
        playkey_info((CFMutableDictionaryRef)result);
        main_scale((CFMutableDictionaryRef)result);   /* 0.5.2.3, last: it wraps whatever list the steps above made */
    }
    return result;
}

static CFDictionaryRef find_alt(CFDictionaryRef request)
{
    CFArrayRef streams = (CFArrayRef)dict_get(request, "streams");
    CFIndex i, count = streams ? cf_array_count(streams) : 0;
    for (i = 0; i < count; ++i) {
        CFDictionaryRef stream = (CFDictionaryRef)cf_array_get(streams, i);
        int64_t type = 0;
        if (!dict_i64(stream, "type", &type) && type == STREAM_ALT) return stream;
    }
    return NULL;
}

/* number of streams of the request that are not the second display (the count of stream 111 itself is the return value) */
static unsigned count_streams(CFDictionaryRef request, unsigned *others)
{
    CFArrayRef streams = request ? (CFArrayRef)dict_get(request, "streams") : NULL;
    CFIndex i, count = streams ? cf_array_count(streams) : 0;
    unsigned alt = 0, other = 0;
    for (i = 0; i < count; ++i) {
        CFDictionaryRef stream = (CFDictionaryRef)cf_array_get(streams, i);
        int64_t type = 0;
        if (!dict_i64(stream, "type", &type) && type == STREAM_ALT) ++alt; else ++other;
    }
    if (others) *others = other;
    return alt;
}

/* A copy of the request without the second-display stream: the stock TearDown does not know that stream (the reference project strips it too). */
static CFMutableDictionaryRef clone_without_alt(CFDictionaryRef request)
{
    CFMutableDictionaryRef copy = dict_clone(request);
    CFArrayRef streams = request ? (CFArrayRef)dict_get(request, "streams") : NULL;
    CFMutableArrayRef kept;
    CFIndex i, count;
    if (!copy || !streams) return copy;
    kept = cf_array_new(NULL, 0, array_callbacks);
    if (!kept) return copy;
    count = cf_array_count(streams);
    for (i = 0; i < count; ++i) {
        CFDictionaryRef stream = (CFDictionaryRef)cf_array_get(streams, i);
        int64_t type = 0;
        if (dict_i64(stream, "type", &type) || type != STREAM_ALT) cf_array_append(kept, stream);
    }
    dict_set(copy, "streams", kept);
    cf_release(kept);
    return copy;
}

static void append_alt_response(CFMutableDictionaryRef response,
                                CFDictionaryRef request_stream, int port)
{
    CFArrayRef old = (CFArrayRef)dict_get(response, "streams");
    CFMutableArrayRef streams = old ? cf_array_copy(NULL, 0, old) :
                                     cf_array_new(NULL, 0, array_callbacks);
    CFMutableDictionaryRef stream = dict_clone(request_stream);
    if (streams && stream) {
        dict_set_i64(stream, "dataPort", port);
        dict_set_i64(stream, "streamID", STREAM_ALT);
        cf_array_append(streams, stream);
        dict_set(response, "streams", streams);
    }
    if (stream) cf_release(stream);
    if (streams) cf_release(streams);
}

/* The budget of the rate limiter: the file DCC_RATE_BUDGET_FILE (kbit/s; 0 or "off" = no limit), else the default. */
static uint32_t rate_budget_wanted(void)
{
    char t[16];
    int n = read_text(DCC_RATE_BUDGET_FILE, t, sizeof(t));
    return n < 0 ? DCC_RATE_DEFAULT_KBPS : dcc_rate_budget_from_text(t, (unsigned)n);
}

/* The numbers of the limiter (and since beta.25 the two of the key frame requests) in a file of their own, in the format of the other stage files (the SD logger copies it). */
static void rate_state_write(uint32_t ms)
{
    struct dcc_stage_item items[6];
    items[0].name = "budget_kbps"; items[0].value = rate.budget_kbps;
    items[1].name = "waits"; items[1].value = rate.waits;
    items[2].name = "waited_ms"; items[2].value = rate.waited_ms;
    items[3].name = "read_kb"; items[3].value = rate.read_kb;
    items[4].name = "kf_sent"; items[4].value = st_key_sent + ctl.rec_requests;   /* forceKeyFrame requests handed to the SDK: the first ones and the recovery ones */
    items[5].name = "kf_deferred"; items[5].value = ctl.rec_deferred;             /* recovery requests that were due but had to wait for another command */
    dcc_stage_write_to(DCC_RATE_STATE_FILE, "rate", ms, items, 6u);
}

static void show_by_receiver(void);   /* beta.26: the one requestUI, sent from the receiver thread right after accept() (controller section below) */
static void phone_stream_note(const struct dcc_alt111_stats *g);

static void *receiver_thread(void *unused)
{
    uint8_t input[16384];
    struct dcc_alt111_stats g;
    uint32_t seen_configs = 0, seen_frames = 0, seen_idr = 0, rate_refresh_at = 0, base_frames = 0;
    int fd, phone_noted = 0;
    (void)unused;
    dcc_alt111_ingress_stats(&g);
    base_frames = g.frames;   /* the counters run over every generation: the first picture of THIS session is the first one past this number */
    /* beta.21: ServerSocketOpen returns a NON-blocking socket (the stock code sets it so), and a single accept() on it fails at once with EAGAIN: in beta.19 the
     * receiver thread ended a moment after it started, in every connection, before the phone could connect. The stock code polls (select, 25 ms); this loop does
     * the same with delay(). Only a real error or the stop flag ends it. */
    for (;;) {
        int listener = listen_fd;
        if (receiver_stop || listener < 0) { fd = -1; break; }
        fd = accept(listener, NULL, NULL);
        if (fd >= 0) break;
        if (*__get_errno_ptr() != EAGAIN_VALUE && *__get_errno_ptr() != EINTR_VALUE) break;
        ++st_accept_waits;
        delay(25);
    }
    if (fd < 0) { st_end = 1; air_event(dcc_stage_ms(), "stream port: accept failed (closed before the phone connected)", 0, 0); goto done; }
    client_fd = fd;
    ++st_accept;
    air_event(dcc_stage_ms(), "phone connected to the stream port", 0, 0);
    show_by_receiver();   /* beta.26: requestUI right here, once (the stock code does it in this place); the controller sends none of its own after it */
    recv_connected = 1;
    {   /* the rate limiter starts with the stream: a full bucket, the budget of the file (no clock on this radio = no limit) */
        uint32_t ms = dcc_stage_ms();
        dcc_rate_begin(&rate, rate_budget_wanted(), ms);
        rate_refresh_at = ms + DCC_RATE_REFRESH_MS;
        air_event(ms, "rate limiter: budget kbit/s (0 = off)", 1, rate.budget_kbps);
        rate_state_write(ms);
    }
    while (!receiver_stop) {
        ssize_t count;
        uint32_t ms = dcc_stage_ms(), pause;
        if (ms && ms - rate_refresh_at < 0x80000000u) {   /* every DCC_RATE_REFRESH_MS: look at the budget file, write the state file */
            dcc_rate_set_budget(&rate, rate_budget_wanted());
            rate_state_write(ms);
            rate_refresh_at = ms + DCC_RATE_REFRESH_MS;
        }
        pause = dcc_rate_gate(&rate, ms);
        if (pause) { delay(pause); continue; }   /* the budget is used up: the port is not read, the TCP window fills, the phone slows down */
        count = read(fd, input, sizeof(input));
        if (count < 0 && (*__get_errno_ptr() == EAGAIN_VALUE || *__get_errno_ptr() == EINTR_VALUE)) {   /* an accepted socket may inherit the non-blocking mode */
            ++st_read_waits;
            delay(10);
            continue;
        }
        if (count <= 0) { st_end = count == 0 ? 2u : 3u; break; }
        ++st_reads;
        dcc_rate_took(&rate, (uint32_t)count);
        {   /* beta.25: the receive time is the real clock when there is one (the working Delphi system does the same), else the old fixed 5 ms per read */
            uint32_t real_ms = dcc_stage_ms();
            receive_ms = real_ms ? (uint64_t)real_ms : receive_ms + 5u;
        }
        if (dcc_alt111_ingress_feed(input, (size_t)count,
                                    receive_ms, 0)) { st_end = 4; break; }
        dcc_alt111_ingress_stats(&g);
        if (g.configs != seen_configs) {
            seen_configs = g.configs;
            dcc_stage_event_hex("airplay", dcc_stage_ms(), "video config (avcC: version, profile, compat, level, SPS, PPS)", g.config_bytes, g.config_length, 96);
        }
        if (!phone_noted && g.frames != base_frames) { phone_noted = 1; phone_stream_note(&g); }   /* beta.26: what the phone's stream is, once per session */
        if (g.published && !seen_frames) { seen_frames = 1; air_event(dcc_stage_ms(), "first video frame published to the slot", 1, g.last_frame); }
        if (g.idr && !seen_idr) { seen_idr = 1; air_event(dcc_stage_ms(), "first key frame published to the slot", 1, g.last_frame); }
        if ((st_reads & 63u) == 1u || (g.published && g.published <= 3u)) stage_flush();
    }
done:
    if (fd >= 0 && client_fd == fd) { client_fd = -1; close(fd); }
    dcc_rate_end(&rate, dcc_stage_ms());
    rate_state_write(dcc_stage_ms());
    dcc_alt111_ingress_stop();
    if (st_end > 1u) air_event(dcc_stage_ms(), "stream ended, reason code", 1, st_end);
    dcc_alt111_ingress_stats(&g);
    if (g.refused_length) dcc_stage_event_hex("airplay", dcc_stage_ms(), "first refused configuration body (hex; its size is the number)", g.refused_bytes, g.refused_length < 96u ? g.refused_length : 96u, 96);
    stage_flush();
    return NULL;
}

/* The phone talks to the radio over the family of the session's peer address (over the USB cable usually IPv6); the stock code opens every stream port in that
 * family, as the byte at session + 73 says it. Like the stock code here: 2 stays IPv4, anything else is IPv6 (24); an unreadable session means IPv4. If the port
 * cannot be opened in that family the other one is tried (beta.21). */
static int session_family(AirPlayReceiverSessionRef session)
{
    unsigned family;
    if (!session) return AF_INET_VALUE;
    family = ((const volatile uint8_t *)session)[SESSION_PEER_FAMILY_OFFSET];
    if (family == 0u) return AF_INET_VALUE;
    return family == (unsigned)AF_INET_VALUE ? AF_INET_VALUE : AF_INET6_VALUE;
}

static int start_receiver(AirPlayReceiverSessionRef session, uint64_t connection_id)
{
    int port = ALT_PORT;
    int family = session_family(session);
    st_family = (uint32_t)family;
    if (!master_valid) { st_fail_code = 1; return -1; }
    if (!server_socket_open) { st_fail_code = 2; return -1; }
    receiver_stop = 0;
    receive_ms = 0;
    recv_connected = 0;
    dcc_alt111_ingress_set_fps(CLUSTER_MAX_FPS);   /* the timeline of pictures without time stamps follows the rate offered to the phone */
    if (dcc_alt111_ingress_begin(master_key, connection_id)) { st_fail_code = 3; st_fail_detail = dcc_alt111_ingress_last_error(); return -1; }
    if (server_socket_open(family, SOCK_STREAM_VALUE, IPPROTO_TCP_VALUE,
                           -ALT_PORT, &port, -ALT_BUFFER, &listen_fd) &&
        (port = ALT_PORT, family = family == AF_INET_VALUE ? AF_INET6_VALUE : AF_INET_VALUE, st_family = (uint32_t)family,
         server_socket_open(family, SOCK_STREAM_VALUE, IPPROTO_TCP_VALUE, -ALT_PORT, &port, -ALT_BUFFER, &listen_fd))) {
        dcc_alt111_ingress_stop();
        listen_fd = -1;
        st_fail_code = 4;
        return -1;
    }
    if (pthread_create(&receiver_worker, NULL, receiver_thread, NULL)) {
        close(listen_fd); listen_fd = -1; dcc_alt111_ingress_stop(); st_fail_code = 5; return -1;
    }
    receiver_started = 1;
    return port;
}

static void stop_receiver(void)
{
    receiver_stop = 1;
    if (client_fd >= 0) {
        int fd = client_fd; client_fd = -1; (void)shutdown(fd, 2); close(fd);
    }
    if (listen_fd >= 0) {
        int fd = listen_fd; listen_fd = -1; (void)shutdown(fd, 2); close(fd);
    }
    if (receiver_started) {
        (void)pthread_join(receiver_worker, NULL);
        receiver_started = 0;
    }
    dcc_alt111_ingress_stop();
}

/* ---- the controller of the second display (beta.17, see dcc_altctl.h) ---- */
static pthread_t ctl_worker;
static volatile int ctl_running;
static volatile int ctl_stop;
static AirPlayReceiverSessionRef ctl_session;
static uint32_t ctl_base_frames, ctl_base_idr, ctl_base_loss;

/* beta.26: two threads now record into ctl: the controller thread and the receiver thread (the one requestUI), and the SDK thread that delivers a completion. A
 * small lock around the few lines that read or change ctl (never around a call into the SDK). */
static volatile int ctl_lock;
static void ctl_enter(void) { while (__sync_lock_test_and_set(&ctl_lock, 1)) delay(1); }
static void ctl_leave(void) { __sync_lock_release(&ctl_lock); }
static volatile int show_busy;   /* the receiver thread is inside show_by_receiver(): stop_control() waits for it before it gives the session back */

/* The commands of the controller. showUI (requestUI) and the key frame requests are those of dcc_altctl.h; DCC_NIGHT_ACTION is setNightMode for the second
 * display (arg = 1 night), DCC_MAPURL_ACTION is showUI with the uuid of the second display for a URL that changed while the phone was connected (AID2 build). */
static int is_request_ui(int action)
{
    return action == DCC_ALTCTL_SHOW;
}

/* One report of the button device, the way the CarPlay library itself sends it: type, uuid and hidReport stand at the top, there are no params. */
static CFMutableDictionaryRef playkey_request(uint32_t bits)
{
    uint8_t report[2];
    CFMutableDictionaryRef request;
    CFTypeRef data;
    if (!cf_data_new || !playkey_uuid[0]) return NULL;
    report[0] = (uint8_t)bits;
    report[1] = 0;
    request = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    data = request ? cf_data_new(NULL, report, 2) : NULL;
    if (!data) { if (request) cf_release(request); return NULL; }
    dict_set_string(request, "type", "hidSendReport");
    dict_set_string(request, "uuid", playkey_uuid);
    dict_set(request, "hidReport", data);
    cf_release(data);
    return request;
}

static CFMutableDictionaryRef control_request(int action, uint32_t arg)
{
    CFMutableDictionaryRef request = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    CFMutableDictionaryRef params = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    if (!request || !params) {
        if (request) cf_release(request);
        if (params) cf_release(params);
        return NULL;
    }
    /* beta.21: the stock code's own request for a screen UI is {type: requestUI, params: {url}} (AirPlayReceiverSessionRequestUI in libAirPlay.so builds exactly that,
     * without a uuid); the string "showUI" does not occur in the library at all. Our showUI was accepted with status 0 in beta.19 but cannot have assigned anything. */
    dict_set_string(request, "type", is_request_ui(action) ? "requestUI" : action == DCC_MAPURL_ACTION ? "showUI" : action == DCC_NIGHT_ACTION || action == DCC_COLOUR_MAIN_ACTION ? "setNightMode" : action == DCC_APPEAR_MAP_ACTION ? "mapAppearanceUpdate" : action == DCC_APPEAR_UI_ACTION ? "uiAppearanceUpdate" : action == DCC_ZOOM_ACTION ? "changeMapZoomLevel" : "forceKeyFrame");
    if (is_request_ui(action)) {
        dict_set_string(params, "url", alt_url_now);
    } else if (action == DCC_NIGHT_ACTION || action == DCC_COLOUR_MAIN_ACTION) {
        const CFTypeRef *flag = arg ? cf_true : cf_false;
        if (!flag || !*flag) {   /* no boolean constant: nothing can be sent (the caller counts a refusal) */
            cf_release(params);
            cf_release(request);
            return NULL;
        }
        if (action == DCC_NIGHT_ACTION) {
            dict_set_string(params, "uuid", CLUSTER_UUID);
            dict_set_string(params, "displayUUID", CLUSTER_UUID);
        }
        dict_set(params, "nightMode", *flag);
    } else if (action == DCC_APPEAR_MAP_ACTION || action == DCC_APPEAR_UI_ACTION) {
        dict_set_string(params, "uuid", CLUSTER_UUID);
        dict_set_i64(params, "appearanceMode", dcc_appear_mode(arg));
        dict_set_i64(params, "appearanceSetting", dcc_appear_set(arg));
    } else {
        dict_set_string(params, "uuid", CLUSTER_UUID);
        if (action == DCC_MAPURL_ACTION) dict_set_string(params, "url", alt_url_now);
        if (action == DCC_ZOOM_ACTION) dict_set_i64(params, "zoomDirection", (int64_t)arg);
        if (action == DCC_VIEWAREA_ACTION) {   /* 0.5.1.12: all four fields or nothing: a phone ignores the command without adjacentViewAreas */
            CFMutableArrayRef other = cf_array_new(NULL, 0, array_callbacks);
            CFTypeRef number;
            dict_set_string(request, "type", "updateViewArea");
            dict_set_i64(params, "viewAreaIndex", (int64_t)arg);
            dict_set_i64(params, "animationDurationMillis", 0);
            dict_set_i64(params, "mst2OtherArea", arg ? 0 : 1);      /* the only way to a number object here; taken out again below */
            number = dict_get(params, "mst2OtherArea");
            if (other && number) cf_array_append(other, number);
            dict_remove(params, "mst2OtherArea");
            if (!other || !number) {
                if (other) cf_release(other);
                cf_release(params);
                cf_release(request);
                return NULL;
            }
            dict_set(params, "adjacentViewAreas", other);
            cf_release(other);
        }
    }
    dict_set(request, "params", params);
    cf_release(params);
    return request;
}

static void control_completion(OSStatus status, CFDictionaryRef response, void *context)
{
    int action = (int)(uintptr_t)context;
    (void)response;
    if (action == DCC_MAPURL_KEY_ACTION) {
        extra_busy = 0;
        return;
    }
    if (colour_wait == action) {      /* a command of the colour test */
        colour_wait = 0;
        extra_busy = 0;
        if (status) { ++colour.failed; colour_note("the phone refused the command, status", 1, (uint32_t)status); }
        return;
    }
    if (action == DCC_PLAYKEY_PRESS_ACTION || action == DCC_PLAYKEY_RELEASE_ACTION) {
        extra_busy = 0;
        dcc_playkey_done(&playkey, (int32_t)status);
        if (playkey.ok + playkey.failed <= 8u) air_event(dcc_stage_ms(), "play keys: report answered, status (0 = the phone accepted)", 1, (uint32_t)status);
        return;
    }
    if (action == DCC_APPEAR_MAP_ACTION || action == DCC_APPEAR_UI_ACTION) {
        extra_busy = 0;
        dcc_appear_done(&appear, action, (int32_t)status);
        if (appear.ok + appear.failed <= 12u) air_event(dcc_stage_ms(), action == DCC_APPEAR_MAP_ACTION ? "mapAppearanceUpdate answered, status (0 = the phone accepted)" : "uiAppearanceUpdate answered, status (0 = the phone accepted)", 1, (uint32_t)status);
        return;
    }
    if (action == DCC_VIEWAREA_ACTION) {
        extra_busy = 0;
        dcc_viewarea_done(&viewarea, (int32_t)status);
        if (viewarea.ok + viewarea.failed <= 12u) air_event(dcc_stage_ms(), "updateViewArea answered, status (0 = the phone accepted)", 1, (uint32_t)status);
        return;
    }
    if (action == DCC_NIGHT_ACTION || action == DCC_MAPURL_ACTION || action == DCC_ZOOM_ACTION) {
        extra_busy = 0;
        if (action == DCC_ZOOM_ACTION) {
            dcc_zoom_done(&zoom, (int32_t)status);
            if (zoom.ok + zoom.failed == 1u) air_event(dcc_stage_ms(), "changeMapZoomLevel answered, status (0 = the phone accepted)", 1, (uint32_t)status);
        } else if (action == DCC_NIGHT_ACTION) {
            dcc_night_done(&night, (int32_t)status);
            if (night.ok + night.failed <= 6u) air_event(dcc_stage_ms(), "setNightMode answered, status (0 = the phone accepted)", 1, (uint32_t)status);
        } else {
            dcc_urlwatch_done(&urlwatch, (int32_t)status);
            if (urlwatch.ok + urlwatch.failed <= 12u) air_event(dcc_stage_ms(), "showUI for the cluster answered, status (0 = the phone accepted)", 1, (uint32_t)status);
        }
        return;
    }
    ctl_enter();
    dcc_altctl_done(&ctl, action, (int32_t)status);
    ctl_leave();
    if (action == DCC_ALTCTL_SHOW) {
        st_show_status = (uint32_t)status;
        if (status) ++st_show_failed; else ++st_show_ok;
        if (st_show_ok + st_show_failed == 1u) air_event(dcc_stage_ms(), "showUI answered, status (0 = the phone accepted)", 1, (uint32_t)status);
    } else if (action == DCC_ALTCTL_KEYFRAME) {
        st_key_status = (uint32_t)status;
        if (status) ++st_key_failed; else ++st_key_ok;
        if (st_key_ok + st_key_failed == 1u) air_event(dcc_stage_ms(), "forceKeyFrame answered, status (0 = the phone accepted)", 1, (uint32_t)status);
    } else if (ctl.rec_ok + ctl.rec_failed == 1u) {   /* a recovery request: dcc_altctl_done() has counted it */
        air_event(dcc_stage_ms(), "recovery forceKeyFrame answered, status (0 = the phone accepted)", 1, (uint32_t)status);
    }
}

/* Hands one command to the SDK. Returns its result (0 = queued; the completion follows), -1 when it could not be built or sent. */
static OSStatus control_send(int action, uint32_t arg)
{
    CFMutableDictionaryRef request = action == DCC_PLAYKEY_PRESS_ACTION || action == DCC_PLAYKEY_RELEASE_ACTION ? playkey_request(arg) : control_request(action, arg);
    OSStatus e = -1;
    if (request && send_command && ctl_session)
        e = send_command(ctl_session, request, control_completion, (void *)(uintptr_t)action);
    if (request) cf_release(request);
    return e;
}

/* showUI went out (from the controller thread or from the receiver thread): the counters, and one event for the first one. */
static void show_sent_note(OSStatus e)
{
    ++st_show_sent;
    if (e) { ++st_show_refused; st_show_status = (uint32_t)e; }
    if (st_show_sent == 1u) air_event(dcc_stage_ms(), "showUI sent, SendCommand result (0 = queued)", 1, (uint32_t)e);
}

/* beta.26: the ONE requestUI of a session, sent from the receiver thread right after accept() on the stream port (the stock code sends it in the same place).
 * The controller thread sends one only when this did not happen (the phone connected late or the controller was not running yet); it repeats it only after an
 * error (dcc_altctl.h). The reservation (ctl.pending) is taken under the lock BEFORE the call, so exactly one of the two threads sends it. */
static void show_by_receiver(void)
{
    uint32_t waited = 0, now;
    int ok;
    OSStatus e;
    show_busy = 1;
    __sync_synchronize();
    /* The controller starts right after the SETUP answer was built, and the phone learns the port only from that answer: it is running long before accept() succeeds. */
    while (!ctl_stop && !(ctl_running && ctl_session && send_command) && waited < 1000u && !receiver_stop) { delay(5); waited += 5u; }
    if (ctl_stop || receiver_stop || !ctl_running || !ctl_session || !send_command) { ++st_show_direct_skipped; show_busy = 0; return; }
    if (waited) ++st_show_direct_late;
    now = dcc_stage_ms();
    ctl_enter();
    ok = !ctl.show_sent && !ctl.pending;
    if (ok) { ctl.pending = DCC_ALTCTL_SHOW; ctl.last_sent = now; }
    ctl_leave();
    if (!ok) { ++st_show_direct_skipped; show_busy = 0; return; }
    e = control_send(DCC_ALTCTL_SHOW, 0);
    ctl_enter();
    dcc_altctl_sent(&ctl, DCC_ALTCTL_SHOW, now, (int32_t)e);
    if (e) ctl.pending = 0;   /* a refusal leaves nothing in flight */
    ctl_leave();
    ++st_show_direct;
    show_sent_note(e);
    show_busy = 0;
}

/* beta.26: what the phone's stream is, from its first picture of a session: profile, constraint flags, level, picture size (after the cropping rectangle),
 * number of reference pictures (dcc_phone_sps.h). Numbers only. The factory stream of this cluster is Baseline, level 3.1, 800 x 480, one reference picture. */
static void phone_stream_note(const struct dcc_alt111_stats *g)
{
    struct dcc_phone_sps sps;
    char text[160];
    unsigned n = 0;
    uint32_t length = g->config_length < (uint32_t)sizeof(g->config_bytes) ? g->config_length : (uint32_t)sizeof(g->config_bytes);
#define PUT(label, v) do { n = dcc_stage_text(text, sizeof(text), n, label); n = dcc_stage_number(text, sizeof(text), n, (uint32_t)(v)); } while (0)
    ++st_ph_logged;
    if (!length) {
        ++st_ph_noconfig;
        air_event(dcc_stage_ms(), "phone stream: the first picture came without a configuration packet, nothing to read", 0, 0);
        return;
    }
    if (dcc_phone_sps_from_avcc(g->config_bytes, length, &sps)) {
        ++st_ph_unreadable;
        st_ph_profile = g->cfg_profile; st_ph_level = g->cfg_level; st_ph_flags = 0; st_ph_width = st_ph_height = st_ph_refs = 0;
        n = dcc_stage_text(text, sizeof(text), n, "phone stream, first picture: the SPS could not be read, from the avcC header:");
        PUT(" profile=", g->cfg_profile); PUT(" level=", g->cfg_level);
        text[n] = 0;
        air_event(dcc_stage_ms(), text, 0, 0);
        return;
    }
    st_ph_profile = sps.profile; st_ph_flags = sps.flags; st_ph_level = sps.level; st_ph_width = sps.width; st_ph_height = sps.height; st_ph_refs = sps.refs;
    n = dcc_stage_text(text, sizeof(text), n, "phone stream, first picture:");
    PUT(" profile=", sps.profile); PUT(" constraint_flags=", sps.flags); PUT(" level=", sps.level);
    PUT(" size=", sps.width); PUT("x", sps.height); PUT(" coded=", sps.coded_width); PUT("x", sps.coded_height);
    PUT(" ref_frames=", sps.refs); PUT(" frame_mbs_only=", sps.frame_mbs_only);
    text[n] = 0;
    air_event(dcc_stage_ms(), text, 0, 0);
#undef PUT
}

/* The URL of the option files, again: when its state word changed while a session runs, it is built anew; requestUI follows from control_extra(). */
static void url_poll(void)
{
    struct dcc_mapmode m;
    uint32_t word;
    if (run.level != '3' || !urlwatch.valid) return;
    if (!switch_on(DCC_MAPURL_SWITCH)) { ++st_mode_switch_off; return; }
    ++st_mode_polls;
    read_modes(&m);
    word = dcc_mapurl_word(&m);
    if (!dcc_urlwatch_change(&urlwatch, word, ctl.show_sent > 0u)) return;
    note_modes(&m);
    if (dcc_mapurl_build(&m, url_live, sizeof(url_live))) { alt_url_now = url_live; instructions_write(url_live, 0); }
    if (urlwatch.changes <= 12u) air_event(dcc_stage_ms(), "option file changed while connected, URL built again, state word", 1, word);
}

/* What the zoom keys of the steering wheel have counted since the last look; no file yet = nothing pressed so far. */
static void zoom_poll(void)
{
    char text[DCC_ZOOM_FILE_BYTES + 1u];
    uint32_t in = 0, out = 0;
    int n;
    if (zoom_mode == 'x') { zoom.valid = 0; zoom.pending = 0; return; }
    n = read_text(DCC_ZOOM_FILE, text, sizeof(text));
    if (n < 0 || dcc_zoom_parse(text, (unsigned)n, &in, &out)) dcc_zoom_observe(&zoom, in, out);
}

static void playkey_poll(uint32_t now)
{
    char text[DCC_PLAYKEY_FILE_BYTES + 1u], letter = 0;
    uint32_t count = 0;
    int n = read_text(DCC_PLAYKEY_FILE, text, sizeof(text));
    if (n < 0 || dcc_playkey_parse(text, (unsigned)n, &count, &letter)) dcc_playkey_observe(&playkey, now, count, letter);
}

/* Play and pause: 1 = a report went out in this turn. */
static int playkey_turn(uint32_t now, int ready)
{
    int report, e;
    playkey_poll(now);
    report = dcc_playkey_step(&playkey, now, ready, playkey_uuid[0] != 0);
    if (report < 0) return 0;
    e = control_send(report ? DCC_PLAYKEY_PRESS_ACTION : DCC_PLAYKEY_RELEASE_ACTION, (uint32_t)report);
    dcc_playkey_sent(&playkey, now, report, e);
    if (!e) { extra_busy = 1; extra_sent_at = now; }
    if (report && playkey.sent + playkey.refused <= 12u) {
        air_event(dcc_stage_ms(), "play keys: pressed (32 = play, 64 = pause, 128 = play/pause)", 1, (uint32_t)report);
        if (e) air_event(dcc_stage_ms(), "play keys: SendCommand refused it, result", 1, (uint32_t)e);
        stage_flush();
    }
    return 1;
}

/* AID2 build: a picture that stands still is asked after (dcc_silence.h). 1 = a command went out. */
static int silence_turn(uint32_t now, int ready)
{
    struct dcc_alt111_stats g;
    uint32_t was = silence.lost;
    int what, e;
    dcc_alt111_ingress_stats(&g);
    what = dcc_silence_step(&silence, now, g.frames - ctl_base_frames, g.keepalives, ready && recv_connected && !ctl.rec_open);
    if (silence.lost != was) {
        int fd = open(DCC_SILENCE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd < 0 || write(fd, silence.lost ? "1\n" : "0\n", 2) != 2) ++st_silence_file;
        if (fd >= 0) close(fd);
        if (silence.losses <= 6u) air_event(dcc_stage_ms(), silence.lost ? "the phone does not send the map any more and does not answer: factory map, times so far" : "the phone sends the map again, times lost so far", 1, silence.losses);
        stage_flush();
    }
    if (what == DCC_SILENCE_NONE) return 0;
    e = control_send(what == DCC_SILENCE_SHOW ? DCC_MAPURL_ACTION : DCC_MAPURL_KEY_ACTION, 0);
    if (!e) { extra_busy = 1; extra_sent_at = now; }
    if (what == DCC_SILENCE_SHOW) {
        dcc_urlwatch_sent(&urlwatch, now, e);
        if (silence.shows <= 6u) air_event(dcc_stage_ms(), "no answer to two key frame requests: the phone is asked to draw the map anew, SendCommand result (0 = queued)", 1, (uint32_t)e);
        stage_flush();
    }
    return 1;
}

/* AID2 build: the colour test. 1 = it has the connection for itself: no other command for the colours goes out. */
static int colour_turn(uint32_t now, int ready, int map)
{
    static int noted;
    uint32_t round;
    int e;
    if (!colour_want) { if (colour.on) { colour.on = 0; dcc_alt111_ingress_picture(NULL); } return 0; }
    if (!colour.on) {
        round = colour_round();
        if (round >= DCC_COLOUR_ROUNDS || dcc_colour_form(round) != colour_form) return 0;
        dcc_colour_begin(&colour, round);
        noted = -1;
    }
    e = dcc_colour_next(&colour, now, ready, map, dcc_alt111_ingress_pictures());
    if (colour.phase == 1u && noted != (int)colour.step) {
        noted = (int)colour.step;
        colour_note("begins, pictures stored so far", 1, dcc_alt111_ingress_pictures());
    }
    if (e == DCC_COLOUR_SEND) {
        colour_wait = colour.action;
        extra_busy = 1; extra_sent_at = now;
        e = control_send(colour.action, colour.arg);
        if (e) { colour_wait = 0; extra_busy = 0; ++colour.refused; colour_note("SendCommand refused it, result", 1, (uint32_t)e); } else ++colour.sent;
    } else if (e == DCC_COLOUR_TAKE) {
        colour_file[DCC_COLOUR_DIGITS] = (char)('0' + colour.round);
        colour_file[DCC_COLOUR_DIGITS + 1u] = (char)('0' + colour.step);
        dcc_alt111_ingress_picture(colour_file);
        extra_busy = 1; extra_sent_at = now;
        if (control_send(DCC_MAPURL_KEY_ACTION, 0)) extra_busy = 0;
    } else if (e == DCC_COLOUR_END) {
        char text[2];
        int fd = open(DCC_COLOUR_ROUND_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        text[0] = (char)('1' + colour.round); text[1] = '\n';
        if (fd >= 0) { (void)write(fd, text, 2); close(fd); }
        dcc_alt111_ingress_picture(NULL);
        colour_note("round over, pictures stored so far", 1, dcc_alt111_ingress_pictures());
        stage_flush();
    }
    return 1;
}

/* The commands besides those of dcc_altctl.h, at most one per call and only when nothing else is in flight: night mode first, then play and pause, a changed URL, zoom. */
static void control_extra(uint32_t now, int night_on, int map)
{
    int e, ready, test;
    if (extra_busy && now - extra_sent_at >= DCC_ALTCTL_PENDING_MS) extra_busy = 0;   /* a completion that never came */
    ready = !extra_busy && !ctl.pending && ctl_session && send_command;
    test = colour_turn(now, ready, map);
    if (test) { ready = !extra_busy && !ctl.pending && ctl_session && send_command; night_on = 0; }
    if (night_on && dcc_night_step(&night, now, ready)) {   /* beta.26: from the first step of the controller (the SETUP that accepted stream 111), not only after the phone connected and showUI went out */
        uint32_t value = night.next;
        e = control_send(DCC_NIGHT_ACTION, value);
        dcc_night_sent(&night, now, value, e);
        if (!e) { extra_busy = 1; extra_sent_at = now; }
        if (night.tries == 1u) air_event(dcc_stage_ms(), "setNightMode sent to the phone (1 = night), SendCommand result follows", 1, value);
        if (night.sent + night.refused == 1u) air_event(dcc_stage_ms(), "setNightMode: first SendCommand result (0 = queued)", 1, (uint32_t)e);
        if (night.kick == 2u) air_event(dcc_stage_ms(), "map colours: night for a moment, then day again (for map programs that only react to a change)", 0, 0);
        stage_flush();
        return;
    }
    e = dcc_appear_step(&appear, now, ready && night_on && appear_on && night.known && !night.kick, appear_value());
    if (e) {
        int action = e;
        uint32_t value = appear_value();
        e = control_send(action, value);
        dcc_appear_sent(&appear, action, now, e);
        if (!e) { extra_busy = 1; extra_sent_at = now; }
        if (appear.sent + appear.refused <= 12u) air_event(dcc_stage_ms(), action == DCC_APPEAR_MAP_ACTION ? "mapAppearanceUpdate sent, mode + 2 * setting (mode 1 = dark)" : "uiAppearanceUpdate sent, mode + 2 * setting (mode 1 = dark)", 1, value);
        stage_flush();
        return;
    }
    if (playkey_turn(now, ready)) return;
    if (silence_turn(now, ready)) return;
    if (dcc_urlwatch_again(&urlwatch, now, ctl.show_sent > 0u) && urlwatch.agains <= 12u) air_event(dcc_stage_ms(), "second request for the cluster display of this connection is due (0.5.1.5), so far", 1, urlwatch.agains);
    e = dcc_urlwatch_step(&urlwatch, now, ready && ctl.show_sent > 0u);
    if (dcc_urlwatch_key(&urlwatch, now, ready)) {
        if (!control_send(DCC_MAPURL_KEY_ACTION, 0)) { extra_busy = 1; extra_sent_at = now; }
        return;
    }
    if (e) {
        e = control_send(DCC_MAPURL_ACTION, 0);
        dcc_urlwatch_sent(&urlwatch, now, e);
        if (!e) { extra_busy = 1; extra_sent_at = now; }
        if (urlwatch.sent + urlwatch.refused <= 12u) air_event(dcc_stage_ms(), "showUI for the cluster sent, SendCommand result (0 = queued)", 1, (uint32_t)e);
        stage_flush();
        return;
    }
    if (disp_wide_on && schema_now == 1u) {   /* 0.5.1.12: the cluster changed its view (only the default description names two areas): the phone is asked to use the other view area */
        dcc_viewarea_observe(&viewarea, dcc_viewarea_index(view_car), now);
        if (dcc_viewarea_step(&viewarea, now, ready && map)) {
            uint32_t index = viewarea.want;
            e = control_send(DCC_VIEWAREA_ACTION, index);
            dcc_viewarea_sent(&viewarea, now, index, e);
            if (!e) { extra_busy = 1; extra_sent_at = now; }
            if (viewarea.sent + viewarea.refused <= 12u) air_event(dcc_stage_ms(), index ? "updateViewArea sent: the wide area (cluster shows the wide view), SendCommand result (0 = queued)" : "updateViewArea sent: the narrow area (cluster shows the big dials), SendCommand result (0 = queued)", 1, (uint32_t)e);
            stage_flush();
            return;
        }
    }
    zoom_poll();
    e = dcc_zoom_step(&zoom, now, ready && ctl.show_sent > 0u);
    if (e) {
        st_zoom_last = dcc_zoom_direction(e, zoom_mode);
        e = control_send(DCC_ZOOM_ACTION, st_zoom_last);
        dcc_zoom_sent(&zoom, now, e);
        if (!e) { extra_busy = 1; extra_sent_at = now; }
        if (zoom.sent + zoom.refused == 1u) air_event(dcc_stage_ms(), "changeMapZoomLevel sent, SendCommand result (0 = queued)", 1, (uint32_t)e);
    }
}

static void *control_thread(void *unused)
{
    uint32_t tick = 0, pause_ms = DCC_ALTCTL_TICK_SHOW_MS;
    int32_t to_switch = 0, to_poll = 0;   /* milliseconds until the switches / the option files are looked at again (beta.25: the pause is no longer a fixed 100) */
    int night_on = 1, night_rearmed = 0, night_kicked = 0;
    (void)unused;
    while (!ctl_stop) {
        struct dcc_alt111_stats g;
        struct dcc_altctl_progress progress;
        uint32_t now = dcc_stage_ms();
        int action;
        if (!now) now = (tick += pause_ms);   /* no clock on this radio: count the sleeps instead */
        dcc_alt111_ingress_stats(&g);
        progress.connected = recv_connected;
        progress.frames = g.frames - ctl_base_frames;
        progress.key_frames = g.idr - ctl_base_idr;
        progress.loss_events = g.need_events + g.loss_events - ctl_base_loss;   /* requests of the gate in the NavigationServer + episodes on this side */
        if (!night_rearmed && recv_connected) {   /* beta.26: the phone has connected: a setNightMode that did not go through before is tried again at once */
            night_rearmed = 1;
            if (night.known && !night.sent_valid) { night.tries = 0; night.gave_up_flag = 0; }
        }
        if (!night_kicked && night_on && progress.key_frames && night.known) { night_kicked = 1; dcc_night_kick(&night, now); dcc_appear_again(&appear, now + DCC_NIGHT_KICK_WAIT_MS + DCC_NIGHT_KICK_GAP_MS + 700u); }   /* AID2 build: the map is there now */
        ctl_enter();
        action = dcc_altctl_step(&ctl, now, &progress);
        if (action == DCC_ALTCTL_SHOW) { ctl.pending = DCC_ALTCTL_SHOW; ctl.last_sent = now; }   /* reserved: the receiver thread sends no requestUI of its own now */
        ctl_leave();
        if (action) {
            OSStatus e = control_send(action, 0);
            ctl_enter();
            dcc_altctl_sent(&ctl, action, now, (int32_t)e);
            if (action == DCC_ALTCTL_SHOW && e) ctl.pending = 0;
            ctl_leave();
            if (action == DCC_ALTCTL_SHOW) {
                show_sent_note(e);
            } else if (action == DCC_ALTCTL_KEYFRAME) {
                ++st_key_sent;
                if (e) { ++st_key_refused; st_key_status = (uint32_t)e; }
                if (st_key_sent == 1u) air_event(dcc_stage_ms(), "forceKeyFrame sent, SendCommand result (0 = queued)", 1, (uint32_t)e);
            } else if (ctl.rec_tries == 1u && ctl.rec_episodes <= 3u) {   /* the first request of each of the first three episodes (the log must not fill up) */
                air_event(dcc_stage_ms(), "recovery: a key frame was lost or dropped, forceKeyFrame sent, loss episodes so far", 1, g.need_events + g.loss_events);
            }
            stage_flush();
        } else {
            if (to_switch <= 0) {
                char z = first_char_of(DCC_ZOOM_SWITCH);
                zoom_mode = (z == 'u' || z == 'U') ? 'u' : (z == 'x' || z == 'X' || z == '0') ? 'x' : 'n';
                night_on = switch_on(DCC_NIGHT_FILE); colour_want = colour_wanted(); to_switch = 1000;
                if (night_on) night_decide();
                view_car = disp_wide_on && schema_now == 1u ? first_char_of(DCC_VIEWAREA_CAR_FILE) : 0;
            }   /* the night switch once a second, the option files every DCC_MAPURL_POLL_MS */
            if (to_poll <= 0) { url_poll(); to_poll = (int32_t)DCC_MAPURL_POLL_MS; }
            to_switch -= (int32_t)pause_ms;
            to_poll -= (int32_t)pause_ms;
            control_extra(now, night_on, recv_connected && progress.key_frames);
        }
        pause_ms = dcc_altctl_pause_ms(&ctl, progress.key_frames);   /* 20 ms until showUI went out, 50 ms while an episode is open or no key frame exists, else 100 ms */
        delay(pause_ms);
    }
    return NULL;
}

static void stop_control(void)
{
    if (!ctl_running) return;
    ctl_stop = 1;
    (void)pthread_join(ctl_worker, NULL);
    ctl_running = 0;
    __sync_synchronize();
    while (show_busy) delay(1);   /* beta.26: the receiver thread may be inside its requestUI: the session stays until it is out (it looks at ctl_stop first) */
    if (ctl_session) { cf_release(ctl_session); ctl_session = NULL; }
}

/* Started by the SETUP that accepted stream 111. Holds one reference to the session for as long as it runs (so the session cannot be freed under
 * a SendCommand); stop_control() gives it back and is called before the stock TearDown. No thread is started in DT_INIT (see the tests). */
static void start_control(AirPlayReceiverSessionRef session)
{
    struct dcc_alt111_stats g;
    stop_control();
    if (!send_command || !cf_retain || !session) { st_ctl_fail = 1; return; }
    dcc_alt111_ingress_stats(&g);
    ctl_base_frames = g.frames;
    ctl_base_idr = g.idr;
    ctl_base_loss = g.need_events + g.loss_events;
    dcc_altctl_begin(&ctl, dcc_stage_ms());
    dcc_night_begin(&night);
    dcc_appear_begin(&appear);
    appear_on = appear_wanted();
    colour.on = 0;
    colour_wait = 0;
    colour_want = colour_wanted();
    dcc_alt111_ingress_picture(NULL);
    if (first_char_of(DCC_SILENCE_FILE) == '1') { int fd = open(DCC_SILENCE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666); if (fd >= 0) { (void)write(fd, "0\n", 2); close(fd); } }
    dcc_silence_begin(&silence);
    dcc_zoom_begin(&zoom);
    dcc_viewarea_begin(&viewarea);
    dcc_playkey_begin(&playkey);
    extra_busy = 0;
    ctl_session = (AirPlayReceiverSessionRef)cf_retain((CFTypeRef)session);
    ctl_stop = 0;
    if (pthread_create(&ctl_worker, NULL, control_thread, NULL)) {
        if (ctl_session) cf_release(ctl_session);
        ctl_session = NULL;
        st_ctl_fail = 2;
        return;
    }
    ctl_running = 1;
    ++st_ctl_started;
}

static OSStatus hooked_setup_impl(AirPlayReceiverSessionRef session,
                             CFDictionaryRef request,
                             CFDictionaryRef *out_response)
{
    CFDictionaryRef response = NULL;
    CFDictionaryRef alt;
    OSStatus result;
    int64_t connection_id = 0;
    uint32_t schema;
    int port;
    if (!stock_setup) return -1;
    result = stock_setup(session, request, &response);
    ++st_setup;
    if (result || !enabled || !response) goto done;
    if (dcc_guard_killed()) { ++st_killed; goto done; }
    ap_connection_begin();
    if (!ap_acts()) {   /* level 0 or off: the stock answer goes out untouched */
        if (st_setup <= 3u) air_event(dcc_stage_ms(), "SETUP: stock answer sent unchanged, level (9 = off)", 1, level_number(run.level));
        goto done;
    }
    if (cluster_off()) { ++st_mode_off_setup; goto done; }   /* carplay.cluster says off: the stock SETUP answer */
    if (ap_sender_ok()) start_sender_once();
    schema = schema_now ? schema_now : 1u;
    /* Which capability list the response carries follows the schema of the connection: C replaces it in every response (the reference project
     * does), B names it only in the response that answers eventPort (as perkthefox's), A appends. */
    if (schema == 3u) set_features((CFMutableDictionaryRef)response);
    else if (schema != 2u || dict_get(response, "eventPort")) add_features((CFMutableDictionaryRef)response);
    alt = find_alt(request);
    {   /* beta.25: the ID is a 64-bit salt that may have the top bit set; only 0 / unreadable is unusable (dcc_setup_id.h), and the two causes are told apart */
        uint64_t usable = 0;
        int read_failed = alt ? dict_i64(alt, "streamConnectionID", &connection_id) : 0;
        int verdict = dcc_setup_id_judge(alt != NULL, read_failed, connection_id, &usable);
        if (verdict == DCC_SETUP_ID_NO_STREAM) {
            if (st_setup == 1u || (st_setup <= 4u && !st_setup_alt))
                air_event(dcc_stage_ms(), "SETUP answered without a second-display stream (phone did not ask for it)", 1, st_setup);
            goto done;
        }
        if (verdict == DCC_SETUP_ID_BAD) {
            ++st_setup_alt_bad_id;
            if (st_setup_alt_bad_id <= 3u)
                air_event(dcc_stage_ms(), "SETUP holds the second-display stream (111), but its streamConnectionID is missing or 0: not used, stock answer", 1, st_setup);
            goto done;
        }
        connection_id = (int64_t)usable;
    }
    ++st_setup_alt;
    ++st_schema_alt[schema];
    st_key_at_setup = (uint32_t)master_valid;
    st_conn_id = (uint32_t)connection_id;
    air_event(dcc_stage_ms(), master_valid ? "SETUP asks for the second-display stream (111), master key known" :
                                                     "SETUP asks for the second-display stream (111), master key NOT captured", 0, 0);
    stop_control();
    stop_receiver();
    port = start_receiver(session, (uint64_t)connection_id);
    if (port > 0) {
        ++st_recv_ok;
        append_alt_response((CFMutableDictionaryRef)response, alt, port);
        air_event(dcc_stage_ms(), "stream receiver listening on port", 1, (uint32_t)port);
        air_event(dcc_stage_ms(), "stream port family (2 IPv4, 24 IPv6)", 1, st_family);
        start_control(session);
    } else {
        ++st_recv_fail;
        air_event(dcc_stage_ms(), "stream receiver NOT started, reason code", 1, st_fail_code);
        if (st_fail_detail) air_event(dcc_stage_ms(), "stream receiver NOT started, detail bits", 1, st_fail_detail);
    }
done:
    stage_flush();
    if (out_response) *out_response = response;
    else if (response) cf_release(response);
    return result;
}

/* TearDown. The stock function does not know stream 111: a request that holds it alone is not passed on at all (and says "not done": the session
 * lives on), one that holds it among other streams is passed on without it (this is what the reference project does). A teardown of the whole
 * session (no request, or a request without streams) also ends the controller and the receiver, and it ends the connection for the attempt
 * journal (dcc_ap.h): the stock TearDown runs first, the verdict on the connection (and its fsync) after it. */
static void hooked_teardown_impl(AirPlayReceiverSessionRef session,
                            CFDictionaryRef request, OSStatus reason,
                            Boolean *out_done)
{
    unsigned others = 0, alt;
    if (!enabled) {
        if (stock_teardown) stock_teardown(session, request, reason, out_done);
        return;
    }
    alt = count_streams(request, &others);
    if (alt) {
        ++st_td_alt;
        stop_control();
        stop_receiver();
        if (!others) {
            ++st_td_alt_only;
            if (out_done) *out_done = 0;
            stage_flush();
            return;
        }
        {
            CFMutableDictionaryRef stripped = clone_without_alt(request);
            if (stripped) ++st_td_stripped;
            if (stock_teardown) stock_teardown(session, stripped ? (CFDictionaryRef)stripped : request, reason, out_done);
            if (stripped) cf_release(stripped);
        }
        stage_flush();
        return;
    }
    if (!request || !dict_get(request, "streams")) {
        ++st_td_full;
        stop_control();
        stop_receiver();
        air_event(dcc_stage_ms(), "TearDown of the whole session, status", 1, (uint32_t)reason);
        stage_flush();
        if (stock_teardown) stock_teardown(session, request, reason, out_done);
        ap_connection_end();
        return;
    }
    if (stock_teardown) stock_teardown(session, request, reason, out_done);
}

/* PlatformControl: the stock function is called first and always. For the phone's suggestUI the stock answer is "not handled" (the radio has no
 * second display of its own); while stream 111 is up the answer to the phone is success instead, as the reference project does. Every command
 * name is recorded once with the stock status: this is also the first look at what a current iPhone sends. */
static const char *command_name(CFStringRef command, char *buffer, unsigned capacity)
{
    buffer[0] = 0;
    if (!command || !cf_string_get) return buffer;
    if (!cf_string_get(command, buffer, (CFIndex)capacity, CF_UTF8)) buffer[0] = 0;
    return buffer;
}

static int same_text(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static void note_command(const char *name, OSStatus status)
{
    static char seen[10][32];
    static unsigned seen_count;
    char text[96];
    unsigned i, n;
    for (i = 0; i < seen_count; ++i) if (same_text(seen[i], name)) return;
    if (seen_count >= 10u) return;
    for (n = 0; name[n] && n < 31u; ++n) seen[seen_count][n] = name[n];
    seen[seen_count][n] = 0;
    ++seen_count;
    n = dcc_stage_text(text, sizeof(text), 0, "PlatformControl command seen: ");
    n = dcc_stage_text(text, sizeof(text), n, name[0] ? name : "(unreadable)");
    n = dcc_stage_text(text, sizeof(text), n, ", stock status");
    text[n] = 0;
    air_event(dcc_stage_ms(), text, 1, (uint32_t)status);
}

static OSStatus hooked_platform_control_got(AirPlayReceiverSessionRef session, uint32_t flags, CFStringRef command, CFTypeRef qualifier,
                                            CFDictionaryRef params, CFDictionaryRef *out_params)
{
    OSStatus e;
    char name[40];
    ++st_via_got;
    e = stock_platform_control ? stock_platform_control(session, flags, command, qualifier, params, out_params) : -1;
    if (!enabled) return e;
    ++st_pc_calls;
    command_name(command, name, sizeof(name));
    note_command(name, e);
    if (same_text(name, "suggestUI")) {
        ++st_pc_suggest;
        st_pc_status = (uint32_t)e;
        /* beta.21: the stock answer is passed on as it is (beta.17 to beta.20 turned "not handled" into "done" here; nothing in the stock code does that) */
    }
    return e;
}

/* The fifth hook (beta.25): the radio's own day/night call. The stock function runs first and its result is passed on unchanged; only then is the new value
 * handed to dcc_night.h, and the controller thread sends setNightMode for the second display with its next step (at most 100 ms later, the same path as at the
 * start of a session). Nothing here sends, waits or takes a lock; the value is written as plain words, like the /info path does. Off with the RAM switch
 * DCC_NIGHT_FILE (the call is then only counted). */
static OSStatus hooked_night_mode_got(AirPlayReceiverSessionRef session, uint32_t night_flag, command_done_fn done, void *context)
{
    OSStatus e;
    uint32_t value;
    int changed;
    ++st_via_got;
    e = stock_night_mode ? stock_night_mode(session, night_flag, done, context) : -1;
    if (!enabled || dcc_guard_killed()) return e;
    ++st_night_hook_calls;
    value = dcc_night_flag(night_flag);
    st_night_hook_last = value;
    if (!switch_on(DCC_NIGHT_FILE)) { ++st_night_hook_off; return e; }
    changed = dcc_night_call(&radio_night, night_flag);
    night_decide();
    if (changed) ++st_night_hook_changes;
    if (st_night_hook_calls == 1u || (changed && st_night_hook_events < 6u)) {   /* the first call and the first changes: the log must not fill up */
        ++st_night_hook_events;
        air_event(dcc_stage_ms(), "night mode: the radio called SetNightMode, now (1 = night)", 1, value);
        air_event(dcc_stage_ms(), "night mode: SetNightMode stock result (0 = done)", 1, (uint32_t)e);
    }
    return e;
}

/* Two entry points per hook, one for each layer, only to count which one the calls arrive through (see st_via_got/st_via_patch). */
static CFDictionaryRef hooked_server_info_got(AirPlayReceiverSessionRef session, CFArrayRef properties, uint8_t *mac, OSStatus *error)
{
    ++st_via_got;
    return hooked_server_info_impl(session, properties, mac, error);
}

static CFDictionaryRef hooked_server_info_patch(AirPlayReceiverSessionRef session, CFArrayRef properties, uint8_t *mac, OSStatus *error)
{
    ++st_via_patch;
    return hooked_server_info_impl(session, properties, mac, error);
}

static OSStatus hooked_setup_got(AirPlayReceiverSessionRef session, CFDictionaryRef request, CFDictionaryRef *out_response)
{
    ++st_via_got;
    return hooked_setup_impl(session, request, out_response);
}

static OSStatus hooked_setup_patch(AirPlayReceiverSessionRef session, CFDictionaryRef request, CFDictionaryRef *out_response)
{
    ++st_via_patch;
    return hooked_setup_impl(session, request, out_response);
}

static void hooked_teardown_got(AirPlayReceiverSessionRef session, CFDictionaryRef request, OSStatus reason, Boolean *out_done)
{
    ++st_via_got;
    hooked_teardown_impl(session, request, reason, out_done);
}

static void hooked_teardown_patch(AirPlayReceiverSessionRef session, CFDictionaryRef request, OSStatus reason, Boolean *out_done)
{
    ++st_via_patch;
    hooked_teardown_impl(session, request, reason, out_done);
}

/* The GOT slots are written once in the constructor. If a later call finds one of them changed (a loader that binds late), it is written
 * again and counted: the report then says so instead of leaving a hook that is silently never called. */
static void *got_entry(unsigned index)
{
    return index == 0 ? (void *)hooked_server_info_got : index == 1 ? (void *)hooked_setup_got :
           index == 2 ? (void *)hooked_teardown_got : (void *)hooked_platform_control_got;
}

static void recheck_slots(void)
{
    const struct dcc_got_target *targets = dcc_airplay_got_targets();
    unsigned i;
    if (!got_mask || !exact.base) return;
    for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i)
        if ((got_mask & (1u << i)) && !dcc_got_hook_holds(exact.base, &targets[i], got_entry(i))) {
            if (!st_slots_changed) air_event(0, "a GOT slot of ours was changed by someone else, written again, hook number", 1, i);
            ++st_slots_changed;
            (void)dcc_got_hook_restore(exact.base, &targets[i], got_entry(i));
        }
    if ((got_mask & (1u << DCC_NIGHT_HOOK_INDEX)) && !dcc_got_hook_holds(night_target.image, &night_target.got, (const void *)hooked_night_mode_got)) {
        if (!st_slots_changed) air_event(0, "a GOT slot of ours was changed by someone else, written again, hook number", 1, DCC_NIGHT_HOOK_INDEX);
        ++st_slots_changed;
        (void)dcc_got_hook_restore(night_target.image, &night_target.got, (void *)hooked_night_mode_got);
    }
}

OSStatus AES_CBCFrame_Init(void *context, const uint8_t *key,
                           const uint8_t *iv, Boolean encrypt)
{
    void *return_address = __builtin_return_address(0);
    OSStatus result;
    if (!stock_cbc_init)
        stock_cbc_init = (cbc_init_fn)dcc_next_symbol("AES_CBCFrame_Init");
    if (!stock_cbc_init)   /* the stock function lives in libAirPlaySupport.so */
        stock_cbc_init = (cbc_init_fn)dcc_library_symbol("libAirPlaySupport.so", "AES_CBCFrame_Init");
    if (!stock_cbc_init) return -1;
    result = stock_cbc_init(context, key, iv, encrypt);
    recheck_slots();
    if (!result && !encrypt && key && exact.session_security_info &&
        (uintptr_t)return_address >= (uintptr_t)exact.session_security_info &&
        (uintptr_t)return_address < (uintptr_t)exact.session_security_info + 0x200u) {
        memcpy(master_key, key, sizeof(master_key));
        if (!master_valid) air_event(0, "session master key captured", 0, 0);
        master_valid = 1;
    }
    return result;
}

static int resolve_cf(void)
{
    unsigned number = 0;
#define RESOLVE(variable, name) do { ++number; variable = dcc_airplay_find("libAirPlaySupport.so", name, NULL); if (!variable) { cf_missing = number; return -1; } } while (0)
    RESOLVE(cf_string, "CFStringCreateWithCString");
    RESOLVE(cf_release, "CFRelease");
    RESOLVE(cf_dict_get, "CFDictionaryGetValue");
    RESOLVE(cf_dict_set, "CFDictionarySetValue");
    RESOLVE(cf_dict_get_i64, "CFDictionaryGetInt64");
    RESOLVE(cf_dict_set_i64, "CFDictionarySetInt64");
    RESOLVE(cf_dict_remove, "CFDictionaryRemoveValue");
    RESOLVE(cf_dict_count, "CFDictionaryGetCount");
    RESOLVE(cf_dict_pairs, "CFDictionaryGetKeysAndValues");
    RESOLVE(cf_dict_new, "CFDictionaryCreateMutable");
    RESOLVE(cf_array_count, "CFArrayGetCount");
    RESOLVE(cf_array_get, "CFArrayGetValueAtIndex");
    RESOLVE(cf_array_append, "CFArrayAppendValue");
    RESOLVE(cf_array_new, "CFArrayCreateMutable");
    RESOLVE(cf_array_copy, "CFArrayCreateMutableCopy");
    RESOLVE(server_socket_open, "ServerSocketOpen");
    RESOLVE(dict_key_callbacks, "kCFLDictionaryKeyCallBacksCFLTypes");
    RESOLVE(dict_value_callbacks, "kCFLDictionaryValueCallBacksCFLTypes");
    RESOLVE(array_callbacks, "kCFLArrayCallBacksCFLTypes");
#undef RESOLVE
    cf_true = (const CFTypeRef *)dcc_airplay_find("libAirPlaySupport.so", "kCFLBooleanTrue", NULL);   /* optional */
    cf_false = (const CFTypeRef *)dcc_airplay_find("libAirPlaySupport.so", "kCFLBooleanFalse", NULL);   /* optional: schema C leaves two flags out without it */
    cf_retain = (CFTypeRef (*)(CFTypeRef))dcc_airplay_find("libAirPlaySupport.so", "CFRetain", NULL);   /* optional: without it no controller runs */
    cf_string_get = (Boolean (*)(CFStringRef, char *, CFIndex, uint32_t))dcc_airplay_find("libAirPlaySupport.so", "CFStringGetCString", NULL);   /* optional */
    cf_data_new = (CFTypeRef (*)(void *, const uint8_t *, CFIndex))dcc_airplay_find("libAirPlaySupport.so", "CFDataCreate", NULL);   /* these three: optional */
    cf_data_bytes = (const uint8_t *(*)(CFTypeRef))dcc_airplay_find("libAirPlaySupport.so", "CFDataGetBytePtr", NULL);
    cf_data_length = (CFIndex (*)(CFTypeRef))dcc_airplay_find("libAirPlaySupport.so", "CFDataGetLength", NULL);
    send_command = NULL;
    {   /* AirPlayReceiverSessionSendCommand: found, then checked against its exact address and first words; anything else = no controller */
        void *function = dcc_airplay_find("libAirPlay.so", "AirPlayReceiverSessionSendCommand", NULL);
        if (dcc_airplay_sendcommand_ok(&exact, function)) send_command = (send_command_fn)function;
    }
    cf_api.string = cf_string;
    cf_api.release = cf_release;
    cf_api.dict_get = cf_dict_get;
    cf_api.dict_set = cf_dict_set;
    cf_api.dict_set_i64 = cf_dict_set_i64;
    cf_api.dict_count = cf_dict_count;
    cf_api.dict_pairs = cf_dict_pairs;
    cf_api.dict_new = cf_dict_new;
    cf_api.array_count = cf_array_count;
    cf_api.array_get = cf_array_get;
    cf_api.array_append = cf_array_append;
    cf_api.array_new = cf_array_new;
    cf_api.dict_key_callbacks = dict_key_callbacks;
    cf_api.dict_value_callbacks = dict_value_callbacks;
    cf_api.array_callbacks = array_callbacks;
    cf_api.true_value = cf_true;
    cf_api.dict_remove = cf_dict_remove;
    cf_api.array_copy = cf_array_copy;
    cf_api.false_value = cf_false;
    return 0;
}

void dcc_rgi_start_init(void);   /* src/rgi_start.c: sends iAP2 0x5200 so that the phone starts route guidance */
static void start_sender_once(void)
{
    if (sender_started || !guarded || dcc_guard_killed()) return;
    sender_started = 1;
    dcc_rgi_start_init();
}

/* Installs the three hooks in two layers (beta.17). Layer 1 writes the GOT slot of the function's PLT stub: only data, no permission on library code
 * is needed, and for libAirPlay.so of P0879D every call of these three functions goes through that slot (see dcc_got_hook.h). Layer 2, the code
 * patch of the function's first two words, is tried only for a hook that layer 1 refused, and never asks for writable and executable memory at once
 * (see dcc_runtime_hook.h). Every step of both layers leaves its result in the counters, and an event line is written BEFORE each one, so a crash
 * would show where it happened.
 * beta.15/16 had only the code patch, with a request for RWX memory, and it failed at an unknown step. Its trampoline for Setup would also have
 * loaded a wrong literal: the word at library offset 0x17548 (a branch) instead of the one at 0x1754c (0x10c28). */
static void install_event(const char *text, unsigned number)
{
    air_event(0, text, 1, number);
}

/* The fifth hook: optional, GOT layer only, in the slot of the CarPlay program (see dcc_airplay_night.h). Any refusal is counted and the radio runs on without it:
 * the setNightMode for the second display is then still sent at the start of a session and when /info shows a change, as in beta.25. Bit 4 of got_mask. */
static void install_night_hook(const struct dcc_mem_ops *ops)
{
    struct dcc_got_result r;
    stock_night_mode = NULL;
    memset(&night_target, 0, sizeof(night_target));
    if (dcc_airplay_night_resolve(&exact, &night_target, &night_res)) {
        install_event("night mode hook: not possible, reason code", night_res.code);
        memset(&night_target, 0, sizeof(night_target));
        return;
    }
    stock_night_mode = (night_mode_fn)night_target.stock;
    install_event("hook layer 1 (GOT slot): hook number (4 night mode, in the CarPlay program)", DCC_NIGHT_HOOK_INDEX);
    if (!dcc_got_hook_install(ops, night_target.image, DCC_CARPLAY_TEXT_SIZE, &night_target.got, (void *)hooked_night_mode_got, DCC_CARPLAY_PLT_RESOLVER, &r))
        got_mask |= 1u << DCC_NIGHT_HOOK_INDEX;
    hg_step_n = r.step; hg_value_n = r.value; hg_err_n = r.err; hg_kind_n = r.kind;
    if (r.step) {
        install_event("hook layer 1 refused, step", r.step);
        stock_night_mode = NULL;
        memset(&night_target, 0, sizeof(night_target));
    }
}

static int install_hooks(void)
{
    const struct dcc_mem_ops *ops = dcc_qnx_mem_ops();
    const struct dcc_got_target *targets = dcc_airplay_got_targets();
    void *real[3], *patch_entry[3], *stock[3];
    unsigned i;
    real[0] = exact.copy_server_info; real[1] = exact.setup; real[2] = exact.teardown;
    stock_platform_control = (platform_control_fn)exact.platform_control;   /* the fourth hook has the GOT layer only: the stock function stays where it is */
    patch_entry[0] = (void *)hooked_server_info_patch; patch_entry[1] = (void *)hooked_setup_patch; patch_entry[2] = (void *)hooked_teardown_patch;
    for (i = 0; i < 3u; ++i) stock[i] = real[i];
    stock_server_info = (server_info_fn)stock[0]; stock_setup = (setup_fn)stock[1]; stock_teardown = (teardown_fn)stock[2];
    got_mask = patch_mask = 0;
    for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i) {
        struct dcc_got_result r;
        install_event("hook layer 1 (GOT slot): hook number (0 info, 1 setup, 2 teardown, 3 platform control)", i);
        if (!dcc_got_hook_install(ops, exact.base, DCC_AIRPLAY_TEXT_SIZE, &targets[i], got_entry(i), DCC_AIRPLAY_PLT_RESOLVER, &r)) got_mask |= 1u << i;
        if (i < 3u) { hg_step[i] = r.step; hg_value[i] = r.value; hg_err[i] = r.err; hg_kind[i] = r.kind; }
        else { hg_step3 = r.step; hg_value3 = r.value; hg_err3 = r.err; hg_kind3 = r.kind; }
        if (r.step) install_event("hook layer 1 refused, step", r.step);
    }
    for (i = 0; i < 3u; ++i) {
        struct dcc_hook_diag d;
        const uint32_t *expected = dcc_airplay_hook_prologue(i);
        enum dcc_arm32_relocation relocation = DCC_ARM32_COPY_TWO;
        uint32_t literal = 0;
        void *trampoline = (void *)0;
        if (got_mask & (1u << i)) continue;
        install_event("hook layer 2 (code patch): hook number", i);
        d.step = d.err = d.flags = d.sync_err = 0;
        if (i == 1u) {   /* Setup's second word is PC-relative: the trampoline needs the literal it loads */
            uint32_t at = dcc_arm32_ldr_literal_address(targets[1].function + 4u, expected[1]);
            if (at) literal = *(const uint32_t *)(exact.base + at);
            relocation = DCC_ARM32_RELOCATE_LDR_R4_LITERAL;
            if (!at || literal != DCC_AIRPLAY_SETUP_LITERAL) d.step = 8;
        }
        if (!d.step) trampoline = dcc_runtime_hook_install_ex(ops, real[i], patch_entry[i], expected, relocation, literal, 1, &d);
        hp_step[i] = d.step; hp_err[i] = d.err; hp_flags[i] = d.flags; hp_sync[i] = d.sync_err;
        if (trampoline) { patch_mask |= 1u << i; stock[i] = trampoline; }
        if (d.step) install_event("hook layer 2 refused, step", d.step);
    }
    stock_server_info = (server_info_fn)stock[0]; stock_setup = (setup_fn)stock[1]; stock_teardown = (teardown_fn)stock[2];
    if (((got_mask | patch_mask) & 3u) != 3u) return 3;   /* ServerInfo and Setup are needed; TearDown only cleans up */
    install_night_hook(ops);   /* only when the hooks that matter are in: otherwise nothing of ours stays in the radio */
    return 0;
}

/* One try to bind the target and install the hooks. Returns 0 = installed, 1 = the symbols were not found, 2 = this is not the program
 * this part is made for (or the check differs for good), 3 = the hooks could not be installed, 4 = the attempt journal says off (beta.18).
 * Why this looks the way it does (beta.16): in the first radio test (beta.15) the check failed at start in the CarPlay program, although the
 * firmware copy of libAirPlay.so matches every address and instruction word and CarPlay links libAirPlay and libAirPlaySupport directly. The likeliest
 * cause is that dlsym(RTLD_DEFAULT) does not see the symbols of those libraries; dcc_airplay_find() therefore also asks the handle of the main
 * program (the same lookup the own-process check of every part already uses) and the named library. The reason of every failure is written to the
 * stage file and to the event log, so the next capture says exactly what happened. NO thread is started here: starting one in DT_INIT made a
 * reference project's unit reset after boot (see test/build-stage.test.cjs). */
static int bind_and_install(void)
{
    struct dcc_airplay_resolve_info info;
    ++st_attempts;
    cf_missing = 0;
    if (!dcc_guard_own_process("airplay")) { st_res_code = 7; return 2; }   /* 7 = another program (for example the env wrapper): nothing to do */
    if (dcc_airplay_hook_resolve_ex(&exact, &info)) {
        st_res_code = info.code; st_res_index = info.index; st_res_delta = info.delta; st_res_word0 = info.word0; st_res_word1 = info.word1;
        return info.code == 1 ? 1 : 2;
    }
    st_res_via = info.via;
    if (resolve_cf()) {
        st_res_code = 6;   /* 6 = a CoreFoundation symbol is missing, hook_cf_missing says which */
        st_res_index = cf_missing; st_res_delta = st_res_word0 = st_res_word1 = 0;
        return 1;
    }
    st_res_code = 0;
    if (!(guarded = dcc_guard_start("airplay"))) return 2;
    if (!ap_start()) { st_res_code = run.ok ? 8 : 9; return 4; }   /* 8 = the attempt journal says off (two bad attempts at level 0), 9 = no usable journal: the hooks stay out */
    if (install_hooks()) return 3;
    run.defer = 1;   /* beta.26: from here on the hooks leave the flush of the journal and the log to the flush thread */
    enabled = 1;
    return 0;
}

static void report_failure(const char *text)
{
    air_event(0, text, 1, st_res_code);
    air_event(0, "init detail: binding index (or number of the missing CoreFoundation symbol)", 1, st_res_index);
    air_event(0, "init detail: address difference", 1, st_res_delta);
    air_event(0, "init detail: first instruction word found", 1, st_res_word0);
    air_event(0, "init detail: second instruction word found", 1, st_res_word1);
}

void dcc_airplay_hook_init(void)
{
    int r;
    enabled = 0;
    r = bind_and_install();
    if (r == 0) {
        air_event(0, "init: CarPlay hooks installed (info, setup, teardown), found through lookup way", 1, st_res_via);
        air_event(0, "init: hooks done through the GOT slot, bit mask (1 info, 2 setup, 4 teardown, 8 platform control, 16 night mode)", 1, got_mask);
        air_event(0, "init: SendCommand found and checked (1 = the controller can run), CFRetain found", 1, (send_command ? 1u : 0u) | (cf_retain ? 2u : 0u));
        air_event(0, "init: hooks done through the code patch, bit mask", 1, patch_mask);
        stage_flush();
        return;
    }
    if (st_res_code == 7) {
        air_event(0, "init: not the program this part is made for (child process): pass-through", 0, 0);
        return;   /* do not overwrite the counters of the real process */
    }
    if (r == 1) report_failure("init: the symbols of the CarPlay libraries were not found, reason code");
    else if (r == 2) report_failure("init: the CarPlay program does not match the target or the guard said no, reason code");
    else if (r == 4) {
        if (st_res_code == 8 && ap_trip_why) dcc_stage_event("airplay", 0, ap_trip_why, 0, 0);   /* the persistent log has it already (ap_start); the event log gets it here */
        air_event_ex(0, st_res_code == 9 ? "init: the attempt journal cannot be read and written: the CarPlay hooks are not installed, the radio runs stock CarPlay"
                                         : "init: the attempt journal says OFF (level 0 failed twice): the CarPlay hooks are not installed, the radio runs stock CarPlay", 0, 0, 1);
    }
    else {
        air_event(0, "init: the hooks could not be installed, hooks stay off. Bit mask done through the GOT slot", 1, got_mask);
        air_event(0, "init: bit mask done through the code patch (the reasons are in the hook_got_* and hook_patch_* counters)", 1, patch_mask);
    }
    stage_flush();
}

void dcc_airplay_fini(void)
{
    run.defer = 0;   /* the process ends: whatever is owed is flushed here, in this thread */
    flush_all();
    if (enabled) air_event_ex(0, "fini: the CarPlay process ends (normal exit)", 0, 0, 1);
    if (guarded) dcc_guard_end("airplay");
}
