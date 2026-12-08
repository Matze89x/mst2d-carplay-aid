#ifndef DCC_TSF_H
#define DCC_TSF_H

#include <stddef.h>
#include <stdint.h>

/* "Factory-like" MPEG-TS profile for the cluster map (beta.15).
 *
 * The old profile (dcc_ts.h) wrote an access unit as soon as it arrived, in blocks of 64 packets, with the clock inside the video PID. The only
 * stream that is known to be accepted by an Active Info Display of this family (published numbers of another project for the same radio family,
 * a different cluster part number; our own capture of the factory stream, beta.13, is the evidence for OUR cluster) has this shape:
 *   PAT (PID 0) -> PMT on PID 0x10; PMT: PCR on its own PID 0x1000, H.264 (stream type 0x1b) on PID 0x11;
 *   constant bit rate: a block of 34 packets every 13 ms, every block starts with a PCR-only packet (adaptation field, no payload) and is padded
 *   with null packets (PID 0x1fff); the first block of a session also carries PAT and PMT;
 *   PES with PTS and DTS (equal), no AUD, SPS/PPS before every key frame; PCR runs 320 ms behind the presentation time.
 * Everything in the shape is a field of struct dcc_tsf_cfg, so that the numbers read from the capture of the factory stream can replace the
 * defaults without a new build (SD card file, see docs/VIDEOPROFIL.md); the optional PAT/PMT packets can be taken over byte for byte.
 *
 * The caller paces the blocks: dcc_tsf_next_block() builds the block that is due now, dcc_tsf_push_au() only queues the packets of an access unit.
 * Time stamps follow the arrival of the access units against the stream clock (PTS = clock + lead), never the clock of the phone: a phone that
 * stalls or restarts cannot make the clock jump. No allocation, no libc beyond memcpy/memset, no 64-bit division. */

#define DCC_TSF_PACKET 188u
#define DCC_TSF_MAX_BLOCK_PACKETS 64u
#define DCC_TSF_QUEUE_PACKETS 1536u   /* 288 KB: about 25 blocks of video at the default block size */

struct dcc_tsf_cfg {
    uint16_t pat_pid;         /* 0 */
    uint16_t pmt_pid;         /* 0x0010 */
    uint16_t pcr_pid;         /* 0x1000 (own PID, carries only PCR) ; 0 = the clock rides in the video PID (not used by default) */
    uint16_t video_pid;       /* 0x0011 */
    uint8_t block_packets;    /* 34, at most DCC_TSF_MAX_BLOCK_PACKETS, at least 4 */
    uint8_t pes_dts;          /* 1: PTS and DTS (equal); 0: PTS only */
    uint8_t key_rai;          /* 1: random access indicator on the first packet of a key frame */
    uint8_t psi_repeat;       /* PAT+PMT again every N blocks; 0 = only in the first block of a session */
    uint16_t block_ms;        /* 13; the PCR advances by block_ms * 27000 ticks of 27 MHz per block */
    uint32_t lead_90k;        /* 28800 = 320 ms: presentation time minus clock at the moment the access unit is queued */
    uint8_t pmt_descriptors;  /* 1: the generated PMT carries an AVC video descriptor built from avc_* below (when avc_profile != 0) */
    uint8_t avc_profile, avc_compat, avc_level;   /* profile_idc, constraint flags and level_idc of the stream's own SPS (set by the caller) */
    uint8_t have_tables;      /* 1: pat/pmt below are complete 188-byte packets taken over from the capture (continuity counters are set here) */
    uint8_t pat[DCC_TSF_PACKET];
    uint8_t pmt[DCC_TSF_PACKET];
};

struct dcc_tsf_stats {
    uint32_t blocks;          /* blocks built */
    uint32_t video_packets;   /* video packets sent */
    uint32_t null_packets;    /* padding sent */
    uint32_t aus;             /* access units queued */
    uint32_t key_aus;
    uint32_t overflows;       /* access units refused because the queue was full */
    uint32_t max_queue;       /* deepest queue seen (packets) */
    uint32_t max_au_packets;  /* largest access unit (packets) */
};

struct dcc_tsf {
    struct dcc_tsf_cfg cfg;
    struct dcc_tsf_stats stats;
    uint8_t queue[DCC_TSF_QUEUE_PACKETS][DCC_TSF_PACKET];
    uint32_t head, count;
    uint8_t cc_pat, cc_pmt, cc_video;
    uint8_t started;          /* the first block of this session has been built */
    uint8_t reserved;
    uint32_t blocks_since_psi;
    uint64_t clock90;         /* PCR base (90 kHz) of the NEXT block */
    uint64_t last_pts;        /* PTS of the access unit queued last */
    uint64_t sent_pts;        /* PTS of the access unit whose first packet left the queue last (what the receiver has seen); last_pts goes back to it when queued access units are dropped */
};

/* defaults of the profile above */
void dcc_tsf_default_cfg(struct dcc_tsf_cfg *cfg);
/* 0 = usable */
int dcc_tsf_check_cfg(const struct dcc_tsf_cfg *cfg);

/* Starts a session (first key frame). The queue is emptied, counters of the session start again, the stream clock restarts. */
int dcc_tsf_start(struct dcc_tsf *t, const struct dcc_tsf_cfg *cfg);

/* Queues one Annex-B access unit (SPS/PPS already in front of a key frame). 0 = queued, -1 = invalid, -2 = queue full (nothing queued: the caller
 * drops the waiting access units with dcc_tsf_drop_waiting() and asks for a key frame; a key frame that arrives is pushed again after the drop). */
int dcc_tsf_push_au(struct dcc_tsf *t, const uint8_t *au, size_t length, int key);

/* Builds the block that is due now into out (cfg.block_packets * 188 bytes). Always succeeds once started: with nothing queued the block is a
 * PCR packet plus null packets, which keeps the stream clock running. Returns the number of video packets in the block. */
unsigned dcc_tsf_next_block(struct dcc_tsf *t, uint8_t *out);

/* Throws away everything that is queued (the next access unit must be a key frame). The clock goes on; the continuity counter of the video PID is
 * rewound by the packets that never left, so the stream the receiver sees has no gap, and the time stamps go on from the last access unit that
 * began to leave. A packet that was already written stays written: when the queue is cut in the middle of an access unit, that access unit ends
 * short (use dcc_tsf_drop_waiting to avoid it). */
void dcc_tsf_flush(struct dcc_tsf *t);

/* Throws away the access units that have not started to leave yet and keeps the one that is in flight (its remaining packets), so that no PES
 * packet is cut in half and the continuity counters stay gapless. Returns the number of packets dropped. The next access unit pushed must be a key
 * frame (the dropped ones were references of the following frames); the caller asks for one. */
uint32_t dcc_tsf_drop_waiting(struct dcc_tsf *t);

/* The stream clock (PCR base) in 90 kHz and the packets still queued. */
uint64_t dcc_tsf_clock90(const struct dcc_tsf *t);
uint32_t dcc_tsf_queued(const struct dcc_tsf *t);

#endif
