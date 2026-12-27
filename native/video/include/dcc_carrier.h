#ifndef DCC_CARRIER_H
#define DCC_CARRIER_H

#include <stddef.h>
#include <stdint.h>

/* Carrier mode for the cluster map (beta.19).
 *
 * The factory navigation keeps writing its own constant-rate transport stream to the cluster video device (isoTX). The carrier does not make a
 * second stream: it lets the factory stream run on and exchanges only the PAYLOAD of its video and null packets for packets of the phone picture.
 * Timing, PCR, PAT and the packet rate stay the factory's; the PMT gets the profile and level of the phone picture; time stamps and continuity
 * counters continue the factory's, so the cluster sees one stream that simply carries another picture.
 *
 *   write path  (the factory's own thread, hooked write/writev):  re-aligner -> replacement -> whole packets to the device
 *   phone path  (the worker thread):                                packetizer (access unit -> PES -> ring of 188-byte packets)
 *
 * Re-aligner: the factory writes a 188-byte packet as 4 + 184 bytes (or as 4 + 19 + 165) in separate calls, whole packets for PAT/PMT/PCR. The
 * carrier builds whole packets again, changes them IN PLACE in its output buffer (length and rate stay the factory's) and writes them with the real
 * write, at most 512 packets (96256 bytes) per call. The caller is told that all bytes were consumed; what the device did not take stays queued.
 * Until the carrier is needed it only LOOKS at the stream (observe) and the factory calls reach the device exactly as before.
 *
 * States:  PASS(0) the factory stream unchanged | ARMED(1) the phone picture could start at the next factory picture | TAKEOVER(2) factory video
 * and null packets are replaced by ring packets | HOLD_PHONE(3) / RETURN_HOLD(4) the factory video packets become null packets (no factory picture,
 * no junk); HOLD_PHONE lasts up to 8 s (the phone picture may start again at every factory picture meanwhile), then RETURN_HOLD gives the factory stream
 * back at a factory key frame after 1.5 s, at any factory picture after 3 s, at any packet after 6 s. PCR, PAT and PMT are never changed, except the one
 * descriptor patch of the PMT (profile, constraint flags and level of the phone picture, only when they differ, version + 1, CRC new) in TAKEOVER and HOLD_PHONE.
 *
 * Some irregularities end in PASS at once (counted, with a reason): lost packet sync, a failing device write, a damaged ring, the switch, a ring packet without a PES
 * header. A changed PAT/PMT and an output overflow end TAKEOVER like an ordinary reason (beta.26; DCC_CAR_HARD_PMT_OUT = 1 restores the hard exit). The leaving of
 * TAKEOVER for the ordinary reasons happens on a picture boundary of the ring; when it is the output backlog, the ring jumps to the newest key unit.
 *
 * No system calls, no allocation, no libc beyond memcpy/memset, no division by a variable, no 64-bit division: it runs inside the factory
 * process and is tested on the host. Two threads: ONE producer (the worker) and ONE consumer (the write hook); every word they share is a
 * 32-bit volatile and the ring is published with a barrier. */

