#ifndef DCC_MAPURL_H
#define DCC_MAPURL_H

#include <stdint.h>

/* What the second display shows is chosen by the URL the radio offers the phone (initialURL in /info, and requestUI later): the base
 * maps:/car/instrumentcluster, either as the map (/map) or as the instruction-card view (no /map, always with a query), and a query that picks the extras.
 * The working Delphi system builds it from small option files, one value per file, read from a RAM file first and from a persistent copy second, and
 * builds it again (and sends requestUI) when a file changes while the car runs. This header is the pure part: reading the words of such a file, the
 * state word that tells when something changed, and the URL itself (no file access, no clock), so that the host test can go through every case.
 *
 * Files (RAM name /dev/shmem/mst2-eu-<name>, persistent copy DCC_MAPURL_DIR/<name>; the RAM file wins even when its content is not understood):
 *   cards.mode      first character c = instruction-card view, m = map (also the words "cards" and "map"); anything else = map
 *   eta.mode        1 / on = show the arrival time, 0 / off = not (also y, j, t / n, f); anything else = off
 *   speedlimit.mode the same for the speed limit
 *   layout.mode     t = top, l = left, r = right aligned maneuver (also the words top, left, right); anything else = top
 *   carplay.cluster the first three characters "off": the second display is NOT offered at all (/info stays the radio's own answer)
 * The URL:
 *   instruction cards: base?showETA=yes|no&maneuverLayout=topAligned|leftAligned|rightAligned&showSpeedLimit=yes|no   (no /map; the query is always there)
 *   map (AID2 build):  base/map and the same whole query. A phone that is told nothing about the arrival time draws its panel and moves the vehicle aside; with
 *                      showETA=no the map stands alone and the vehicle in the middle (seen by tetesh/mst2-delphi-mod on the 10.25 inch cluster, Apple and Google).
 * WARNING (measured by other projects): maneuverLayout=topAligned in the instruction-card view can lower the phone's frame rate a lot; the reference behaviour uses the card view, which is the default; cards.mode = m gives the map. */

#define DCC_MAPURL_BASE "maps:/car/instrumentcluster"
#define DCC_MAPURL_DIR "/extbin/apps/mst2-eu-carplay-maps/"
#define DCC_MAPURL_RAM "/dev/shmem/mst2-eu-"
#define DCC_MAPURL_POLL_MS 500u          /* how often the controller looks at the files while a session runs */
#define DCC_MAPURL_RETRY_MS 3000u
#define DCC_MAPURL_MAX_TRIES 4u
#define DCC_MAPURL_SWITCH "/dev/shmem/mst2-eu-feat-mode"   /* first character 0 = the files are not read: the URL stays the old plain one */
#define DCC_MAPURL_ACTION 5              /* the number the controller thread gives showUI for a changed URL */
/* AID2 build: a changed URL goes to the second display by its uuid ("showUI" with uuid and url). requestUI without a uuid was accepted by the phone, but it
 * speaks to the main screen: only that one changed, the cluster kept its old layout until the cable was pulled. Seen in the car
 * (2026-12-27): a plain showUI changes the layout at once, but on the way back to the instruction cards the card itself stays away until the next maneuver or the next
 * announcement; only the arrival time is there. Ending the screen first (stopUI, then showUI), connecting the phone again, and a first showUI with another place of the
 * cards were tried in the car and did worse (with the last one the arrival time of Waze stayed away). So: showUI, once.
 * DCC_MAPURL_KEY_MS after the phone accepted it one forceKeyFrame follows. */
#define DCC_MAPURL_KEY_ACTION 8
#define DCC_MAPURL_KEY_MS 400u
/* 0.5.1.5: the request for the cluster display is sent a second time in every connection, this long after the first one went out. Report from a car
 * (wireless adapter, 0.5.0): the cluster stayed empty after the start until a map option was changed by hand, which is nothing but a second requestUI. */
#define DCC_MAPURL_AGAIN_MS 6000u

struct dcc_mapmode {
    char cards;        /* 'm' map, 'c' instruction cards */
    uint32_t eta;      /* 0 / 1 */
    uint32_t speed;    /* 0 / 1 */
    char layout;       /* 't', 'l', 'r' */
};

static inline char dcc_mapurl_lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c; }

static inline void dcc_mapurl_default(struct dcc_mapmode *m)
{
    m->cards = 'c';
    m->eta = 1;
    m->speed = 0;
    m->layout = 't';
}

/* The map alone has no panel at the side: whatever the files say about the arrival time and the place of the cards counts only in the view with cards. */
static inline void dcc_mapurl_settle(struct dcc_mapmode *m)
{
    if (m->cards == 'c') return;
    m->eta = 0;
    m->layout = 't';
}

static inline unsigned dcc_mapurl_skip(const char *t, unsigned n)
{
    unsigned i = 0;
    while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) ++i;
    return i;
}

