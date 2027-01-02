/* Host test (hosted libc, no radio): the option files and the URL of the second display (include/dcc_mapurl.h), the change watch, and the offered
 * frame rate (include/dcc_alt111_ingress.h). It proves what URL is built for which files and when a changed URL is sent, not what a phone does with it. */
#include <stddef.h>
#include "../include/dcc_mapurl.h"
#include "../include/dcc_alt111_ingress.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)
#define TEXT(s) (s), (unsigned)(sizeof(s) - 1u)

static int same(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static const char *url(char cards, uint32_t eta, uint32_t speed, char layout)
{
    static char buffer[128];
    struct dcc_mapmode m;
    m.cards = cards; m.eta = eta; m.speed = speed; m.layout = layout;
    if (!dcc_mapurl_build(&m, buffer, sizeof(buffer))) return "";
    return buffer;
}

int main(void)
{
    struct dcc_mapmode m;
    struct dcc_urlwatch w;
    char small[40];
    unsigned i;

    /* ---- the URL ---- */
    dcc_mapurl_default(&m);
    CHECK(m.cards == 'c' && m.eta && !m.speed && m.layout == 't', "defaults: cards, ETA, no speed limit, top");
    CHECK(dcc_mapurl_parse_auto("auto\n", 5) && dcc_mapurl_parse_auto(" A", 2) && !dcc_mapurl_parse_auto("c\n", 2) && !dcc_mapurl_parse_auto("m", 1) && !dcc_mapurl_parse_auto("", 0) && !dcc_mapurl_parse_cards("auto", 4), "0.5.2.10: auto is its own word, no view by itself");
    CHECK(same(url('m', 0, 0, 't'), "maps:/car/instrumentcluster/map?showETA=no&maneuverLayout=topAligned&showSpeedLimit=no"), "map, nothing on: said to the phone in full");
    CHECK(same(url('m', 1, 0, 't'), "maps:/car/instrumentcluster/map?showETA=yes&maneuverLayout=topAligned&showSpeedLimit=no"), "map with ETA");
    CHECK(same(url('m', 1, 1, 't'), "maps:/car/instrumentcluster/map?showETA=yes&maneuverLayout=topAligned&showSpeedLimit=yes"), "map with ETA and speed limit");
    CHECK(same(url('m', 0, 1, 't'), "maps:/car/instrumentcluster/map?showETA=no&maneuverLayout=topAligned&showSpeedLimit=yes"), "map with the speed limit only");
    CHECK(same(url('m', 0, 1, 'l'), "maps:/car/instrumentcluster/map?showETA=no&maneuverLayout=leftAligned&showSpeedLimit=yes"), "the map with the layout left");
    CHECK(same(url('c', 0, 0, 't'), "maps:/car/instrumentcluster?showETA=no&maneuverLayout=topAligned&showSpeedLimit=no"), "cards: no /map, always the whole query");
    CHECK(same(url('c', 1, 1, 'l'), "maps:/car/instrumentcluster?showETA=yes&maneuverLayout=leftAligned&showSpeedLimit=yes"), "cards, left aligned");
    CHECK(same(url('c', 1, 0, 'r'), "maps:/car/instrumentcluster?showETA=yes&maneuverLayout=rightAligned&showSpeedLimit=no"), "cards, right aligned");
    CHECK(same(url('c', 0, 1, 'x'), "maps:/car/instrumentcluster?showETA=no&maneuverLayout=topAligned&showSpeedLimit=yes"), "an unknown layout is top");
    CHECK(same(url('?', 0, 0, 't'), "maps:/car/instrumentcluster/map?showETA=no&maneuverLayout=topAligned&showSpeedLimit=no"), "an unknown view is the map");
    CHECK(same(DCC_MAPURL_BASE, "maps:/car/instrumentcluster"), "the base");
    {   char big[128];
        unsigned n;
        m.cards = 'm'; m.eta = 1; m.speed = 1; m.layout = 'r';
        n = dcc_mapurl_build(&m, big, sizeof(big));
        CHECK(n == 90u && DCC_MAPURL_MIN_BUFFER > n, "the longest URL has 90 characters and fits the smallest buffer");
        CHECK(dcc_mapurl_build(&m, small, sizeof(small)) == 0 && small[0] == 0, "a buffer that is too small gets an empty string");
        CHECK(dcc_mapurl_build(&m, NULL, 100) == 0 && dcc_mapurl_build(&m, big, 0) == 0, "no buffer: nothing");
    }

    /* ---- reading the files ---- */
    CHECK(dcc_mapurl_parse_cards(TEXT("cards")) == 'c' && dcc_mapurl_parse_cards(TEXT("c\n")) == 'c' && dcc_mapurl_parse_cards(TEXT("Cards")) == 'c', "cards.mode: c, cards");
    CHECK(dcc_mapurl_parse_cards(TEXT("map")) == 'm' && dcc_mapurl_parse_cards(TEXT("m")) == 'm' && dcc_mapurl_parse_cards(TEXT("\nmap")) == 'm', "cards.mode: m, map");
    CHECK(dcc_mapurl_parse_cards(TEXT("x")) == 0 && dcc_mapurl_parse_cards("", 0) == 0 && dcc_mapurl_parse_cards(TEXT("  \n")) == 0, "cards.mode: not understood");
    CHECK(dcc_mapurl_parse_flag(TEXT("1")) == 1 && dcc_mapurl_parse_flag(TEXT("on")) == 1 && dcc_mapurl_parse_flag(TEXT("ON\n")) == 1 && dcc_mapurl_parse_flag(TEXT("yes")) == 1, "flag: on");
    CHECK(dcc_mapurl_parse_flag(TEXT("0")) == 0 && dcc_mapurl_parse_flag(TEXT("off")) == 0 && dcc_mapurl_parse_flag(TEXT("n")) == 0 && dcc_mapurl_parse_flag(TEXT("F")) == 0, "flag: off");
    CHECK(dcc_mapurl_parse_flag(TEXT("o")) == 0 && dcc_mapurl_parse_flag(TEXT("O")) == 0, "flag: the older file format 'o' is off");
    CHECK(dcc_mapurl_parse_flag(TEXT("?")) == -1 && dcc_mapurl_parse_flag("", 0) == -1 && dcc_mapurl_parse_flag(TEXT(" \n")) == -1, "flag: not understood");
    CHECK(dcc_mapurl_parse_layout(TEXT("top")) == 't' && dcc_mapurl_parse_layout(TEXT("left")) == 'l' && dcc_mapurl_parse_layout(TEXT("Right\n")) == 'r', "layout: top, left, right");
    CHECK(dcc_mapurl_parse_layout(TEXT("l")) == 'l' && dcc_mapurl_parse_layout(TEXT("r")) == 'r' && dcc_mapurl_parse_layout(TEXT("x")) == 0, "layout: the older single letters, and not understood");
    CHECK(dcc_mapurl_cluster_off(TEXT("off")) == 1 && dcc_mapurl_cluster_off(TEXT("off\n")) == 1 && dcc_mapurl_cluster_off(TEXT("OFF now")) == 1, "carplay.cluster: off");
    CHECK(dcc_mapurl_cluster_off(TEXT("on")) == 0 && dcc_mapurl_cluster_off(TEXT("of")) == 0 && dcc_mapurl_cluster_off("", 0) == 0 && dcc_mapurl_cluster_off(TEXT("0")) == 0, "carplay.cluster: anything else is not off");

    /* ---- the state word ---- */
    {   uint32_t seen[64], n = 0, j;
        char cards[2] = { 'm', 'c' }, layouts[3] = { 't', 'l', 'r' };
        unsigned a, e, s, l;
        for (a = 0; a < 2; ++a) for (e = 0; e < 2; ++e) for (s = 0; s < 2; ++s) for (l = 0; l < 3; ++l) {
            struct dcc_mapmode x;
            x.cards = cards[a]; x.eta = e; x.speed = s; x.layout = layouts[l];
            seen[n++] = dcc_mapurl_word(&x);
        }
        for (i = 0; i < n; ++i) for (j = i + 1u; j < n; ++j) CHECK(seen[i] != seen[j], "every combination has its own state word");
    }

    /* ---- the watch ---- */
    dcc_urlwatch_init(&w);
    CHECK(!dcc_urlwatch_change(&w, 5, 1) && !dcc_urlwatch_step(&w, 100, 1), "nothing before a URL was offered");
    {   /* 0.5.1.5: the second request of a connection */
        struct dcc_urlwatch a;
        dcc_urlwatch_init(&a);
        CHECK(!dcc_urlwatch_again(&a, 1000, 1) && !a.again, "second request: nothing before a URL was offered");
        dcc_urlwatch_applied(&a, 1);
        CHECK(!dcc_urlwatch_again(&a, 1000, 0) && !a.again, "second request: not armed before the first request went out");
        CHECK(!dcc_urlwatch_again(&a, 2000, 1) && a.again == 1 && !a.pending, "second request: armed when the first one is out");
        CHECK(!dcc_urlwatch_again(&a, 2000 + DCC_MAPURL_AGAIN_MS - 1, 1) && !dcc_urlwatch_step(&a, 2000 + DCC_MAPURL_AGAIN_MS - 1, 1), "second request: not before its time");
        CHECK(dcc_urlwatch_again(&a, 2000 + DCC_MAPURL_AGAIN_MS, 1) && a.pending && a.agains == 1 && dcc_urlwatch_step(&a, 2000 + DCC_MAPURL_AGAIN_MS, 1), "second request: due after its time, requestUI is sent");
        dcc_urlwatch_sent(&a, 2000 + DCC_MAPURL_AGAIN_MS, 0);
        CHECK(a.sent == 1 && !a.pending && a.key_due && !dcc_urlwatch_again(&a, 900000, 1) && !dcc_urlwatch_step(&a, 900000, 1) && a.agains == 1, "second request: once per connection, a key frame follows");
        dcc_urlwatch_applied(&a, 1);
        CHECK(!dcc_urlwatch_again(&a, 1000000, 1) && a.again == 1 && dcc_urlwatch_again(&a, 1000000 + DCC_MAPURL_AGAIN_MS, 1) && a.agains == 2, "second request: again in the next connection");
        dcc_urlwatch_applied(&a, 1);
        (void)dcc_urlwatch_again(&a, 5000, 1);
        CHECK(dcc_urlwatch_change(&a, 2, 1) && a.pending && dcc_urlwatch_again(&a, 5000 + DCC_MAPURL_AGAIN_MS, 1) && a.pending == 1 && a.changes == 1, "second request: a change that waits anyway is not doubled");
    }
    dcc_urlwatch_applied(&w, 1);
    CHECK(w.valid && w.applied == 1 && !w.pending, "a URL was offered");
    CHECK(!dcc_urlwatch_change(&w, 1, 1) && !dcc_urlwatch_step(&w, 100, 1), "the same word: no change, nothing to send");
    CHECK(dcc_urlwatch_change(&w, 3, 1) && w.changes == 1 && w.pending && w.applied == 3, "a changed word is seen");
    CHECK(!dcc_urlwatch_step(&w, 100, 0), "not ready: wait");
    CHECK(dcc_urlwatch_step(&w, 100, 1), "ready: send requestUI");
    dcc_urlwatch_sent(&w, 100, 0);
    CHECK(w.sent == 1 && !w.pending && !dcc_urlwatch_step(&w, 200, 1), "sent, done until the next change");
    dcc_urlwatch_done(&w, 0);
    CHECK(w.ok == 1 && !w.pending, "completion ok");
    CHECK(dcc_urlwatch_change(&w, 4, 1) && dcc_urlwatch_change(&w, 5, 1) && w.changes == 3 && w.pending, "two changes in a row: one send for the last word");
    /* the first requestUI of the session is not out yet: it carries the new URL, nothing extra to send */
    CHECK(dcc_urlwatch_change(&w, 6, 0) && !w.pending && !dcc_urlwatch_step(&w, 300, 1), "before the first requestUI: nothing extra");
    /* a refusal is tried again after the retry time, limited; a failed completion too */
    CHECK(dcc_urlwatch_change(&w, 7, 1), "change");
    dcc_urlwatch_sent(&w, 1000, -6728);
    CHECK(w.refused == 1 && w.pending && w.status == (uint32_t)-6728 && !dcc_urlwatch_step(&w, 1000 + DCC_MAPURL_RETRY_MS - 1u, 1), "refused: counted, not at once again");
    CHECK(dcc_urlwatch_step(&w, 1000 + DCC_MAPURL_RETRY_MS, 1), "tried again after the retry time");
    dcc_urlwatch_sent(&w, 4000, 0);
    dcc_urlwatch_done(&w, -6714);
    CHECK(w.failed == 1 && w.pending, "a failed completion: sent again");
    for (i = 0; i < 20; ++i) if (dcc_urlwatch_step(&w, 100000u + i * DCC_MAPURL_RETRY_MS, 1)) dcc_urlwatch_sent(&w, 100000u + i * DCC_MAPURL_RETRY_MS, -1);
    CHECK(w.tries == DCC_MAPURL_MAX_TRIES, "at most DCC_MAPURL_MAX_TRIES sends for one change");
    CHECK(dcc_urlwatch_change(&w, 8, 1) && w.tries == 0 && dcc_urlwatch_step(&w, 900000u, 1), "a new change starts again");
    dcc_urlwatch_applied(&w, 8);
    CHECK(!w.pending && w.valid, "a URL offered in /info clears what was pending");
    dcc_urlwatch_change(NULL, 1, 1); dcc_urlwatch_sent(NULL, 0, 0); dcc_urlwatch_done(NULL, 0); dcc_urlwatch_applied(NULL, 0); dcc_urlwatch_init(NULL);
    CHECK(!dcc_urlwatch_step(NULL, 0, 1), "NULL: nothing");
    /* AID2 build: showUI once for a change, and one key frame after it */
    dcc_urlwatch_init(&w); dcc_urlwatch_applied(&w, 1); dcc_urlwatch_change(&w, 2, 1);
    dcc_urlwatch_sent(&w, 100, 0);
    CHECK(!dcc_urlwatch_step(&w, 5000, 1), "sent once");
    CHECK(!dcc_urlwatch_key(&w, 100 + DCC_MAPURL_KEY_MS - 1u, 1) && !dcc_urlwatch_key(&w, 100 + DCC_MAPURL_KEY_MS, 0) && dcc_urlwatch_key(&w, 100 + DCC_MAPURL_KEY_MS, 1) &&
          !dcc_urlwatch_key(&w, 100 + DCC_MAPURL_KEY_MS, 1) && w.keys == 1, "one key frame a little later");
    dcc_urlwatch_change(&w, 3, 1); dcc_urlwatch_sent(&w, 1700, -1);
    CHECK(!w.key_due && w.pending, "refused: no key frame");
    dcc_urlwatch_sent(&w, 5700, 0); dcc_urlwatch_done(&w, -6714);
    CHECK(!w.key_due && w.pending && !dcc_urlwatch_key(&w, 9000, 1), "the phone said no: no key frame, tried again");
    dcc_urlwatch_done(&w, 0); dcc_urlwatch_sent(&w, 9000, 0); dcc_urlwatch_change(&w, 4, 1);
    CHECK(!w.key_due, "a new change: nothing left from the last one");
    { struct dcc_mapmode q = { 'm', 1, 0, 'l' }; dcc_mapurl_settle(&q); CHECK(!q.eta && q.layout == 't', "the map alone: no arrival time, no place"); q.cards = 'c'; q.eta = 1; q.layout = 'r'; dcc_mapurl_settle(&q); CHECK(q.eta && q.layout == 'r', "with cards: as chosen"); }
    CHECK(!dcc_urlwatch_key(NULL, 0, 1), "NULL: nothing again");

    /* ---- the instructions file: native for the map form, carplay for everything else (beta.25) ---- */
    CHECK(dcc_mapurl_is_map("maps:/car/instrumentcluster/map") && dcc_mapurl_is_map("maps:/car/instrumentcluster/map?showETA=yes&showSpeedLimit=no"), "the map form, with and without a query");
    CHECK(!dcc_mapurl_is_map("maps:/car/instrumentcluster") && !dcc_mapurl_is_map("maps:/car/instrumentcluster/instructioncard"), "the base alone and the card path are not the map form");
    CHECK(!dcc_mapurl_is_map("maps:/car/instrumentcluster?showETA=no&maneuverLayout=topAligned&showSpeedLimit=no") && !dcc_mapurl_is_map("maps:/car/instrumentcluster/mapx") && !dcc_mapurl_is_map("maps:/car/instrumentcluster/maps") && !dcc_mapurl_is_map("") && !dcc_mapurl_is_map(NULL), "cards with a query, a longer path, empty, NULL: not the map form");
    CHECK(same(dcc_mapurl_instructions_word("maps:/car/instrumentcluster/map"), "native\n") && same(dcc_mapurl_instructions_word("maps:/car/instrumentcluster"), "carplay\n"), "the words of the file");
    CHECK(same(dcc_mapurl_instructions_word(DCC_MAPURL_BASE "/map"), "native\n"), "no display offered: the arrows are published");
    CHECK(same(DCC_MAPURL_INSTRUCTIONS_FILE, "/dev/shmem/mst2-eu-instructions"), "the file name");
    {   static const struct { char cards; uint32_t eta, speed; const char *word; } k[] = {
            { 'm', 0, 0, "native\n" }, { 'm', 1, 0, "native\n" }, { 'm', 0, 1, "native\n" }, { 'm', 1, 1, "native\n" },
            { 'c', 0, 0, "carplay\n" }, { 'c', 1, 1, "carplay\n" } };
        unsigned n;
        for (n = 0; n < sizeof(k) / sizeof(k[0]); ++n) CHECK(same(dcc_mapurl_instructions_word(url(k[n].cards, k[n].eta, k[n].speed, 't')), k[n].word), "every URL the option files can build maps to the right word");
    }

    /* ---- the frame rate offered to the phone ---- */
    CHECK(dcc_alt111_offer_fps(1) == 1 && dcc_alt111_offer_fps(15) == 15 && dcc_alt111_offer_fps(19) == 19, "1..19 stays");
    CHECK(dcc_alt111_offer_fps(0) == 20 && dcc_alt111_offer_fps(20) == 20 && dcc_alt111_offer_fps(25) == 20 && dcc_alt111_offer_fps(30) == 20 && dcc_alt111_offer_fps(-3) == 20, "anything else is 20");
    CHECK(DCC_ALT111_FPS_DEFAULT == 20, "the default is 20");
    CHECK(dcc_alt111_ticks_per_picture(20) == 4500u && dcc_alt111_ticks_per_picture(30) == 3000u && dcc_alt111_ticks_per_picture(25) == 3600u && dcc_alt111_ticks_per_picture(1) == 90000u, "ticks of the 90 kHz clock per picture");
    CHECK(dcc_alt111_ticks_per_picture(121) == 743u && dcc_alt111_ticks_per_picture(0) == 0u && dcc_alt111_ticks_per_picture(122) == 0u, "the range 1..121, 90000 / 121 = 743");
    for (i = 1; i <= 121u; ++i) if (dcc_alt111_ticks_per_picture(i) != 90000u / i) { CHECK(0, "the shift-and-subtract division equals the real one for 1..121"); break; }
    CHECK(i == 122u, "the division was checked for every rate");

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "MAPURL HOST TEST FAILED\n" : "MAPURL HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