#define DCC_CAR_PACKET 188u
#define DCC_CAR_RING 4096u                   /* packets of the ring (power of two) */
#define DCC_CAR_RING_MASK (DCC_CAR_RING - 1u)
#define DCC_CAR_QUEUE_MAX 1536u              /* backlog limit at the OUTPUT: TAKEOVER is left (and the ring jumps to the newest key unit) when the output queue holds more, packets (the ring: DCC_CAR_BEHIND_MAX) */
#define DCC_CAR_RING_LIMIT DCC_CAR_RING      /* the producer refuses a unit only when it does not fit into the ring any more (beta.26: it used to refuse above DCC_CAR_QUEUE_MAX) */
#define DCC_CAR_OUT_PACKETS (DCC_CAR_QUEUE_MAX + 64u)   /* capacity of the output queue */
#define DCC_CAR_CHUNK_PACKETS 512u           /* packets per real write: 96256 bytes */
#define DCC_CAR_AU_MAX 0x00c00000u           /* 12 MB */
#define DCC_CAR_SPS_SCAN 4608u               /* bytes of an access unit searched for SPS/PPS */
#define DCC_CAR_PROFILES 8u
#define DCC_CAR_PES_HEADER 19u               /* start code, length 0, flags 80 C0, header length 10, PTS, DTS */
#define DCC_CAR_PTS_LEAD 2250u               /* 25 ms at 90 kHz: first picture is shown this long after the factory picture it replaces */
#define DCC_CAR_HOLD_MS 8000u                /* HOLD_PHONE lasts this long (beta.26: measured factory behaviour; was 3000), then RETURN_HOLD */
/* RETURN_HOLD (timed from its start, beta.26: measured factory behaviour): back to PASS at the first factory picture with a key frame after RET_IDR_MS, else at the first factory picture
 * of any kind after RET_PES_MS, else at the next video packet whatever it is after RET_ANY_MS */
#define DCC_CAR_RET_IDR_MS 1500u
#define DCC_CAR_RET_PES_MS 3000u
#define DCC_CAR_RET_ANY_MS 6000u
#define DCC_CAR_RETAKE_MS 0u                 /* earliest re-start of TAKEOVER after it was left (beta.26: at once; was 500) */
#define DCC_CAR_BLOCK_MS 0u                  /* no new TAKEOVER for this long after an error (beta.26: none; was 5000) */
#define DCC_CAR_CTRL_FRESH_MS 3000u          /* a controller seen less than this long ago counts as fresh (only asked when DCC_CAR_ARM_NEEDS_CTRL is 1) */
/* beta.26 switches (1 = the behaviour of beta.25, 0 = the measured factory behaviour): */
#define DCC_CAR_ARM_NEEDS_CTRL 0u            /* the start needs a fresh controller heartbeat */
#define DCC_CAR_ARM_NEEDS_BLOCK 0u           /* the start waits for the block time of an error */
#define DCC_CAR_HARD_PMT_OUT 0u              /* a changed PAT/PMT and an output overflow end the carrier at once (PASS, blocked); 0: they end TAKEOVER like an ordinary reason */
#define DCC_CAR_PMT_ALWAYS 0u                /* the PMT is patched in every pass; 0: only when the descriptor differs */
#define DCC_CAR_PMT_VER_PER_PROFILE 0u       /* the PMT version follows the profile changes (pmt_gen); 0: version of the factory PMT + 1, always */
#define DCC_CAR_CTRL_DEAD_MS 10000u          /* ... and TAKEOVER is left when it has not been seen for this long */
#define DCC_CAR_SRC_SILENT_MS 8000u          /* a source that was silent this long does not start TAKEOVER */
#define DCC_CAR_GAP_MS 1000u                 /* a pause of the factory writes this long ends TAKEOVER */
#define DCC_CAR_IDLE_MS 100000u              /* no ring packet consumed for this long ends TAKEOVER (unless the phone side has shown a sign of life since: dcc_car_note_alive) */
#define DCC_CAR_PTS_BUMP_WINDOW 44999u       /* beta.25: a new TAKEOVER whose first time stamp would fall up to this far (0.5 s at 90 kHz) behind the last one sent before is moved up to just after it */
/* AID2 build: the factory stream is not constant-rate, it carries as many packets as its own picture needs (car log: 420 to 1900 per second), and a quiet factory map leaves less room
 * than the phone's picture takes (650 to 1000): the ring filled up, TAKEOVER was left every few seconds. With extra_on, packets of the phone are added behind a factory video packet
 * while the ring holds more than DCC_CAR_EXTRA_LOW packets (one each), more than DCC_CAR_EXTRA_HIGH (four each) or more than DCC_CAR_EXTRA_FULL (eight each); at most DCC_CAR_EXTRA_MAX
 * in DCC_CAR_EXTRA_WINDOW_MS (7 Mbit/s; it was 480 = 2.8 Mbit/s: too little for the bursts of 15 pictures per second, while the device itself never had anything waiting). */
