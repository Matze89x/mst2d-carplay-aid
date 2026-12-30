#ifndef DCC_DECSHARE_H
#define DCC_DECSHARE_H

#include <stdint.h>
#include "dcc_video_slot.h"
#include "dcc_feed.h"

/* The decoder as a program of its own (feed/ve_program.c, from beta.34). The video part inside the NavigationServer starts it, hands it the phone's
 * access units through a second latest-frame slot (DCC_DECIN_PATH, a struct dcc_video_slot) and takes the finished window pictures out of this
 * shared block. A fault inside the decoder then ends that program only; the NavigationServer keeps running and starts it again.
 * Both objects live in RAM (/dev/shmem) and are created by the video part. */
#ifndef DCC_DECSHARE_PATH          /* the computer test names its own files */
#define DCC_DECSHARE_PATH "/dev/shmem/mst2_eu_dec_pics"
#define DCC_DECIN_PATH "/dev/shmem/mst2_eu_dec_in"
#endif
#define DCC_DECSHARE_MAGIC 0x31434544u
#define DCC_DECSHARE_VERSION 4u
/* The same words stand in the video part and in the decoder program (they are built in two steps); native/delphi-qnx/verify.sh compares them, so that
 * a package never carries a decoder program that does not fit the video part (it would refuse the block and never start). */
#define DCC_DECSHARE_STR2(x) #x
#define DCC_DECSHARE_STR(x) DCC_DECSHARE_STR2(x)
#define DCC_DECSHARE_TAG "mst2-eu-decshare-version-" DCC_DECSHARE_STR(DCC_DECSHARE_VERSION)
#define DCC_DECSHARE_WIDTH 800u     /* the window used when the video part has not named one (width, height below) */
#define DCC_DECSHARE_HEIGHT 480u
#define DCC_DECSHARE_PIC DCC_FEED_MAX_PIC   /* room for the larger of the two window pictures; NV12, rows of the window's width, no padding */

/* AID2 build: the units for the decoder program stand in a short queue instead of a single slot, so two units that arrive close together are both decoded.
 * Unit number n (counted from 0 at every start of the program) lies in q[n % DCC_DECIN_UNITS]; in_count is raised after the unit is complete. */
#define DCC_DECIN_UNITS 8u
struct dcc_decin { struct dcc_video_slot q[DCC_DECIN_UNITS]; };

struct dcc_decshare {
    uint32_t magic, version;
    /* written by the video part */
    volatile uint32_t generation;   /* a new number for every start of the program; a program that sees another number than its own ends itself */
    volatile uint32_t gate_alive;   /* counts once a second; standing still for 10 s means the NavigationServer is gone: the program ends itself */
    volatile uint32_t epoch;        /* a change means: units were lost or a new phone connection, drop everything and wait for a key frame */
    volatile uint32_t want_neon;    /* read when the decoder is opened */
    volatile uint32_t quit;         /* 1 = the program ends itself */
    volatile int32_t reading, held; /* picture the encoder hook is copying / has on show (-1 = none): never written by the program meanwhile */
    /* written by the program */
    volatile uint32_t alive;        /* counts every turn of its loop */
    volatile uint32_t pid;
    volatile int32_t ready;         /* newest finished picture (-1 = none) */
    volatile uint32_t published;    /* finished pictures so far */
    volatile uint32_t need;         /* counts the times it waits for a key frame */
    volatile uint32_t units, decoded, errors, lost, open_fail;
    volatile uint32_t faults, fault_signal;   /* a fault caught inside the decoder: counted, then the program ends itself */
    volatile uint32_t neon;         /* 1 = the decoder in use runs the NEON routines */
    volatile uint32_t work_ms_sum, work_ms_max;   /* time for decoding and fitting one picture */
    volatile uint32_t in_count;     /* written by the video part: units put into the queue since this start of the program */
    volatile uint32_t width, height;   /* written by the video part: the window of the cluster in this car (800 x 480 or 1010 x 376), may change once after the start */
    volatile uint32_t pic_w[3], pic_h[3];   /* written by the program before a picture is named in ready: the window that picture was fitted to */
    uint8_t pic[3][DCC_DECSHARE_PIC];
    /* beta.44, behind the pictures so that nothing above moves: written by the program before a picture is named in ready: the time (ms, the clock of the
     * video part) at which the video part took the unit this picture was decoded from; 0 = not known. Only read for the delay counters. */
    volatile uint32_t pic_in_ms[3];
};

#endif
