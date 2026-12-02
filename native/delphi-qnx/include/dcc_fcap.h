#ifndef DCC_FCAP_H
#define DCC_FCAP_H

#include <stddef.h>
#include <stdint.h>

/* Read-only capture of the STRUCTURE of what the factory navigation writes to the cluster video device (beta.13).
 *
 * Purpose: the only evidence for how the factory stream looks on THIS radio and cluster (PIDs, timestamps, block size, PAT/PMT, SPS/PPS)
 * so that our own stream can be built like it. Nothing is changed: the factory data still goes where it went.
 *
 * What is recorded (text): timing and sizes of every write, a per-write PID histogram, continuity-counter errors, PCR values, the PES
 * header of every access unit (stream id, PTS/DTS, NAL unit TYPES only), the PAT and PMT packets, SPS/PPS and the first 96 bytes of the first
 * two writes. NOT recorded: any picture data (slice bytes) - the map content cannot be recovered from the log.
 *
 * Cost on the hot path: a few header bytes per 188-byte packet, no allocation, no file access, no lock. Everything is in static arrays with
 * hard limits (see factory_capture.c); the file is written by the video gate's worker thread. */

#define DCC_FCAP_FILE "/dev/shmem/mst2-eu-factory-ts.log"
#define DCC_FCAP_FILE_LIMIT 90000u
#define DCC_FCAP_LINE_MAX 640u

/* clock_ok = 0: timestamps are all 0 (the radio's clock could not be read). Say so in the header line. */
void dcc_fcap_set_clock(int clock_ok);

/* The isoTX (iso = 1) device or another /dev/transport_server/... path was opened / a tracked descriptor was closed. */
void dcc_fcap_open(uint32_t ms, int slot, int iso, const char *path);
void dcc_fcap_close(uint32_t ms, int slot);

/* One write or writev to the device: begin, one segment per buffer (a plain write has one), end. begin returns 0 when another thread is
 * inside a capture call: that write is then not recorded and the caller must NOT call segment or end for it. */
int dcc_fcap_begin(uint32_t ms, int slot, int segments);
void dcc_fcap_segment(const void *data, size_t length);
void dcc_fcap_end(void);

/* Formats the next pending line (including the newline) into out; returns its length, 0 when nothing is pending. cap should be at least
 * DCC_FCAP_LINE_MAX; a smaller buffer gives a truncated line, never an overflow. */
size_t dcc_fcap_next_line(char *out, size_t cap);

/* Every 10 s of activity: a line with the counters of the interval (writes, bytes, packets, null packets, PES starts, PCRs, errors, write
 * size and write gap minimum/maximum/average). Returns 0 when it is not yet time or nothing happened. */
size_t dcc_fcap_summary_line(char *out, size_t cap, uint32_t ms);

uint32_t dcc_fcap_events(void);
void dcc_fcap_reset(void);   /* for the host test only */

#endif