#define DCC_CAR_EXTRA_LOW 48u
#define DCC_CAR_EXTRA_HIGH 256u
#define DCC_CAR_EXTRA_FULL 1024u
#define DCC_CAR_EXTRA_WINDOW_MS 256u
#define DCC_CAR_EXTRA_MAX 1200u
/* AID2 build: so much may wait in the ring behind the next unit before the carrier gives up and jumps to the newest key unit (it was DCC_CAR_QUEUE_MAX, which stays the limit of the output
 * queue). 3000 packets are gone after about half a second with the extra packets; a jump is a picture that stands for 0.2 to 0.3 s. */
#define DCC_CAR_BEHIND_MAX 3000u
#define DCC_CAR_SKIP_MAX 64u                 /* stale units skipped per look at the ring */
#define DCC_CAR_TRANS 16u

/* why the carrier is not armed (arm_why, 0 = it is) */
enum { DCC_CAR_W_OK = 0, DCC_CAR_W_PMT = 1, DCC_CAR_W_BLOCK = 2, DCC_CAR_W_CTRL = 3, DCC_CAR_W_SRC = 4, DCC_CAR_W_KEY = 5, DCC_CAR_W_OFF = 6 };

enum { DCC_CAR_PASS = 0, DCC_CAR_ARMED = 1, DCC_CAR_TAKEOVER = 2, DCC_CAR_HOLD_PHONE = 3, DCC_CAR_RETURN_HOLD = 4 };

/* why a state was left (graceful: on a ring picture boundary; hard: at once) */
enum {
    DCC_CAR_R_NONE = 0,
    DCC_CAR_R_BACKLOG = 1,      /* output queue above 1536 packets, or more than that behind the next ring unit (the ring jumps to the newest key unit) */
    DCC_CAR_R_DROPPED = 2,      /* the ring refused a unit */
    DCC_CAR_R_PROFILE = 3,      /* a key frame with another profile */
    DCC_CAR_R_STOP = 4,         /* the source ended */
    DCC_CAR_R_GAP = 5,          /* the factory stopped writing for 1 s */
    DCC_CAR_R_IDLE = 6,         /* nothing consumed from the ring for 100 s */
    DCC_CAR_R_CTRL = 7,         /* the controller disappeared */
    DCC_CAR_R_SYNC = 8,         /* hard: packet sync lost */
    DCC_CAR_R_WRITE = 9,        /* hard: the device write failed */
    DCC_CAR_R_PMT = 10,         /* hard: PAT/PMT changed under us */
    DCC_CAR_R_DISABLED = 11,    /* hard: switched off */
    DCC_CAR_R_RING = 12,        /* hard: the ring is damaged */
    DCC_CAR_R_OUT = 13,         /* hard: the output queue overflowed */
    DCC_CAR_R_PES = 14,         /* hard: a ring packet has no PES header where one belongs */
    DCC_CAR_R_RETURN = 15,      /* the return to the factory stream (RETURN_HOLD -> PASS) */
    DCC_CAR_R_KINDS = 16
};

/* More than this many packets behind a key unit at the start: the key frame is stale (the start waited), the ring is emptied and a new key frame is asked for.
 * (beta.26: 1536, was 640; the protection against pictures that run too fast is the time stamp offset bump of beta.25.) */
#define DCC_CAR_STALE_PK 1536u

#define DCC_CAR_F_START 1u
#define DCC_CAR_F_KEY 2u
#define DCC_CAR_F_END 4u

struct dcc_car_meta {
    uint32_t pts_lo, pts_hi;    /* of the unit (first packet only) */
    uint16_t pk;                /* packets of the unit (first packet only) */
    uint8_t flags;              /* DCC_CAR_F_* */
    uint8_t prof;               /* profile index of the unit (first packet only), 0xff = none known */
};

