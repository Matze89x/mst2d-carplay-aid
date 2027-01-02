#ifndef DCC_APPEAR_H
#define DCC_APPEAR_H

#include <stdint.h>

/* AID2 build: light or dark for the MAP of the second display, apart from setNightMode. In the car (2026-12-27) the phone accepted setNightMode day with status 0 and drew
 * the map of the cluster dark all the same, while the map on the main screen was light by day. Newer phones keep a separate appearance of the map for every display
 * (Apple, WWDC23 session 10150). A display says in /info that it knows it (four integers: uiAppearanceMode, uiAppearanceSetting, mapAppearanceMode, mapAppearanceSetting), and
 * a change goes out as {type: mapAppearanceUpdate, params: {uuid, appearanceMode, appearanceSetting}}, the same for the rest of the display with uiAppearanceUpdate. That these
 * two move the map of the cluster on a radio like this one is an assumption until it was seen in the car.
 *
 * appearanceMode: 0 light, 1 dark. appearanceSetting: 0 automatic, 1 the user's, 2 always. "By itself" in the menu is sent as 1, always day / always night as 2.
 *
 * Decision logic only (no CoreFoundation, no clock of its own; test/night_host.c): first the map, then the rest, one command at a time; again when mode or setting change and once
 * more after the first picture (dcc_appear_again()); a refusal is tried again after DCC_APPEAR_RETRY_MS, at most DCC_APPEAR_MAX_TRIES times. */

#define DCC_APPEAR_FILE "/dev/shmem/mst2-eu-feat-appear"   /* 0.5.3.17: only a file starting with 1 turns the four fields and the two commands on */
/* 0.5.3.17: off as delivered. The stable release of luka-dev/mib2q-carplay-rgi (read, nothing copied) tells the phone day or night for the cluster with two things only:
 * the flag nightMode as a real boolean in the display's entry of /info, and setNightMode repeated with the UUID of the cluster display. It sends neither the four
 * appearance fields nor mapAppearanceUpdate / uiAppearanceUpdate, and the owner's car with that release follows the lights. We have had both things since 2026-12-27,
 * but they came in together with the appearance part, so they never ran alone in a car. With the appearance part a phone set to "Always Dark" kept the cluster
 * map dark by day. have: the file could be read; c: its first character. */
static inline int dcc_appear_wanted(int have, char c) { return have && c == '1'; }
#define DCC_APPEAR_MAP_ACTION 21
#define DCC_APPEAR_UI_ACTION 22
#define DCC_APPEAR_RETRY_MS 2000u
#define DCC_APPEAR_MAX_TRIES 3u

struct dcc_appear_one { uint32_t told, value, tries, last_try; };
struct dcc_appear {
    struct dcc_appear_one one[2];      /* 0 the map, 1 the rest */
    uint32_t session, again_at, again; /* again: 1 = everything once more at again_at */
    uint32_t sent, refused, ok, failed, status[2];
};

static inline uint32_t dcc_appear_setting(uint32_t by_menu) { return by_menu ? 2u : 1u; }
/* 0.5.3.16: what is sent for the map of the cluster. Always "always" (2), also when the car decides: with 1 ("the user's") a phone whose own CarPlay appearance is
 * "Always Dark" kept the map of the cluster dark by day while the map on the main screen was light (a report with a log, and a photo of a second car). The owner's
 * rule: the cluster shows what the radio shows, and that follows the lights of the car. That 2 wins against the phone's own choice is not seen in a car yet. */
static inline uint32_t dcc_appear_marking(uint32_t by_menu) { (void)by_menu; return 2u; }
static inline uint32_t dcc_appear_value(uint32_t dark, uint32_t setting) { return (dark ? 1u : 0u) | (setting << 1); }
static inline uint32_t dcc_appear_mode(uint32_t value) { return value & 1u; }
static inline uint32_t dcc_appear_set(uint32_t value) { return value >> 1; }

static inline void dcc_appear_begin(struct dcc_appear *a)
{
    unsigned i;
    for (i = 0; i < 2u; ++i) { a->one[i].told = 0; a->one[i].tries = 0; a->one[i].last_try = 0; }
    a->session = 1;
    a->again = 0;
}

static inline void dcc_appear_again(struct dcc_appear *a, uint32_t at)
{
    a->again = 1;
    a->again_at = at;
}

/* Which command is due with `value`: DCC_APPEAR_MAP_ACTION, DCC_APPEAR_UI_ACTION or 0. ready = the phone is there and nothing else is on its way. */
static inline int dcc_appear_step(struct dcc_appear *a, uint32_t now, int ready, uint32_t value)
{
    unsigned i;
    if (!a->session || !ready) return 0;
    if (a->again && (int32_t)(now - a->again_at) >= 0) dcc_appear_begin(a);
    for (i = 0; i < 2u; ++i) {
        struct dcc_appear_one *o = &a->one[i];
        if (o->value != value) { o->value = value; o->told = 0; o->tries = 0; }
        if (o->told || o->tries >= DCC_APPEAR_MAX_TRIES) continue;
        if (o->tries && now - o->last_try < DCC_APPEAR_RETRY_MS) continue;
        return i ? DCC_APPEAR_UI_ACTION : DCC_APPEAR_MAP_ACTION;
    }
    return 0;
}

static inline void dcc_appear_sent(struct dcc_appear *a, int action, uint32_t now, int32_t result)
{
    unsigned i = action == DCC_APPEAR_UI_ACTION;
    ++a->one[i].tries;
    a->one[i].last_try = now;
    a->one[i].told = result == 0;
    if (result) { ++a->refused; a->status[i] = (uint32_t)result; } else ++a->sent;
}

static inline void dcc_appear_done(struct dcc_appear *a, int action, int32_t status)
{
    unsigned i = action == DCC_APPEAR_UI_ACTION;
    a->status[i] = (uint32_t)status;
    if (status) { ++a->failed; a->one[i].told = 0; } else ++a->ok;
}

#endif