/* 'c', 'm' or 0 (not understood) */
static inline char dcc_mapurl_parse_cards(const char *t, unsigned n)
{
    unsigned i = dcc_mapurl_skip(t, n);
    char c = i < n ? dcc_mapurl_lower(t[i]) : 0;
    return (c == 'c' || c == 'm') ? c : 0;
}

/* 0.5.2.10: 1 = the file of the menu row says "auto": the view is then taken from the RAM file cards.auto (written by the HMI bundle: m while the radio shows
 * its own arrows, c otherwise); without that file the cards. */
static inline int dcc_mapurl_parse_auto(const char *t, unsigned n)
{
    unsigned i = dcc_mapurl_skip(t, n);
    return i < n && dcc_mapurl_lower(t[i]) == 'a';
}

/* 1 = on, 0 = off, -1 = not understood. A lone "o" means off (the old file format); "on" is on, "off" is off. */
static inline int dcc_mapurl_parse_flag(const char *t, unsigned n)
{
    unsigned i = dcc_mapurl_skip(t, n);
    char c = i < n ? dcc_mapurl_lower(t[i]) : 0;
    if (c == '1' || c == 'y' || c == 'j' || c == 't') return 1;
    if (c == '0' || c == 'n' || c == 'f') return 0;
    if (c == 'o') return (i + 1u < n && dcc_mapurl_lower(t[i + 1u]) == 'n') ? 1 : 0;
    return -1;
}

/* 't', 'l', 'r' or 0 (not understood) */
static inline char dcc_mapurl_parse_layout(const char *t, unsigned n)
{
    unsigned i = dcc_mapurl_skip(t, n);
    char c = i < n ? dcc_mapurl_lower(t[i]) : 0;
    return (c == 't' || c == 'l' || c == 'r') ? c : 0;
}

/* 1 = the content of carplay.cluster starts with "off" (not offered) */
static inline int dcc_mapurl_cluster_off(const char *t, unsigned n)
{
    unsigned i = dcc_mapurl_skip(t, n);
    return i + 3u <= n && dcc_mapurl_lower(t[i]) == 'o' && dcc_mapurl_lower(t[i + 1u]) == 'f' && dcc_mapurl_lower(t[i + 2u]) == 'f';
}

/* 1 = the URL is the map form: the base, then "/map", then the end or a query ('?'). 0 = anything else (the base alone, the instruction-card view, any other URL). */
static inline int dcc_mapurl_is_map(const char *url)
{
    const char *base = DCC_MAPURL_BASE, *map = "/map";
    if (!url) return 0;
    while (*base) { if (*url != *base) return 0; ++url; ++base; }
    while (*map) { if (*url != *map) return 0; ++url; ++map; }
    return *url == 0 || *url == '?';
}

/* The word for the RAM file DCC_MAPURL_INSTRUCTIONS_FILE (beta.25; the working Delphi system writes the same file, the HMI reads it): "native\n" when the
 * offered URL is the map form (the cluster map is drawn by the phone as a map), "carplay\n" otherwise. */
#define DCC_MAPURL_INSTRUCTIONS_FILE "/dev/shmem/mst2-eu-instructions"
static inline const char *dcc_mapurl_instructions_word(const char *url)
{
    return dcc_mapurl_is_map(url) ? "native\n" : "carplay\n";
}

/* every combination has its own word: bit 0 cards, 1 eta, 2 speed limit, 3..4 layout (0 top, 1 left, 2 right) */
static inline uint32_t dcc_mapurl_word(const struct dcc_mapmode *m)
{
    uint32_t layout = m->layout == 'l' ? 1u : m->layout == 'r' ? 2u : 0u;
    return (m->cards == 'c' ? 1u : 0u) | (m->eta ? 2u : 0u) | (m->speed ? 4u : 0u) | (layout << 3);
}

static inline unsigned dcc_mapurl_put(char *out, unsigned cap, unsigned at, const char *text)
{
    while (*text && at + 1u < cap) out[at++] = *text++;
    return at;
}

/* The URL for the mode, terminated; returns its length. The longest URL has 90 characters: a buffer under DCC_MAPURL_MIN_BUFFER gets an empty string and 0. */
#define DCC_MAPURL_MIN_BUFFER 96u
static inline unsigned dcc_mapurl_build(const struct dcc_mapmode *m, char *out, unsigned cap)
{
    unsigned n = 0;
    int eta = m->eta ? 1 : 0, speed = m->speed ? 1 : 0;
    const char *layout = m->layout == 'l' ? "leftAligned" : m->layout == 'r' ? "rightAligned" : "topAligned";
    if (!out || !cap) return 0;
    if (cap < DCC_MAPURL_MIN_BUFFER) { out[0] = 0; return 0; }
    n = dcc_mapurl_put(out, cap, n, DCC_MAPURL_BASE);
    if (m->cards != 'c') n = dcc_mapurl_put(out, cap, n, "/map");
    n = dcc_mapurl_put(out, cap, n, eta ? "?showETA=yes" : "?showETA=no");
    n = dcc_mapurl_put(out, cap, n, "&maneuverLayout=");
    n = dcc_mapurl_put(out, cap, n, layout);
    n = dcc_mapurl_put(out, cap, n, speed ? "&showSpeedLimit=yes" : "&showSpeedLimit=no");
    out[n] = 0;
    return n;
}