/* what the last SPS of this profile said (diagnosis only; written by the producer, read at TAKEOVER) */
struct dcc_car_sps_diag {
    uint16_t width, height;          /* after cropping; 0 = not read */
    uint16_t crop[4];                /* left, right, top, bottom, in crop units */
    uint8_t num_ref, valid, pad[2];
};

struct dcc_car_profile {
    uint8_t profile, compat, level, used;
    uint32_t hash;
    struct dcc_car_sps_diag sps;
};

/* beta.26 (diagnosis only): what the phone picture looked like at the last start of TAKEOVER; `gen` counts the starts */
struct dcc_car_take {
    uint32_t gen;
    uint8_t profile, compat, level, num_ref;
    uint16_t width, height, crop[4];
    int32_t pts_minus_pcr_ms;        /* first time stamp sent minus the factory PCR (ms), valid when pcr_known */
    uint32_t behind_pk;              /* ring packets behind the key unit that starts */
    uint32_t bump_90k;               /* how far the time stamp offset was raised so that the picture does not fall behind the last one sent (0 = not) */
    uint8_t pcr_known, retake, pad[2];
};

struct dcc_car_trans {
    uint32_t ms;
    uint8_t from, to, reason, pad;
};

struct dcc_car_stats {
    /* write path */
    uint32_t calls_observed, calls_fed, bytes_in, packets_in, packets_out;
    uint32_t sync_losses, garbage_bytes, resyncs;
    uint32_t pat_seen, pmt_seen, pmt_crc_bad, pmt_patched, pmt_nodesc, pmt_changed, pmt_multi;
    uint32_t pcr_seen, pcr_on_video;
    uint32_t engages, takeovers, retakes, returns, leaves, hard_exits, returns_no_idr;
    uint32_t leave_reason[DCC_CAR_R_KINDS];
    uint32_t slots_video, slots_null, null_made, units_out, key_units_out, pes_rewritten, pes_failed;
    uint32_t cc_errors_out, out_partial, out_overflow, sink_errors, out_backlog_max, gaps;
    uint32_t arm_fail_pmt, arm_fail_ctrl, arm_fail_src, arm_fail_key, arm_fail_block, ring_errors, skipped_units, ring_flushes, stale_keys;
    uint32_t idr_seen_hold;
    uint32_t ring_jumps;            /* beta.26: the ring jumped to the newest key unit (backlog at the output) instead of being thrown away */
    uint32_t pmt_same;              /* beta.26: PMTs that already carried the profile and level of the phone picture (left as they were) */
    uint32_t profile_same_triple;   /* beta.26: key units whose profile index differed but whose profile/constraint/level did not (no leave) */
    uint32_t profile_switches;      /* beta.26: access units whose SPS named another profile / constraint flags / level than the one before (the profile index changed) */
    uint32_t pts_bumps;             /* beta.25: TAKEOVERs whose time stamp offset was raised so that the first picture does not fall behind the last one sent before */
    /* phone path */
    uint32_t au_in, au_key, au_waiting, au_refused_full, au_refused_big, au_invalid, sps_found, sps_missing, cfg_gen, au_pk_max, au_bytes_kb;
    uint32_t extra_made;            /* AID2 build: phone packets sent in addition to the factory's own */
    uint32_t alive_notes;           /* beta.25: signs of life of the phone side that are not pictures (a changed keepalive counter in the slot) */
    uint32_t sps_width, sps_height; /* beta.25: the size of the picture in the last SPS that could be read (after cropping; 0 = none yet): diagnosis only */
    uint32_t sps_unreadable;        /* beta.25: SPS that were found in a key frame but could not be read down to the cropping fields */
    uint32_t sps_num_ref;           /* beta.26: reference pictures the last readable SPS announces */
    uint32_t sps_crop[4];           /* beta.26: cropping rectangle of the last readable SPS (left, right, top, bottom, crop units) */
    /* diagnosis (state file) */
    uint32_t pcr_gap_ms_last, pcr_gap_ms_max, pictures_10s, idr_gap_ms_last, idr_gap_ms_max;
    int32_t pts_minus_pcr_ms, pts_minus_pcr_min, pts_minus_pcr_max;
    uint32_t pts_diag_valid;
    int32_t pts_minus_fpts_ms, pts_minus_fpts_min, pts_minus_fpts_max;   /* beta.26: per picture, time stamp minus the time stamp of the latest factory picture */
    uint32_t pts_fdiag_valid;
};

