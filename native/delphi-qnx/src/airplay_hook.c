#include "dcc_alt111_ingress.h"
#include "dcc_altctl.h"
#include "dcc_ap.h"
#include "dcc_info_schema.h"
#include "dcc_got_hook.h"
#include "dcc_guard.h"
#include "dcc_qnx.h"
#include "dcc_resolve.h"
#include "dcc_runtime_hook.h"
#include "dcc_stage.h"

typedef void *AirPlayReceiverSessionRef;

#define CF_UTF8 0x08000100u
#define STREAM_ALT 111
#define AF_INET_VALUE 2
#define SOCK_STREAM_VALUE 1
#define IPPROTO_TCP_VALUE 6
#define ALT_PORT 7001
#define ALT_BUFFER 524288
#define CLUSTER_WIDTH 1010
#define CLUSTER_HEIGHT 376
#define CLUSTER_WIDTH_MM 244
#define CLUSTER_HEIGHT_MM 91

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

static struct dcc_airplay_hook_target exact;
static server_info_fn stock_server_info;
static setup_fn stock_setup;
static teardown_fn stock_teardown;
static cbc_init_fn stock_cbc_init;
static server_socket_fn server_socket_open;
static platform_control_fn stock_platform_control;
static send_command_fn send_command;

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
#define CLUSTER_C_WIDTH_MM 200
#define CLUSTER_C_HEIGHT_MM 74
#define CLUSTER_MAX_FPS 25   /* the ceiling offered to the phone for the second display (beta.18: 25 in every schema; before: 30 in A and C) */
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

/* Level 3 (beta.18): what the map behind the second display draws is chosen by parameters of its URL: showETA, showSpeedLimit, maneuverLayout
 * (leftAligned / rightAligned; none = the phone's default). Their effect on the phone is UNVERIFIED. Three RAM files switch them (first character):
 * OPTION_ETA and OPTION_SPEEDLIMIT: n, N, o, O, 0, f or F = off, anything else or no file = on; OPTION_LAYOUT: l = left, r = right, else none.
 * Read at every /info, so a change applies to the next connection. */
#define OPTION_ETA "/dev/shmem/mst2-eu-eta.mode"
#define OPTION_SPEEDLIMIT "/dev/shmem/mst2-eu-speedlimit.mode"
#define OPTION_LAYOUT "/dev/shmem/mst2-eu-layout.mode"
static char url_buffer[2][200];
static unsigned url_flip;

static int option_on(const char *path)
{
    char c = first_char_of(path);
    return !(c == 'n' || c == 'N' || c == 'o' || c == 'O' || c == '0' || c == 'f' || c == 'F');
}

