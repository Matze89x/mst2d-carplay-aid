/* 0.5.1.12: the area for the phone's cards follows the view of the instrument cluster (no menu row; first step: only with the debug file).
 *
 * The 12.3 inch cluster has two views: big dials with a narrow map between them, and small dials with a wide map. Upper and lower edge are the same in
 * both; at the sides the wide view shows more. The phone is told two view areas at the connection (same picture, same size; they differ in the safe area
 * only: dcc_display_wide()). While the cluster shows the wide view the phone is asked to use the second one, with the command
 *     {type: updateViewArea, params: {uuid, viewAreaIndex, animationDurationMillis, adjacentViewAreas: [the other index]}}
 * through the same sender as every other command. Without adjacentViewAreas a phone ignores the command (reported from a car by another MST2 project).
 *
 * Where the view comes from: the HMI part asks the radio's cluster service (attribute 100, factory names 1 normal, 2 large) and writes the number to
 * DCC_VIEWAREA_CAR_FILE. "large" is taken as the wide view. No file, or any other number: nothing is sent, the first area stays.
 *
 * This header is the rule only (no radio needed, test/viewarea_host.c): a change must stand for DCC_VIEWAREA_SETTLE_MS, one command at a time, at most
 * DCC_VIEWAREA_MAX_TRIES sends for one change, and the phone's answer decides which area counts as shown. */
#ifndef DCC_VIEWAREA_H
#define DCC_VIEWAREA_H

#include <stdint.h>

#define DCC_VIEWAREA_ACTION 9            /* the number the controller thread gives this command */
#define DCC_VIEWAREA_CAR_FILE "/dev/shmem/mst2-eu-clusterview.car"
#define DCC_VIEWAREA_SETTLE_MS 700u      /* so long a new view must stand before the phone is told */
#define DCC_VIEWAREA_RETRY_MS 2000u
#define DCC_VIEWAREA_MAX_TRIES 3u

/* 0.5.1: this part has not run on a radio yet, and the package is delivered with the debug file on card 1. So the debug file alone does not switch it on:
 * a second, empty file mst2-eu-viewtest (or .txt) in the top folder of the SD card, or DCC_VIEWAREA_TEST_RAM, is needed as well (the HMI part: ViewTest.java). */
#define DCC_VIEWAREA_TEST_RAM "/dev/shmem/mst2-eu-viewtest"
#define DCC_VIEWAREA_TEST_PLACES { DCC_VIEWAREA_TEST_RAM, "/sdc1/mst2-eu-viewtest", "/sdc1/mst2-eu-viewtest.txt", "/sdc2/mst2-eu-viewtest", "/sdc2/mst2-eu-viewtest.txt", "/sdc0/mst2-eu-viewtest", "/sdc0/mst2-eu-viewtest.txt" }
static inline int dcc_viewarea_allowed(int debug_on, int test_file) { return debug_on && test_file; }

struct dcc_viewarea {
    uint32_t want;         /* the area the cluster's view asks for: 0 narrow, 1 wide */
    uint32_t want_since;
    uint32_t current;      /* the area the phone has (it starts with 0, initialViewArea) */
    uint32_t asked;        /* the area of the command that is on its way */
    uint32_t tries;        /* sends for the current wish */
    uint32_t last_try;
    uint32_t changes, sent, refused, ok, failed, status, gave_up;
};

/* The first character of the car file: 1 = wide, 0 = narrow, -1 = not known (nothing changes). */
static inline int dcc_viewarea_index(char car)
{
    return car == '2' ? 1 : car == '1' ? 0 : -1;
}

/* A session begins: the phone shows the first area. */
static inline void dcc_viewarea_begin(struct dcc_viewarea *v)
{
    uint32_t *w = (uint32_t *)v;
    unsigned i;
    if (!v) return;
    for (i = 0; i < sizeof(*v) / sizeof(uint32_t); ++i) w[i] = 0;
}

static inline void dcc_viewarea_observe(struct dcc_viewarea *v, int index, uint32_t now)
{
    if (!v || index < 0 || (uint32_t)index == v->want) return;
    v->want = index ? 1u : 0u;
    v->want_since = now;
    v->tries = 0;
    ++v->changes;
}

/* 1: the command for v->want is due now. */
static inline int dcc_viewarea_step(const struct dcc_viewarea *v, uint32_t now, int ready)
{
    if (!v || !ready || v->want == v->current) return 0;
    if (now - v->want_since < DCC_VIEWAREA_SETTLE_MS) return 0;
    if (v->tries >= DCC_VIEWAREA_MAX_TRIES) return 0;
    if (v->tries && now - v->last_try < DCC_VIEWAREA_RETRY_MS) return 0;
    return 1;
}

static inline void dcc_viewarea_sent(struct dcc_viewarea *v, uint32_t now, uint32_t index, int32_t result)
{
    if (!v) return;
    ++v->tries;
    v->last_try = now;
    v->asked = index;
    if (result) {
        ++v->refused;
        v->status = (uint32_t)result;
        if (v->tries >= DCC_VIEWAREA_MAX_TRIES) ++v->gave_up;
    } else {
        ++v->sent;
    }
}

/* The phone answered the command for v->asked. */
static inline void dcc_viewarea_done(struct dcc_viewarea *v, int32_t status)
{
    if (!v) return;
    v->status = (uint32_t)status;
    if (status) {
        ++v->failed;
        if (v->tries >= DCC_VIEWAREA_MAX_TRIES) ++v->gave_up;
        return;
    }
    ++v->ok;
    v->current = v->asked;
    if (v->current == v->want) v->tries = 0;
}

#endif