struct dcc_car;

/* A sink takes bytes for the device: returns the number accepted (0..length; less than length = partial write), negative on error. */
typedef long (*dcc_car_sink)(const uint8_t *data, size_t length, void *opaque);

/* All control words come first; the big arrays at the end are never touched by dcc_car_init (the radio must not commit them before use). */
struct dcc_car {
    /* ---- shared, written by exactly one side ---- */
    volatile uint32_t head;          /* consumer: next ring packet to read (counts up, masked on use) */
    volatile uint32_t tail;          /* producer: next ring packet to write */
    volatile uint32_t dropped;       /* producer: units refused for lack of room */
    volatile uint32_t key_pos, key_valid;   /* producer: ring position of the newest key unit */
    volatile uint32_t flush_gen, flush_mark;/* producer: everything before flush_mark is stale (new session) */
    volatile uint32_t stop_gen;      /* producer: counts ends of a session */
    volatile uint32_t enabled;       /* controller: the carrier may act */
    volatile uint32_t src_active;    /* producer: a session is open */
    volatile uint32_t src_ms, src_seen;    /* producer: time of the last access unit */
    volatile uint32_t alive_ms, alive_seen;/* producer: time of the last sign of life that is not a picture (beta.25: the phone's keepalive counter moved) */
    volatile uint32_t ctrl_ms, ctrl_seen;  /* controller heartbeat */
    volatile uint32_t trans_head;    /* consumer: number of transitions recorded */
    volatile uint32_t key_req;       /* consumer: counts the times the ring was emptied while a source is active (a fresh key frame is needed) */

    /* ---- producer only ---- */
    struct dcc_car_profile prof[DCC_CAR_PROFILES];
    uint32_t cfg_hash;
    uint8_t cur_prof, want_key, last_pts_valid, pad0;
    uint64_t last_pts;

    /* ---- consumer only ---- */
    uint8_t carry[DCC_CAR_PACKET];
    uint8_t scratch[DCC_CAR_PACKET];
    uint8_t hunt_cnt[DCC_CAR_PACKET];
    uint32_t carry_len, hunt_pos, lock_left;
    uint8_t synced, engaged, state, vpid_known, pat_known, vcc_known, vcc_next, cc_delta, cc_resync, cc_check, last_reason, write_seen, arm_why;
    uint16_t pmt_pid, video_pid, pcr_pid, pad2;
    uint32_t last_write_ms, gap_flag;
    uint32_t seen_stop_gen, seen_dropped, seen_flush_gen;
    uint32_t hold_ms, takeover_ms, last_consume_ms, arm_block_until, arm_blocked, last_patch_prof_valid;
    uint32_t cur_unit_left, ret_ms;  /* ret_ms: start of RETURN_HOLD */
    struct dcc_car_take take;
    uint64_t pts_offset;             /* 33 bits */
    uint64_t cur_pts;
    uint8_t take_prof, last_patch_prof, pmt_gen, cur_first, patch_profile, patch_compat, patch_level, pts_sent;   /* pts_sent: a unit has been started, cur_pts is the last time stamp sent */
    uint64_t pcr_last, factory_pts;
    uint32_t factory_pts_have;
    uint32_t pcr_have, pcr_last_ms, idr_last_ms, idr_have, win_t0, win_units;
    uint32_t out_r, out_w;           /* byte offsets in out[] */
    uint32_t extra_on, extra_ms, extra_n;   /* AID2 build: packets may be added (set by the controller after dcc_car_init), the window of the limit and what went out in it */
    struct dcc_car_stats stats;
    struct dcc_car_trans trans[DCC_CAR_TRANS];