static const char *url_with_options(const char *base)
{
    char *out = url_buffer[(url_flip++) & 1u];   /* two buffers: the controller thread may still read the one of the last connection */
    unsigned n = 0;
    int first = 1;
    char layout = first_char_of(OPTION_LAYOUT);
    n = dcc_stage_text(out, sizeof(url_buffer[0]), n, base);
    if (option_on(OPTION_ETA)) { n = dcc_stage_text(out, sizeof(url_buffer[0]), n, first ? "?showETA=yes" : "&showETA=yes"); first = 0; }
    if (option_on(OPTION_SPEEDLIMIT)) { n = dcc_stage_text(out, sizeof(url_buffer[0]), n, first ? "?showSpeedLimit=yes" : "&showSpeedLimit=yes"); first = 0; }
    if (layout == 'l' || layout == 'L') n = dcc_stage_text(out, sizeof(url_buffer[0]), n, first ? "?maneuverLayout=leftAligned" : "&maneuverLayout=leftAligned");
    else if (layout == 'r' || layout == 'R') n = dcc_stage_text(out, sizeof(url_buffer[0]), n, first ? "?maneuverLayout=rightAligned" : "&maneuverLayout=rightAligned");
    out[n] = 0;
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
/* beta.18: the levels and the attempt journal (dcc_ap.h). run.level is the level the running connection acts at: '0' the answers stay the stock ones,
 * '1' schema A + second display, '2' + sender, '3' + map options, 'X' nothing (not set yet, or off). */
#define RGI_PERMIT "/dev/shmem/mst2-eu-rgi-send"   /* "1" while the 0x5200 sender may send (rgi_start.c reads it) */
static struct dcc_ap_run run = { .level = DCC_AP_LEVEL_OFF };
static volatile int watch_started;
static uint32_t ap_fallback_ms, st_ap_watch_fail;
static uint32_t level_number(char level) { return level == DCC_AP_LEVEL_OFF ? 9u : (uint32_t)(level - '0'); }
/* st_fail_code: 1 no master key captured, 2 ServerSocketOpen missing, 3 ingress begin failed (crypto functions or slot), 4 socket open failed,
 * 5 thread start failed. st_end: 1 accept failed, 2 phone closed the stream, 3 read error, 4 parser refused data. */

static void stage_flush(void)
{
    struct dcc_alt111_stats g;
    struct dcc_stage_item items[192];
    unsigned n = 0;
#define ITEM(label, val) do { items[n].name = (label); items[n].value = (uint32_t)(val); ++n; } while (0)
    dcc_alt111_ingress_stats(&g);
    ITEM("hook_enabled", enabled);
    ITEM("info_calls", st_info);
    ITEM("info_with_display", st_info_added);
    ITEM("setup_calls", st_setup);
    ITEM("setup_with_alt_stream", st_setup_alt);
    ITEM("master_key_at_setup", st_key_at_setup);
    ITEM("stream_connection_id_low", st_conn_id);
    ITEM("receiver_started", st_recv_ok);
    ITEM("receiver_failed", st_recv_fail);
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
    ITEM("send_command_ready", send_command ? 1u : 0u);
    ITEM("schema_now", schema_now);
    ITEM("schema_file", schema_file());
    ITEM("cluster_max_fps", CLUSTER_MAX_FPS);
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
    ITEM("largest_frame_bytes", g.max_frame);
    ITEM("last_frame_bytes", g.last_frame);
    /* beta.17: what the phone really sends */
    ITEM("slices_p", g.slices_p); ITEM("slices_b", g.slices_b); ITEM("slices_i", g.slices_i);
    ITEM("slices_sp_si", g.slices_other); ITEM("slices_unreadable", g.slices_unknown);
    ITEM("largest_frame_seen_bytes", g.max_seen_frame);
    ITEM("oversize_frames_dropped", g.oversize_frames);
    ITEM("video_configs_empty", g.empty_configs);
    ITEM("video_configs_repeated", g.same_configs);
    ITEM("last_refused_packet_opcode", g.last_fail_opcode);
    ITEM("last_refused_packet_bytes", g.last_fail_size);
    /* beta.17: the way back (recovery after a loss) */
    ITEM("key_requests_from_gate", g.need_events);
    ITEM("key_request_reasons_from_gate", g.need_reasons);
    ITEM("loss_episodes_this_side", g.loss_events);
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

/* One event: into the RAM log (dcc_stage.h) and, when the journal works, into the persistent log. sync = 1 flushes the line to the partition. */
static void air_event_ex(uint32_t ms, const char *text, int have_number, uint32_t number, int sync)
{
    dcc_stage_event("airplay", ms, text, have_number, number);
    if (run.ok) dcc_ap_log(&run.st, ms, text, have_number, number, sync);
}

static void air_event(uint32_t ms, const char *text, int have_number, uint32_t number)
{
    air_event_ex(ms, text, have_number, number, 0);
}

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
    ap_report(now, judged);
    dcc_guard_put(RGI_PERMIT, ap_sender_ok() ? "1" : "0");
    air_event_ex(now, "connection begins, level (0 pass-through, 1 schema A, 2 + sender, 3 + map options, 9 = off)", 1, level_number(run.level), 1);
    watch_start_once();
}

/* TearDown of the whole session: the connection is over, the attempt can be judged. */
static void ap_connection_end(void)
{
    uint32_t now = ap_now();
    ap_report(now, dcc_ap_run_end(&run, now));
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
    set_area(view, 0, 0, CLUSTER_WIDTH, CLUSTER_HEIGHT);
    set_area(safe, 0, 58, CLUSTER_WIDTH, 248);
    dict_set(view, "safeArea", safe);
    cf_array_append(views, view);
    dict_set_i64(stream, "originXPixels", 0);
    dict_set_i64(stream, "originYPixels", 0);
    dict_set_i64(stream, "zIndex", 0);
    dict_set(stream, "uuid", uuid);
    cf_array_append(streams, stream);
    dict_set(display, "uuid", uuid);
    dict_set(display, "uid", uuid);
    dict_set_string(display, "name", "Instrument Cluster");
    dict_set_i64(display, "type", STREAM_ALT);
    dict_set_i64(display, "widthPixels", CLUSTER_WIDTH);
    dict_set_i64(display, "heightPixels", CLUSTER_HEIGHT);
    dict_set_i64(display, "widthPhysical", CLUSTER_WIDTH_MM);
    dict_set_i64(display, "heightPhysical", CLUSTER_HEIGHT_MM);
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
        ap_connection_begin();
        if (!ap_acts()) {   /* level 0 or off: the stock answer goes out untouched */
            if (st_info <= 3u) air_event(dcc_stage_ms(), "phone asked /info: stock answer sent unchanged, level (9 = off)", 1, level_number(run.level));
            return result;
        }
        schema = pick_schema();
        url = url_for(schema);
        if (run.level == '3') url = url_with_options(url);
        if (ap_sender_ok()) start_sender_once();
        schema_now = schema;
        alt_url_now = url;
        ++st_schema_info[schema];
        if (!st_info_added) air_event(dcc_stage_ms(), "phone asked /info: our display was offered", 0, 0);
        if (st_info <= 8u) air_event(dcc_stage_ms(), "phone asked /info: schema offered (1 = A, 2 = B, 3 = C)", 1, schema);
        if (schema == 3u) {
            DccClusterDisplay cluster = {
                CLUSTER_UUID, "Instrument Cluster", url, CLUSTER_WIDTH, CLUSTER_HEIGHT, CLUSTER_C_WIDTH_MM, CLUSTER_C_HEIGHT_MM, CLUSTER_MAX_FPS,
                0, 0, CLUSTER_WIDTH, CLUSTER_HEIGHT, suggest_urls, 3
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
                CLUSTER_UUID, "Instrument Cluster", url, CLUSTER_WIDTH, CLUSTER_HEIGHT, CLUSTER_WIDTH_MM, CLUSTER_HEIGHT_MM, CLUSTER_MAX_FPS,
                0, 58, CLUSTER_WIDTH, 248, 0, 0
            };
            if (dcc_info_schema_b(&cf_api, (CFMutableDictionaryRef)result, &cluster)) ++st_info_added;
        } else {
            add_features((CFMutableDictionaryRef)result);
            add_display((CFMutableDictionaryRef)result, url);
            ++st_info_added;
        }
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

static void *receiver_thread(void *unused)
{
    uint8_t input[16384];
    struct dcc_alt111_stats g;
    uint32_t seen_configs = 0, seen_frames = 0, seen_idr = 0;
    int fd;
    (void)unused;
    fd = accept(listen_fd, NULL, NULL);
    if (fd < 0) { st_end = 1; air_event(dcc_stage_ms(), "stream port: accept failed (closed before the phone connected)", 0, 0); goto done; }
    client_fd = fd;
    recv_connected = 1;
    ++st_accept;
    air_event(dcc_stage_ms(), "phone connected to the stream port", 0, 0);
    while (!receiver_stop) {
        ssize_t count = read(fd, input, sizeof(input));
        if (count <= 0) { st_end = count == 0 ? 2u : 3u; break; }
        ++st_reads;
        receive_ms += 5u;
        if (dcc_alt111_ingress_feed(input, (size_t)count,
                                    receive_ms, 0)) { st_end = 4; break; }
        dcc_alt111_ingress_stats(&g);
        if (g.configs != seen_configs) {
            seen_configs = g.configs;
            dcc_stage_event_hex("airplay", dcc_stage_ms(), "video config (avcC: version, profile, compat, level, SPS, PPS)", g.config_bytes, g.config_length, 96);
        }
        if (g.published && !seen_frames) { seen_frames = 1; air_event(dcc_stage_ms(), "first video frame published to the slot", 1, g.last_frame); }
        if (g.idr && !seen_idr) { seen_idr = 1; air_event(dcc_stage_ms(), "first key frame published to the slot", 1, g.last_frame); }
        if ((st_reads & 63u) == 1u || (g.published && g.published <= 3u)) stage_flush();
    }
done:
    if (fd >= 0 && client_fd == fd) { client_fd = -1; close(fd); }
    dcc_alt111_ingress_stop();
    if (st_end > 1u) air_event(dcc_stage_ms(), "stream ended, reason code", 1, st_end);
    stage_flush();
    return NULL;
}

static int start_receiver(uint64_t connection_id)
{
    int port = ALT_PORT;
    if (!master_valid) { st_fail_code = 1; return -1; }
    if (!server_socket_open) { st_fail_code = 2; return -1; }
    receiver_stop = 0;
    receive_ms = 0;
    recv_connected = 0;
    if (dcc_alt111_ingress_begin(master_key, connection_id)) { st_fail_code = 3; return -1; }
    if (server_socket_open(AF_INET_VALUE, SOCK_STREAM_VALUE, IPPROTO_TCP_VALUE,
                           -ALT_PORT, &port, -ALT_BUFFER, &listen_fd)) {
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
static int ctl_running;
static volatile int ctl_stop;
static AirPlayReceiverSessionRef ctl_session;
static uint32_t ctl_base_frames, ctl_base_idr, ctl_base_loss;

static CFMutableDictionaryRef control_request(int action)
{
    CFMutableDictionaryRef request = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    CFMutableDictionaryRef params = cf_dict_new(NULL, 0, dict_key_callbacks, dict_value_callbacks);
    if (!request || !params) {
        if (request) cf_release(request);
        if (params) cf_release(params);
        return NULL;
    }
    dict_set_string(request, "type", action == DCC_ALTCTL_SHOW ? "showUI" : "forceKeyFrame");
    dict_set_string(params, "uuid", CLUSTER_UUID);
    if (action == DCC_ALTCTL_SHOW) dict_set_string(params, "url", alt_url_now);
    dict_set(request, "params", params);
    cf_release(params);
    return request;
}

static void control_completion(OSStatus status, CFDictionaryRef response, void *context)
{
    int action = (int)(uintptr_t)context;
    (void)response;
    dcc_altctl_done(&ctl, action, (int32_t)status);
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

static void *control_thread(void *unused)
{
    uint32_t tick = 0;
    (void)unused;
    while (!ctl_stop) {
        struct dcc_alt111_stats g;
        struct dcc_altctl_progress progress;
        uint32_t now = dcc_stage_ms();
        int action;
        if (!now) now = (tick += 100u);   /* no clock on this radio: count the sleeps instead */
        dcc_alt111_ingress_stats(&g);
        progress.connected = recv_connected;
        progress.frames = g.frames - ctl_base_frames;
        progress.key_frames = g.idr - ctl_base_idr;
        progress.loss_events = g.need_events + g.loss_events - ctl_base_loss;   /* requests of the gate in the NavigationServer + episodes on this side */
        action = dcc_altctl_step(&ctl, now, &progress);
        if (action) {
            CFMutableDictionaryRef request = control_request(action);
            OSStatus e = -1;
            if (request && send_command && ctl_session)
                e = send_command(ctl_session, request, control_completion, (void *)(uintptr_t)action);
            if (request) cf_release(request);
            dcc_altctl_sent(&ctl, action, now, (int32_t)e);
            if (action == DCC_ALTCTL_SHOW) {
                ++st_show_sent;
                if (e) { ++st_show_refused; st_show_status = (uint32_t)e; }
                if (st_show_sent == 1u) air_event(dcc_stage_ms(), "showUI sent, SendCommand result (0 = queued)", 1, (uint32_t)e);
            } else if (action == DCC_ALTCTL_KEYFRAME) {
                ++st_key_sent;
                if (e) { ++st_key_refused; st_key_status = (uint32_t)e; }
                if (st_key_sent == 1u) air_event(dcc_stage_ms(), "forceKeyFrame sent, SendCommand result (0 = queued)", 1, (uint32_t)e);
            } else if (ctl.rec_tries == 1u && ctl.rec_episodes <= 3u) {   /* the first request of each of the first three episodes (the log must not fill up) */
                air_event(dcc_stage_ms(), "recovery: a key frame was lost or dropped, forceKeyFrame sent, loss episodes so far", 1, g.need_events + g.loss_events);
            }
            stage_flush();
        }
        delay(100);
    }
    return NULL;
}

static void stop_control(void)
{
    if (!ctl_running) return;
    ctl_stop = 1;
    (void)pthread_join(ctl_worker, NULL);
    ctl_running = 0;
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
    if (ap_sender_ok()) start_sender_once();
    schema = schema_now ? schema_now : 1u;
    /* Which capability list the response carries follows the schema of the connection: C replaces it in every response (the reference project
     * does), B names it only in the response that answers eventPort (as perkthefox's), A appends. */
    if (schema == 3u) set_features((CFMutableDictionaryRef)response);
    else if (schema != 2u || dict_get(response, "eventPort")) add_features((CFMutableDictionaryRef)response);
    alt = find_alt(request);
    if (!alt || dict_i64(alt, "streamConnectionID", &connection_id) ||
        connection_id <= 0) {
        if (st_setup == 1u || (st_setup <= 4u && !st_setup_alt))
            air_event(dcc_stage_ms(), "SETUP answered without a second-display stream (phone did not ask for it)", 1, st_setup);
        goto done;
    }
    ++st_setup_alt;
    ++st_schema_alt[schema];
    st_key_at_setup = (uint32_t)master_valid;
    st_conn_id = (uint32_t)connection_id;
    air_event(dcc_stage_ms(), master_valid ? "SETUP asks for the second-display stream (111), master key known" :
                                                     "SETUP asks for the second-display stream (111), master key NOT captured", 0, 0);
    stop_control();
    stop_receiver();
    port = start_receiver((uint64_t)connection_id);
    if (port > 0) {
        ++st_recv_ok;
        append_alt_response((CFMutableDictionaryRef)response, alt, port);
        air_event(dcc_stage_ms(), "stream receiver listening on port", 1, (uint32_t)port);
        start_control(session);
    } else {
        ++st_recv_fail;
        air_event(dcc_stage_ms(), "stream receiver NOT started, reason code", 1, st_fail_code);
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
        if (e != 0 && receiver_started) { ++st_pc_forced; e = 0; }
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
    return ((got_mask | patch_mask) & 3u) == 3u ? 0 : 3;   /* ServerInfo and Setup are needed; TearDown only cleans up */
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
        air_event(0, "init: hooks done through the GOT slot, bit mask (1 info, 2 setup, 4 teardown, 8 platform control)", 1, got_mask);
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
    else if (r == 4) air_event_ex(0, st_res_code == 9 ? "init: the attempt journal cannot be read and written: the CarPlay hooks are not installed, the radio runs stock CarPlay"
                                                 : "init: the attempt journal says OFF (level 0 failed twice): the CarPlay hooks are not installed, the radio runs stock CarPlay", 0, 0, 1);
    else {
        air_event(0, "init: the hooks could not be installed, hooks stay off. Bit mask done through the GOT slot", 1, got_mask);
        air_event(0, "init: bit mask done through the code patch (the reasons are in the hook_got_* and hook_patch_* counters)", 1, patch_mask);
    }
    stage_flush();
}

void dcc_airplay_fini(void)
{
    if (enabled) air_event_ex(0, "fini: the CarPlay process ends (normal exit)", 0, 0, 1);
    if (guarded) dcc_guard_end("airplay");
}
