#ifndef DCC_VEFEED_H
#define DCC_VEFEED_H

#include <stdint.h>
#include "dcc_nv12.h"

/* The phone picture goes into the input buffer of the factory map encoder (VE_Encode inside NavigationServer). The factory keeps everything else:
 * the encoder settings (Baseline, level 3.1, the window the cluster is coded for), the timing, the transport stream and the way to the cluster.
 * Whenever there is no usable phone picture the factory map stays untouched. */
struct dcc_vefeed_stats {
    uint32_t install_step;   /* 0 = hook installed, otherwise the step that failed (see dcc_runtime_hook.h; 100 = the code at the address is not the known one) */
    uint32_t install_err;
    uint32_t calls;          /* calls of VE_Encode seen */
    uint32_t put;            /* phone pictures put into the buffer */
    uint32_t pass_off, pass_no_picture, pass_old, pass_geometry;
    uint32_t first_bytes;    /* size of the first input buffer seen (bytes) */
    uint32_t first_stride;   /* row length derived from it (0 = did not fit) */
    uint32_t published;
    uint32_t put_fitted;     /* of put: pictures that were fitted on the decoder side (only copied here) */
    uint32_t held;           /* times the picture on show was handed over again because the data limit was used up */
    uint32_t out_frames, out_bytes, out_max;   /* what the factory encoder produced from phone pictures */
    uint32_t limit_kbit, prescale;             /* the options in force */
    uint32_t put_extern;     /* of put: pictures that came from the decoder program */
    uint32_t put_test;       /* test pictures (colour bars) put into the buffer */
    uint32_t gap_count, gap_sum, gap_max, gap_over_200;   /* time between two new pictures at the encoder (ms; pauses over 3 s are left out) */
    uint32_t window_kind;    /* the cluster named by the encoder buffer: 0 = no known size seen yet, 1 = 12.3" (800 x 480), 2 = 10.25" (1010 x 376) */
    uint32_t window_changes; /* times the window in use was changed after the start (0 or 1) */
    uint32_t delay_count, delay_sum, delay_max;   /* beta.44: time from the unit of the phone taken by the video part to its picture in the encoder buffer (ms) */
};

int dcc_vefeed_install(uint32_t (*clock_ms)(void));
void dcc_vefeed_enable(int on);
/* The phone is there but its picture has not changed (it sends sign-of-life packets only): the last picture stays valid. */
void dcc_vefeed_alive(uint32_t now_ms);
void dcc_vefeed_test(int on);   /* 1 = colour bars instead of any other picture, with or without a phone */
/* prescale: 1 = fit the picture on the decoder side (default), 0 = fit it inside the encoder call as before beta.33.
 * limit_kbit: 0 = no limit (default), otherwise the coded data to the cluster is held to about this many kbit/s by showing a picture longer. */
void dcc_vefeed_options(int prescale, uint32_t limit_kbit);
struct dcc_decshare;
void dcc_vefeed_share(struct dcc_decshare *block);
void dcc_vefeed_window(uint32_t kind);   /* the kind kept from an earlier start (1 or 2), before the hook is installed */
void dcc_vefeed_publish(const struct dcc_i420_source *source, uint32_t now_ms);
const struct dcc_vefeed_stats *dcc_vefeed_get_stats(void);
uint32_t dcc_vefeed_take_gap_peak(void);     /* largest gap between two new pictures since the last call (ms) */
uint32_t dcc_vefeed_take_delay_peak(void);   /* largest delay since the last call (ms) */
void dcc_vefeed_ask_luma(void);              /* beta.50: the next picture put into the encoder buffer is measured once (mean brightness) */
uint32_t dcc_vefeed_peek_luma(void);         /* 0.5.1.6: the same value, left in place for the measurement */
uint32_t dcc_vefeed_take_luma(void);         /* that brightness + 1 (1..256), 0 = no picture was measured since the last call */

#endif