    /* ---- the big arrays ---- */
    struct dcc_car_meta meta[DCC_CAR_RING];
    uint8_t ring[DCC_CAR_RING][DCC_CAR_PACKET];
    uint8_t out[DCC_CAR_OUT_PACKETS * DCC_CAR_PACKET];
};

/* clears the control words, the counters and the state; not the big arrays */
void dcc_car_init(struct dcc_car *c);

/* ---- controller / phone side (one thread) ---- */
void dcc_car_set_enabled(struct dcc_car *c, int on);
void dcc_car_heartbeat(struct dcc_car *c, uint32_t ms);
/* A session starts (the first key frame of a phone video): what is in the ring is stale from here on. */
void dcc_car_session_begin(struct dcc_car *c, uint32_t ms);
/* The session ends (the phone stopped, the slot was reset, the key frame did not come): TAKEOVER is left on a picture boundary. */
void dcc_car_session_end(struct dcc_car *c);
/* The source delivered something (any access unit, also one that is not queued). */
void dcc_car_note_au(struct dcc_car *c, uint32_t ms);
/* beta.25: the phone side shows a sign of life that is not a picture (a picture that stands still sends only keepalive packets, and the receiver counts them into the slot's
 * flag word). A map that does not change is not a source that is gone: the 100 s "nothing consumed" limit of TAKEOVER counts from the later of the last ring packet and this. */
void dcc_car_note_alive(struct dcc_car *c, uint32_t ms);
/* Packetizes one Annex-B access unit into the ring. 0 = queued; -1 = invalid; -2 = no room (counted as dropped: the next unit must be a key frame);
 * -3 = a delta frame while a key frame is wanted (not queued). */
int dcc_car_push_au(struct dcc_car *c, const uint8_t *au, size_t length, uint64_t pts90k, int key, uint32_t ms);

/* ---- write path (one thread) ---- */
/* A new factory stream (isoTX opened): the first byte that arrives starts a packet. */
void dcc_car_stream_open(struct dcc_car *c);
/* The position in the stream is not known (bytes passed unobserved): look for the packet sync again. */
void dcc_car_stream_unknown(struct dcc_car *c);
/* Called at the start of every factory write: 1 = the carrier handles this call (dcc_car_feed), 0 = hand it to the device untouched and report
 * what the device accepted with dcc_car_observe. Starts the carrier when it is time and the position is a packet boundary. */
int dcc_car_engaged(struct dcc_car *c, uint32_t ms);
/* The carrier path of one buffer. Returns length (everything consumed) or -1 (the device failed). */
long dcc_car_feed(struct dcc_car *c, const uint8_t *data, size_t length, uint32_t ms, dcc_car_sink sink, void *opaque);
/* The pass-through path: the bytes the device accepted. Never changes them, never writes. */
void dcc_car_observe(struct dcc_car *c, const uint8_t *data, size_t length, uint32_t ms);
/* The carrier ends (switch, close): the queue and a partial packet go to the device as they are, the state goes to PASS and the carrier to observing. */
void dcc_car_release(struct dcc_car *c, dcc_car_sink sink, void *opaque, uint32_t ms);

/* ---- helpers ---- */
uint32_t dcc_car_crc32(const uint8_t *data, size_t length);
unsigned dcc_car_backlog_out(const struct dcc_car *c);     /* packets waiting for the device */
unsigned dcc_car_backlog_ring(const struct dcc_car *c);    /* packets waiting in the ring */

#endif
