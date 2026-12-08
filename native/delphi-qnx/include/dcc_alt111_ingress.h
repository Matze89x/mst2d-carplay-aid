#ifndef DCC_ALT111_INGRESS_H
#define DCC_ALT111_INGRESS_H

#include <stddef.h>
#include <stdint.h>

/* One process-wide Type-111 ingress generation. begin() derives a fresh
 * continuous screen cipher for stream_connection_id and creates the shared
 * latest-frame slot. */
int dcc_alt111_ingress_begin(const uint8_t master_key[16],
                             uint64_t stream_connection_id);
int dcc_alt111_ingress_feed(const uint8_t *bytes, size_t length,
                            uint64_t now_ms, uint64_t first_pts90k);
int dcc_alt111_ingress_poll(uint64_t now_ms);
void dcc_alt111_ingress_stop(void);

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
    uint32_t need_reasons;    /* mask of their reasons: 1 sequence jump, 2 queue full, 4 delta frames without a key frame, 8 no key frame in time */
    uint32_t loss_events;     /* episodes in which a key frame became necessary on this side (oversize frame, changed configuration, resume after a pause) */
    uint32_t oversize_frames; /* valid access units that did not fit the slot (dropped, never clipped) */
    uint32_t empty_configs;   /* VIDEO_CONFIG packets without a body (valid) */
    uint32_t same_configs;    /* VIDEO_CONFIG packets that repeated the current configuration (nothing restarts) */
    uint32_t max_seen_frame;  /* largest access unit seen, published or not (bytes, as Annex B) */
    uint32_t slices_p, slices_b, slices_i, slices_other, slices_unknown;   /* first slice type of the published frames (other = SP and SI) */
    uint32_t last_fail_opcode, last_fail_size;   /* the last screen packet the session refused: its opcode and body size */
};
void dcc_alt111_ingress_stats(struct dcc_alt111_stats *out);

#endif
