#ifndef DCC_ALT111_INGRESS_H
#define DCC_ALT111_INGRESS_H

#include <stddef.h>
#include <stdint.h>

/* The frame rate ceiling offered to the phone for the second display, exactly as the working Delphi system derives it: a starting value from 1 to 19
 * stays, anything else becomes 20 (so the offer is never above 20). The same number goes to dcc_alt111_ingress_set_fps(). */
#define DCC_ALT111_FPS_DEFAULT 20
static inline int dcc_alt111_offer_fps(int start)
{
    return (start >= 1 && start <= 19) ? start : DCC_ALT111_FPS_DEFAULT;
}

/* 90000 / fps without a division helper (the libraries are linked without libgcc): shift and subtract; fps 1..121, anything else gives 0 */
static inline uint32_t dcc_alt111_ticks_per_picture(uint32_t fps)
{
    uint32_t rest = 90000u, quotient = 0;
    int bit;
    if (fps < 1u || fps > 121u) return 0;
    for (bit = 16; bit >= 0; --bit) {
        if ((rest >> bit) >= fps) { rest -= fps << bit; quotient |= 1u << bit; }
    }
    return quotient;
}

/* The frame rate the picture timeline assumes when the phone's packets carry no time stamp (the step of the 90 kHz clock is 90000 / fps). A value outside
 * 1..121 becomes DCC_ALT111_FPS_DEFAULT. Takes effect at once; stays for the process. */
void dcc_alt111_ingress_set_fps(int fps);
int dcc_alt111_ingress_fps(void);

/* One process-wide Type-111 ingress generation. begin() derives a fresh
 * continuous screen cipher for stream_connection_id and creates the shared
 * latest-frame slot. */
int dcc_alt111_ingress_begin(const uint8_t master_key[16],
                             uint64_t stream_connection_id);
int dcc_alt111_ingress_feed(const uint8_t *bytes, size_t length,
                            uint64_t now_ms, uint64_t first_pts90k);
int dcc_alt111_ingress_poll(uint64_t now_ms);
void dcc_alt111_ingress_stop(void);
/* beta.19: why the last dcc_alt111_ingress_begin failed (bit mask, see alt111_ingress.c); 0 = it did not fail. */
uint32_t dcc_alt111_ingress_last_error(void);
/* AID2 build: the next key frame of the phone is written to this file as well (one picture, H.264 with start codes; the text must stay where it is). NULL = not any more. */
void dcc_alt111_ingress_picture(const char *path);
uint32_t dcc_alt111_ingress_pictures(void);      /* how many were written */

/* Counters of the current process for the diagnosis (beta.15, see dcc_stage.h). Nothing here touches the stream. */
struct dcc_alt111_stats {
    uint32_t begins;        /* ingress generations started (one per accepted stream setup) */
    uint32_t fed_bytes;     /* bytes handed to the parser */
    uint32_t feeds;         /* feed calls */
    uint32_t feed_errors;   /* feed calls the parser refused (the receiver ends then) */
    uint32_t packets;       /* screen packets parsed */
    uint32_t configs;       /* VIDEO_CONFIG packets accepted */
    uint32_t config_errors; /* VIDEO_CONFIG packets refused (avcC not understood) */
    uint32_t frames;        /* VIDEO_FRAME packets seen */
    uint32_t published;     /* access units put into the slot */
    uint32_t idr;           /* of those, key frames */
    uint32_t dropped;       /* frames seen but not published (waiting for the first key frame) */
    uint32_t frame_errors;  /* frames refused (decrypt, conversion, slot) */
    uint32_t other_errors;  /* unknown opcode or bad packet */
    uint32_t keepalives;    /* keepalive and force-key-frame packets */
    uint32_t max_frame;     /* largest access unit published (bytes) */
    uint32_t last_frame;    /* size of the last one */
    uint32_t cfg_profile;   /* avcC: profile_idc of the last config (0 = none yet) */
    uint32_t cfg_level;     /* avcC: level_idc */
    uint8_t config_bytes[96]; /* the first bytes of the last avcC record (profile, SPS, PPS) for the log */
    uint32_t config_length;
    /* beta.17: what the phone really sends, and the way back. All counters run over every generation of the process (they do not start again at begin()). */
    uint32_t need_events;     /* key frame requests of the video part in the NavigationServer (it writes them into the slot) */
    uint32_t need_reasons;    /* mask of their reasons: 1 sequence jump, 2 queue full, 4 delta frames without a key frame, 8 no key frame in time, 16 sync request of the HMI */
    uint32_t loss_events;     /* episodes in which a key frame became necessary on this side (oversize frame, changed configuration, resume after a pause) */
    uint32_t oversize_frames; /* valid access units that did not fit the slot (dropped, never clipped) */
    uint32_t empty_configs;   /* VIDEO_CONFIG packets without a body (valid) */
    uint32_t same_configs;    /* VIDEO_CONFIG packets that repeated the current configuration (nothing restarts) */
    uint32_t max_seen_frame;  /* largest access unit seen, published or not (bytes, as Annex B) */
    uint32_t slices_p, slices_b, slices_i, slices_other, slices_unknown;   /* first slice type of the published frames (other = SP and SI) */
    uint32_t last_fail_opcode, last_fail_size;   /* the last screen packet the session refused: its opcode and body size */
    /* beta.23: the first bytes of the first refused configuration body (it is only SPS/PPS, no personal data) and the fallback that reads it as encrypted */
    uint8_t refused_bytes[96];
    uint32_t refused_length;       /* 0 = none refused yet; else the body size (the bytes above are the first 96 of it) */
    uint32_t config_decrypted;     /* configurations that were refused as sent but accepted after the cipher had been applied to a copy */
    uint32_t config_loose;         /* configurations accepted only when extra bytes after the PPS are ignored */
    uint32_t config_refused;       /* configurations refused in both readings */
    /* beta.25: the history of the access units in its own RAM file (dcc_video_gop.h); every error is counted and swallowed */
    uint32_t gop_mapped;           /* 1 = the history file is mapped and writable */
    uint32_t gop_map_fail;         /* tries to map it that failed (no history then; the slot works as before) */
    uint32_t gop_off;              /* tries that found the switch file DCC_GOP_OFF_FILE */
    uint32_t gop_appended, gop_restarts, gop_resets, gop_broken, gop_skipped, gop_errors;
    uint32_t gop_entries_max, gop_bytes_max;   /* the most units / bytes one history held */
    /* beta.25: the sign of life of a picture that stands still. The phone sends only keepalive packets then; they are counted into the upper 16 bits of the slot's flag word
     * (dcc_video_slot.h), where the HMI and the video part read them. Both run over every generation of the process. */
    uint32_t keepalive_seen;       /* keepalive packets seen (KEEPALIVE and KEEPALIVE_BODY; the older counter `keepalives` also counts the force-key-frame packets) */
    uint32_t keepalive_flag_writes;   /* of those, the ones whose counter reached the slot's flag word */
};
void dcc_alt111_ingress_stats(struct dcc_alt111_stats *out);

#endif