/* ---- the change of the URL while a session runs ---- */

struct dcc_urlwatch {
    uint32_t valid;         /* a URL built from the files was offered: applied is its word */
    uint32_t applied;
    uint32_t pending;       /* a requestUI for the latest word still has to be accepted */
    uint32_t tries, last_try;
    uint32_t changes;       /* changes of the word seen while a session ran */
    uint32_t sent, refused, ok, failed, status;
    uint32_t key_due, key_at, keys;     /* one forceKeyFrame after an accepted showUI */
    uint32_t again, again_at, agains;   /* 0.5.1.5: the second request of a connection: 0 = not armed, 1 = waiting, 2 = asked for; how many so far */
};

static inline void dcc_urlwatch_init(struct dcc_urlwatch *w)
{
    uint32_t *p = (uint32_t *)w;
    unsigned i;
    if (!w) return;
    for (i = 0; i < sizeof(*w) / sizeof(uint32_t); ++i) p[i] = 0;
}

/* The URL for this word was handed to the phone (in /info, or by a requestUI): nothing is pending. */
static inline void dcc_urlwatch_applied(struct dcc_urlwatch *w, uint32_t word)
{
    if (!w) return;
    w->valid = 1;
    w->applied = word;
    w->pending = 0;
    w->tries = 0;
    w->key_due = 0;
    w->again = 0;
}

/* 0.5.1.5: 1 = the second request of this connection is due now (told once per connection): the caller's next dcc_urlwatch_step() sends requestUI with the
 * URL in force. first_out = the first requestUI of the connection went out. A change that is waiting anyway is not doubled. */
static inline int dcc_urlwatch_again(struct dcc_urlwatch *w, uint32_t now, int first_out)
{
    if (!w || !w->valid || !first_out || w->again == 2u) return 0;
    if (!w->again) { w->again = 1; w->again_at = now + DCC_MAPURL_AGAIN_MS; return 0; }
    if ((int32_t)(now - w->again_at) < 0) return 0;
    w->again = 2;
    ++w->agains;
    if (!w->pending) { w->pending = 1; w->tries = 0; }
    return 1;
}

/* 1 = the word differs from the one in force: the caller builds the URL again. send_needed = 0 when the first requestUI of the session has not gone out
 * yet (it will carry the new URL anyway). */
static inline int dcc_urlwatch_change(struct dcc_urlwatch *w, uint32_t word, int send_needed)
{
    if (!w || !w->valid || w->applied == word) return 0;
    w->applied = word;
    ++w->changes;
    w->tries = 0;
    w->key_due = 0;
    w->pending = send_needed ? 1u : 0u;
    return 1;
}

/* 1 = send requestUI with the current URL now. ready = the controller runs, its first requestUI is out and no other command is in flight. */
static inline int dcc_urlwatch_step(struct dcc_urlwatch *w, uint32_t now, int ready)
{
    if (!w || !ready || !w->valid || !w->pending) return 0;
    if (w->tries >= DCC_MAPURL_MAX_TRIES) return 0;
    if (w->tries && now - w->last_try < DCC_MAPURL_RETRY_MS) return 0;
    return 1;
}

/* 1 = the forceKeyFrame after an accepted showUI is due (told once). */
static inline int dcc_urlwatch_key(struct dcc_urlwatch *w, uint32_t now, int ready)
{
    if (!w || !ready || !w->key_due || w->pending || (int32_t)(now - w->key_at) < 0) return 0;
    w->key_due = 0;
    ++w->keys;
    return 1;
}

static inline void dcc_urlwatch_sent(struct dcc_urlwatch *w, uint32_t now, int32_t result)
{
    if (!w) return;
    ++w->tries;
    w->last_try = now;
    if (result) { ++w->refused; w->status = (uint32_t)result; return; }
    ++w->sent;
    w->pending = 0;
    w->key_due = 1;
    w->key_at = now + DCC_MAPURL_KEY_MS;
}

static inline void dcc_urlwatch_done(struct dcc_urlwatch *w, int32_t status)
{
    if (!w) return;
    w->status = (uint32_t)status;
    if (status) { ++w->failed; w->key_due = 0; if (w->tries < DCC_MAPURL_MAX_TRIES) w->pending = 1; }
    else ++w->ok;
}

#endif
