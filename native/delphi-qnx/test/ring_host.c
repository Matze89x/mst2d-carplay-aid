/* Rechnertest (mit der normalen C-Bibliothek, zwei Threads) fuer include/dcc_ring.h: Anlegen und Anhaengen mit jeder Ablehnung, Fuellen und
 * Leeren ueber die Umbruchstelle fuer viele Groessen, voll und leer, ein beschaedigter Kopf (jedes Wort einzeln, Block zwischen gesperrten
 * Seiten), Neustart von Schreiber oder Leser, Schliessen, Hoechststand, nur Zahlen fuers Journal, Dauerlauf mit zwei Threads.
 * Host test (hosted libc, two threads) for include/dcc_ring.h: init and attach with every refusal, fill and drain across the wrap point for
 * many sizes, full and empty, a damaged head (every word one at a time, the block between inaccessible pages), restart of writer or
 * reader, close, high-water mark, numbers only for the journal, a stress run with two threads. */
#include "dcc_ring.h"
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

static int checks, failures;
static void check(int ok, const char *text)
{
    ++checks;
    if (!ok) { ++failures; printf("FAIL: %s\n", text); }
}

static uint32_t rng_state = 20261231u;
static uint32_t rnd(void) { rng_state = rng_state * 1664525u + 1013904223u; return rng_state >> 8; }

/* Der Bytestrom: Byte Nummer n ist immer dasselbe, so kann der Leser ohne Kopie pruefen. / The byte stream: byte number n is always the same. */
static uint8_t stream_byte(uint32_t n) { n = n * 2654435761u + 12345u; return (uint8_t)(n >> 13 ^ n >> 24); }

/* ---- Block zwischen zwei gesperrten Seiten: ein Byte zu weit (lesend oder schreibend) ist hier ein Absturz, und der zaehlt als rot.
 * ---- the block between two inaccessible pages: one byte too far (read or write) is a crash here, and that counts as red. */
struct place { uint8_t *map; size_t map_bytes, area; uint8_t *block; uint32_t bytes; };
static size_t page;

static void on_crash(int sig)
{
    static const char text[] = "FAIL: ACCESS OUTSIDE THE BLOCK (signal)\n";
    (void)sig;
    if (write(1, text, sizeof(text) - 1) < 0) _exit(3);
    _exit(1);
}

static void place_make(struct place *p, uint32_t bytes, int at_end)
{
    p->bytes = bytes;
    p->area = ((size_t)bytes + page - 1) / page * page;
    p->map_bytes = p->area + 2 * page;
    p->map = mmap(0, p->map_bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p->map == MAP_FAILED) { perror("mmap"); exit(2); }
    memset(p->map, 0xA5, p->map_bytes);
    if (mprotect(p->map, page, PROT_NONE) || mprotect(p->map + page + p->area, page, PROT_NONE)) { perror("mprotect"); exit(2); }
    p->block = at_end ? p->map + page + p->area - bytes : p->map + page;
}
/* der Rest der Flaeche neben dem Block muss unberuehrt sein / the rest of the area beside the block must be untouched */
static int place_clean(const struct place *p)
{
    const uint8_t *a = p->map + page, *end = a + p->area;
    for (; a < end; ++a) if ((a < p->block || a >= p->block + p->bytes) && *a != 0xA5) return 0;
    return 1;
}
static void place_free(struct place *p) { munmap(p->map, p->map_bytes); }

static uint32_t *head_of(uint8_t *block) { return (uint32_t *)(void *)block; }

/* ---- 1. Anlegen und Anhaengen / init and attach ---- */
static void test_init_attach(void)
{
    static uint32_t store[(DCC_RING_HEAD_BYTES + 256u) / 4u + 2u];
    uint8_t *block = (uint8_t *)store;
    struct dcc_ring w, r;
    uint32_t *h = head_of(block), i;
    int clean = 1;

    check(dcc_ring_block_bytes(16) == 80 && dcc_ring_block_bytes(4096) == 4160 && dcc_ring_block_bytes(0x100000u) == 0x100040u, "block size = head + capacity");
    check(dcc_ring_block_bytes(0) == 0 && dcc_ring_block_bytes(8) == 0 && dcc_ring_block_bytes(100) == 0 && dcc_ring_block_bytes(0x200000u) == 0 &&
          dcc_ring_block_bytes(0x80000000u) == 0, "block size: no capacity that is too small, too big or not a power of two");
    check(dcc_ring_init(NULL, 320, 256) == DCC_RING_E_ARG, "init: no block");
    check(dcc_ring_init(block + 1, 320, 256) == DCC_RING_E_ARG && dcc_ring_init(block + 2, 320, 256) == DCC_RING_E_ARG, "init: a block that is not aligned to 4 is refused");
    check(dcc_ring_init(block, 319, 256) == DCC_RING_E_ARG && dcc_ring_init(block, 0, 256) == DCC_RING_E_ARG, "init: a block that is too small is refused");
    check(dcc_ring_init(block, 320, 100) == DCC_RING_E_ARG && dcc_ring_init(block, 320, 8) == DCC_RING_E_ARG && dcc_ring_init(block, 320, 0) == DCC_RING_E_ARG, "init: capacity must be a power of two from 16");
    memset(block, 0x5A, 320);
    check(dcc_ring_init(block, 320, 256) == DCC_RING_OK, "init: accepted");
    check(h[0] == DCC_RING_MAGIC && h[1] == DCC_RING_VERSION && h[2] == 256 && h[3] == ~256u, "init: magic, version, capacity and its complement");
    for (i = 4; i < 16; ++i) if (h[i]) clean = 0;
    for (i = 0; i < 256; ++i) if (block[64 + i]) clean = 0;
    check(clean, "init: every other head word is 0 and the data field is cleared (no payload of an earlier session stays)");
    check(sizeof(struct dcc_ring_stats) == 9 * sizeof(uint32_t) && DCC_RING_HEAD_BYTES == DCC_RING_HEAD_WORDS * 4u, "sizes of head and stats");

    check(dcc_ring_attach(NULL, block, 320, DCC_RING_WRITER, 0) == DCC_RING_E_ARG && dcc_ring_attach(&w, NULL, 320, DCC_RING_WRITER, 0) == DCC_RING_E_ARG, "attach: no handle, no block");
    check(dcc_ring_attach(&w, block, 320, 0, 0) == DCC_RING_E_ARG && dcc_ring_attach(&w, block, 320, 3, 0) == DCC_RING_E_ARG, "attach: a role that does not exist");
    check(dcc_ring_attach(&w, block + 2, 318, DCC_RING_WRITER, 0) == DCC_RING_E_ARG && dcc_ring_attach(&w, block, 63, DCC_RING_WRITER, 0) == DCC_RING_E_ARG, "attach: not aligned, shorter than a head");
    check(w.role == 0 && dcc_ring_write(&w, "x", 1) == 0 && dcc_ring_free(&w) == 0 && dcc_ring_used(&w) == 0 && dcc_ring_closed(&w) == 0 && dcc_ring_high(&w) == 0 &&
          dcc_ring_take_restart(&w) == 0, "a handle whose attach failed does nothing");
    dcc_ring_close(&w);
    check(dcc_ring_write(NULL, "x", 1) == 0 && dcc_ring_read(NULL, block, 1) == 0 && dcc_ring_free(NULL) == 0 && dcc_ring_used(NULL) == 0 && dcc_ring_faults(NULL) == 0, "no handle at all does nothing");
    check(dcc_ring_attach(&w, block, 319, DCC_RING_WRITER, 0) == DCC_RING_E_CAPACITY, "attach: the block is shorter than the head's capacity needs");
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 128) == DCC_RING_E_CAPACITY && dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 512) == DCC_RING_E_CAPACITY, "attach: another capacity than the one asked for");
    h[0] ^= 1u;
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 0) == DCC_RING_E_MAGIC && dcc_ring_attach(&r, block, 320, DCC_RING_READER, 0) == DCC_RING_E_MAGIC, "attach: wrong magic");
    h[0] ^= 1u; h[1] = 2u;
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 0) == DCC_RING_E_VERSION && dcc_ring_attach(&r, block, 320, DCC_RING_READER, 0) == DCC_RING_E_VERSION, "attach: wrong version");
    h[1] = DCC_RING_VERSION; h[2] = 128u;
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 0) == DCC_RING_E_CAPACITY, "attach: capacity without its complement");
    h[2] = 100u; h[3] = ~100u;
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 0) == DCC_RING_E_CAPACITY, "attach: capacity that is not a power of two");
    h[2] = 512u; h[3] = ~512u;
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 0) == DCC_RING_E_CAPACITY, "attach: capacity bigger than the block");
    h[2] = 256u; h[3] = ~256u;
    check(dcc_ring_attach(&w, block, 320, DCC_RING_WRITER, 256) == DCC_RING_OK && dcc_ring_attach(&r, block, 320, DCC_RING_READER, 0) == DCC_RING_OK, "attach: accepted with the asked capacity and with any");
    check(w.capacity == 256 && r.capacity == 256 && w.gen == 1 && r.gen == 1 && h[DCC_RING_W_WGEN] == 1 && h[DCC_RING_W_RGEN] == 1, "attach: capacity taken, both generations are 1");
    check(dcc_ring_read(&w, block, 1) == 0 && dcc_ring_write(&r, "x", 1) == 0 && dcc_ring_used(&w) == 0, "the writer cannot read, the reader cannot write");
}

/* ---- 2. Fuellen und Leeren ueber die Umbruchstelle / fill and drain across the wrap point ---- */
static void test_wrap(void)
{
    static const uint32_t caps[] = {16u, 64u, 256u, 4096u};
    static uint32_t store[(DCC_RING_HEAD_BYTES + 4096u) / 4u];
    static uint8_t in[4096u + 64u], out[4096u + 64u];
    uint8_t *block = (uint8_t *)store;
    unsigned c;
    for (c = 0; c < 4; ++c) {
        uint32_t cap = caps[c], size, bad_count = 0, bad_bytes = 0, bad_model = 0, wn = 0, rn = 0, i, op;
        struct dcc_ring w, r;
        uint32_t step = cap > 256u ? 97u : 1u;
        /* (a) feste Groesse 1 .. cap + 3, jede so oft, dass der Ring mehrmals umbricht; gelesen wird in zwei ungleichen Teilen
         * (a) a fixed size 1 .. cap + 3, each often enough for the ring to wrap several times; read in two unequal parts */
        for (size = 1; size <= cap + 3u; size += step) {
            uint32_t rounds = 3u * cap / size + 3u, k;
            (void)dcc_ring_init(block, sizeof(store), cap);
            (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, cap);
            (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, cap);
            (void)dcc_ring_take_restart(&w);
            wn = rn = 0;
            for (k = 0; k < rounds; ++k) {
                uint32_t want = size > cap ? cap : size, got, a, b;
                for (i = 0; i < size; ++i) in[i] = stream_byte(wn + i);
                got = dcc_ring_write(&w, in, size);
                if (got != want) ++bad_count;
                wn += got;
                if (dcc_ring_used(&r) != got || dcc_ring_free(&w) != cap - got) ++bad_model;
                a = dcc_ring_read(&r, out, got / 3u);
                b = dcc_ring_read(&r, out + a, size + 5u);
                if (a != got / 3u || a + b != got) ++bad_count;
                for (i = 0; i < a + b; ++i) if (out[i] != stream_byte(rn + i)) ++bad_bytes;
                rn += a + b;
                if (dcc_ring_used(&r) != 0 || dcc_ring_free(&w) != cap) ++bad_model;
            }
            if (w.faults || r.faults) ++bad_model;
        }
        check(!bad_count, "wrap, fixed sizes: every write and read moves exactly the expected number of bytes");
        check(!bad_bytes, "wrap, fixed sizes: the bytes come out as they went in");
        check(!bad_model, "wrap, fixed sizes: used and free follow, no fault recorded");
        /* (b) zufaellige Laengen 0 .. cap + 5 gegen ein Zaehlermodell, der Ring bleibt dabei verschieden voll
         * (b) random lengths 0 .. cap + 5 against a counter model, the ring stays filled to varying degrees */
        (void)dcc_ring_init(block, sizeof(store), cap);
        (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, cap);
        (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, cap);
        (void)dcc_ring_take_restart(&w);
        bad_count = bad_bytes = bad_model = 0; wn = rn = 0;
        for (op = 0; op < 30000u; ++op) {
            uint32_t len = rnd() % (cap + 6u), fill = wn - rn, got, want;
            if (rnd() & 1u) {
                want = len > cap - fill ? cap - fill : len;
                for (i = 0; i < len; ++i) in[i] = stream_byte(wn + i);
                got = dcc_ring_write(&w, in, len);
                if (got != want) ++bad_count;
                wn += got;
            } else {
                want = len > fill ? fill : len;
                got = dcc_ring_read(&r, out, len);
                if (got != want) ++bad_count;
                for (i = 0; i < got; ++i) if (out[i] != stream_byte(rn + i)) ++bad_bytes;
                rn += got;
            }
            fill = wn - rn;
            if (dcc_ring_used(&r) != fill || dcc_ring_used(&w) != fill || dcc_ring_free(&w) != cap - fill || dcc_ring_free(&r) != cap - fill) ++bad_model;
        }
        check(!bad_count && wn > 20u * cap, "wrap, random lengths: counts as the model says, many wraps");
        check(!bad_bytes, "wrap, random lengths: the bytes come out as they went in");
        check(!bad_model && !w.faults && !r.faults, "wrap, random lengths: used and free on both sides follow the model, no fault");
    }
}

/* ---- 3. voll und leer, Zaehlerueberlauf / full and empty, counter overflow ---- */
static void test_edges(void)
{
    static uint32_t store[(DCC_RING_HEAD_BYTES + 64u) / 4u];
    uint8_t *block = (uint8_t *)store, in[200], out[200];
    struct dcc_ring w, r;
    uint32_t i, bad = 0, wn, rn, k;
    for (i = 0; i < 200; ++i) in[i] = stream_byte(i);
    (void)dcc_ring_init(block, sizeof(store), 64);
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    (void)dcc_ring_take_restart(&w);
    check(dcc_ring_used(&r) == 0 && dcc_ring_free(&w) == 64 && dcc_ring_read(&r, out, 200) == 0, "empty: nothing to read, all free");
    check(dcc_ring_write(&w, in, 0) == 0 && dcc_ring_write(&w, NULL, 5) == 0 && dcc_ring_read(&r, NULL, 5) == 0 && dcc_ring_read(&r, out, 0) == 0 && dcc_ring_used(&r) == 0,
          "length 0 and no buffer move nothing");
    check(dcc_ring_write(&w, in, 64) == 64 && dcc_ring_free(&w) == 0 && dcc_ring_used(&r) == 64, "full: exactly the capacity fits (no byte is kept back)");
    check(dcc_ring_write(&w, in + 64, 1) == 0 && dcc_ring_write(&w, in + 64, 100) == 0 && dcc_ring_used(&r) == 64, "full: not one byte more, nothing is overwritten");
    check(dcc_ring_read(&r, out, 1) == 1 && out[0] == in[0] && dcc_ring_free(&w) == 1, "full: one byte read frees one byte");
    check(dcc_ring_write(&w, in + 64, 100) == 1 && dcc_ring_free(&w) == 0, "a write that is too long takes only what fits");
    memset(out, 0xEE, sizeof(out));
    check(dcc_ring_read(&r, out, 200) == 64 && !memcmp(out, in + 1, 64) && out[64] == 0xEE, "a read that asks for more gives what is there and not one byte beyond");
    check(dcc_ring_used(&r) == 0 && dcc_ring_free(&w) == 64 && dcc_ring_read(&r, out, 1) == 0, "empty again");
    check(dcc_ring_write(&w, in, 200) == 64 && dcc_ring_read(&r, out, 64) == 64 && !memcmp(out, in, 64), "a write longer than the whole ring takes the capacity");

    /* die Zaehler laufen ueber 2^32: Platz und Menge stimmen weiter / the counters run past 2^32: place and amount stay right */
    (void)dcc_ring_init(block, sizeof(store), 64);
    head_of(block)[DCC_RING_W_WRITE] = 0xFFFFFFD0u; head_of(block)[DCC_RING_W_READ] = 0xFFFFFFD0u;
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    (void)dcc_ring_take_restart(&w);
    wn = rn = 0;
    for (k = 0; k < 40; ++k) {
        uint32_t len = 1u + k * 7u % 64u, got, j;
        for (j = 0; j < len; ++j) in[j] = stream_byte(wn + j);
        got = dcc_ring_write(&w, in, len);
        if (got != len || dcc_ring_used(&r) != len) ++bad;
        wn += got;
        got = dcc_ring_read(&r, out, 200);
        if (got != len) ++bad;
        for (j = 0; j < got; ++j) if (out[j] != stream_byte(rn + j)) ++bad;
        rn += got;
    }
    check(!bad && w.index < 0x1000u && r.index == w.index && !w.faults && !r.faults, "counters past 2^32: bytes, used and free stay right");
    check(dcc_ring_write(&w, in, 64) == 64 && dcc_ring_write(&w, in, 1) == 0 && dcc_ring_read(&r, out, 200) == 64 && !memcmp(in, out, 64), "full and empty after the overflow");
}

/* ---- 4. beschaedigter Kopf / damaged head ---- */
static uint8_t big_in[4u * 256u + 64u], big_out[4u * 256u + 64u];

/* alles aufrufen, mit Puffern groesser als der Ring / call everything, with buffers bigger than the ring */
static void hammer(struct dcc_ring *w, struct dcc_ring *r, uint32_t cap)
{
    struct dcc_ring_stats s;
    unsigned round;
    for (round = 0; round < 4; ++round) {
        if (w) {
            (void)dcc_ring_write(w, big_in, 3u * cap + 7u); (void)dcc_ring_free(w); (void)dcc_ring_used(w); (void)dcc_ring_high(w); (void)dcc_ring_closed(w);
            dcc_ring_stats(w, &s);
        }
        if (r) {
            (void)dcc_ring_read(r, big_out, 3u * cap + 7u); (void)dcc_ring_free(r); (void)dcc_ring_used(r); (void)dcc_ring_high(r); (void)dcc_ring_closed(r);
            dcc_ring_stats(r, &s);
        }
        if (w) (void)dcc_ring_take_restart(w);
        if (r) (void)dcc_ring_take_restart(r);
    }
}

static uint32_t garbage(unsigned n, uint32_t cap)
{
    switch (n) {
    case 0: return 0u;
    case 1: return 1u;
    case 2: return 2u;
    case 3: return 0xFFFFFFFFu;
    case 4: return 0x80000000u;
    case 5: return 0x7FFFFFFFu;
    case 6: return cap;
    case 7: return cap + 1u;
    case 8: return cap - 1u;
    case 9: return 2u * cap;
    case 10: return cap / 2u;
    case 11: return ~cap;
    case 12: return 0xFFFFFFFFu - cap;
    case 13: return DCC_RING_MAGIC;
    default: return rnd() << 8 ^ rnd();
    }
}
#define GARBAGE_KINDS 40u

static void test_damage(void)
{
    static const uint32_t caps[] = {16u, 256u};
    unsigned c, end, word, g;
    uint32_t unreported = 0, unsafe = 0, not_healed = 0, attach_wrong = 0, attach_stuck = 0, static_used = 0, one_sided = 0, i;
    for (i = 0; i < sizeof(big_in); ++i) big_in[i] = stream_byte(i);
    for (c = 0; c < 2; ++c) for (end = 0; end < 2; ++end) {
        uint32_t cap = caps[c], bytes = DCC_RING_HEAD_BYTES + cap;
        struct place p;
        uint32_t *h;
        place_make(&p, bytes, (int)end);
        h = head_of(p.block);
        for (word = 0; word < DCC_RING_HEAD_WORDS; ++word) for (g = 0; g < GARBAGE_KINDS; ++g) {
            int is_static = word <= DCC_RING_W_CAP_NOT, reserved = (word >= 9u && word <= 11u) || word == 15u;
            struct dcc_ring w, r, w2, r2;
            uint32_t value = garbage(g, cap), restarts_before;
            uint8_t probe[5] = {1, 2, 3, 4, 5}, back[5] = {0, 0, 0, 0, 0};
            int rc_w, rc_r;

            /* (a) beide Seiten haengen, dann ein Wort kaputt / both sides attached, then one word damaged */
            (void)dcc_ring_init(p.block, bytes, cap);
            (void)dcc_ring_attach(&w, p.block, bytes, DCC_RING_WRITER, cap);
            (void)dcc_ring_attach(&r, p.block, bytes, DCC_RING_READER, cap);
            (void)dcc_ring_take_restart(&w);
            (void)dcc_ring_write(&w, big_in, cap / 2u + 3u);
            (void)dcc_ring_read(&r, big_out, 5u);
            if (h[word] == value) continue;
            restarts_before = w.restarts + r.restarts;
            h[word] = value;
            hammer(&w, &r, cap);
            if (!place_clean(&p)) ++unsafe;
            if (!reserved && !(w.faults | r.faults) && w.restarts + r.restarts == restarts_before) ++unreported;
            if (is_static) {
                /* Kennung, Version, Kapazitaet gehoeren keinem: nichts wird mehr bewegt / magic, version, capacity belong to no one: nothing moves any more */
                if (dcc_ring_write(&w, probe, 5) || dcc_ring_read(&r, back, 5) || dcc_ring_free(&w) || dcc_ring_used(&r)) ++static_used;
            } else if (!reserved) {
                /* eigene Worte werden zurueckgeschrieben, danach laeuft der Strom wieder / own words are written back, then the stream runs again */
                (void)dcc_ring_read(&r, big_out, 3u * cap);
                if (dcc_ring_write(&w, probe, 5) != 5 || dcc_ring_read(&r, back, 5) != 5 || memcmp(probe, back, 5)) { if (!not_healed) printf("not healed: word %u value %08x wf %x rf %x\n", word, value, w.faults, r.faults); ++not_healed; }
            }

            /* (b) das Wort ist schon kaputt, wenn sich beide (neu) anhaengen / the word is already damaged when both attach (again) */
            (void)dcc_ring_init(p.block, bytes, cap);
            (void)dcc_ring_attach(&w, p.block, bytes, DCC_RING_WRITER, cap);
            (void)dcc_ring_attach(&r, p.block, bytes, DCC_RING_READER, cap);
            (void)dcc_ring_take_restart(&w);
            (void)dcc_ring_write(&w, big_in, cap / 2u + 3u);
            h[word] = value;
            rc_w = dcc_ring_attach(&w2, p.block, bytes, DCC_RING_WRITER, cap);
            rc_r = dcc_ring_attach(&r2, p.block, bytes, DCC_RING_READER, cap);
            if (is_static) {
                int want = word == DCC_RING_W_MAGIC ? DCC_RING_E_MAGIC : word == DCC_RING_W_VERSION ? DCC_RING_E_VERSION : DCC_RING_E_CAPACITY;
                if (rc_w != want || rc_r != want) ++attach_wrong;
            } else if (rc_w != DCC_RING_OK || rc_r != DCC_RING_OK) ++attach_wrong;
            hammer(&w2, &r2, cap);
            if (!place_clean(&p)) ++unsafe;
            if (!is_static) {
                back[0] = 0;
                (void)dcc_ring_read(&r2, big_out, 3u * cap);
                if (dcc_ring_write(&w2, probe, 5) != 5 || dcc_ring_read(&r2, back, 5) != 5 || memcmp(probe, back, 5)) ++attach_stuck;
            }

            /* (c) nur eine Seite haengt (die andere ist abgestuerzt) / only one side attached (the other one has crashed) */
            (void)dcc_ring_init(p.block, bytes, cap);
            (void)dcc_ring_attach(&w, p.block, bytes, DCC_RING_WRITER, cap);
            (void)dcc_ring_write(&w, big_in, cap - 1u);
            h[word] = value;
            hammer(&w, NULL, cap);
            if (!place_clean(&p) || dcc_ring_used(&w) > cap || dcc_ring_free(&w) > cap || dcc_ring_high(&w) > cap) ++one_sided;
            (void)dcc_ring_init(p.block, bytes, cap);
            (void)dcc_ring_attach(&r, p.block, bytes, DCC_RING_READER, cap);
            h[word] = value;
            hammer(NULL, &r, cap);
            if (!place_clean(&p) || dcc_ring_used(&r) > cap || dcc_ring_free(&r) > cap || dcc_ring_high(&r) > cap) ++one_sided;
        }
        place_free(&p);
    }
    check(!unsafe, "damaged head: nothing beside the block is touched (and no crash at the inaccessible pages)");
    check(!unreported, "damaged head: every damaged word is reported (a fault bit, or a restart for a generation)");
    check(!static_used, "damaged magic, version or capacity: nothing is written or read any more");
    check(!not_healed, "damaged index, generation, closed, base or high-water word: written back by its owner, the stream runs again");
    check(!attach_wrong, "attach to a damaged head: magic, version and capacity are refused with their own code, the rest is accepted");
    check(!attach_stuck, "attach to a damaged head: after a fresh attach of both sides the stream runs");
    check(!one_sided, "damaged head with only one side attached: safe, and no amount above the capacity is ever reported");

    /* die einzelnen Bits / the single bits */
    {
        static uint32_t store[(DCC_RING_HEAD_BYTES + 64u) / 4u];
        uint8_t *block = (uint8_t *)store;
        uint32_t *h = head_of(block);
        struct dcc_ring w, r;
        struct dcc_ring_stats s;
        (void)dcc_ring_init(block, sizeof(store), 64);
        (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
        (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
        (void)dcc_ring_take_restart(&w);
        (void)dcc_ring_write(&w, big_in, 10);
        check(dcc_ring_faults(&w) == 0 && dcc_ring_faults(&r) == 0 && w.fault_count == 0, "no fault on a sound ring");
        h[DCC_RING_W_READ] = 0x12345678u;
        check(dcc_ring_write(&w, big_in, 4) == 0 && dcc_ring_faults(&w) == DCC_RING_F_PEER_INDEX && dcc_ring_free(&w) == 0, "writer: an impossible read index is a fault, nothing is written");
        check(dcc_ring_read(&r, big_out, 4) == 4 && dcc_ring_faults(&r) == DCC_RING_F_OWN_INDEX && h[DCC_RING_W_READ] == 4 && !memcmp(big_out, big_in, 4),
              "reader: its own index word is put back from the private copy, the bytes are the right ones");
        h[DCC_RING_W_WRITE] = 0xDEADBEEFu;
        check(dcc_ring_read(&r, big_out, 4) == 0 && (dcc_ring_faults(&r) & DCC_RING_F_PEER_INDEX) && dcc_ring_used(&r) == 0, "reader: an impossible write index is a fault, nothing is read");
        check(h[DCC_RING_W_READ] == 0xDEADBEEFu && dcc_ring_take_restart(&r) == 1, "reader: after an impossible fill it starts empty at the write index and reports the gap like a restart");
        check(dcc_ring_write(&w, big_in + 10, 2) == 0 && (dcc_ring_faults(&w) & DCC_RING_F_OWN_INDEX) && h[DCC_RING_W_WRITE] == 10, "writer: its own index word is put back (nothing written while the fill is impossible)");
        check(dcc_ring_used(&r) == 0 && h[DCC_RING_W_READ] == 10 && dcc_ring_take_restart(&r) == 1 && dcc_ring_write(&w, big_in + 10, 2) == 2 && dcc_ring_read(&r, big_out, 9) == 2 &&
              !memcmp(big_out, big_in + 10, 2), "the reader follows the repaired write index, then the stream runs again");
        h[DCC_RING_W_HIGH] = 9999u;
        check(dcc_ring_high(&r) == 64 && (dcc_ring_faults(&r) & DCC_RING_F_HIGH), "reader: a high-water mark above the capacity is a fault and limited to the capacity");
        check(dcc_ring_high(&w) == 10 && (dcc_ring_faults(&w) & DCC_RING_F_HIGH) && h[DCC_RING_W_HIGH] == 10, "writer: the high-water word is put back");
        h[DCC_RING_W_WCLOSED] = 7u; h[DCC_RING_W_RCLOSED] = 7u;
        check(dcc_ring_closed(&r) == 0 && (dcc_ring_faults(&r) & DCC_RING_F_PEER_CLOSED) && (dcc_ring_faults(&r) & DCC_RING_F_OWN_CLOSED), "a closed word that is neither 0 nor 1 is a fault and counts as open");
        check(dcc_ring_closed(&w) == 0 && (dcc_ring_faults(&w) & DCC_RING_F_OWN_CLOSED) && h[DCC_RING_W_WCLOSED] == 0 && h[DCC_RING_W_RCLOSED] == 0, "both closed words are put back");
        h[DCC_RING_W_WBASE] = 5u; h[DCC_RING_W_WGEN] = 77u; h[DCC_RING_W_RGEN] = 78u;
        (void)dcc_ring_used(&w); (void)dcc_ring_used(&r);
        check((dcc_ring_faults(&w) & DCC_RING_F_BASE) && (dcc_ring_faults(&w) & DCC_RING_F_OWN_GEN) && (dcc_ring_faults(&r) & DCC_RING_F_OWN_GEN) &&
              h[DCC_RING_W_WBASE] == 0 && h[DCC_RING_W_WGEN] == 1 && h[DCC_RING_W_RGEN] == 1, "base and generation words are put back by their owners");
        h[DCC_RING_W_MAGIC] = 0u;
        (void)dcc_ring_used(&w);
        h[DCC_RING_W_MAGIC] = DCC_RING_MAGIC; h[DCC_RING_W_VERSION] = 9u;
        (void)dcc_ring_used(&w);
        h[DCC_RING_W_VERSION] = DCC_RING_VERSION; h[DCC_RING_W_CAPACITY] = 32u;
        (void)dcc_ring_used(&w);
        h[DCC_RING_W_CAPACITY] = 64u; h[DCC_RING_W_CAP_NOT] = 0u;
        (void)dcc_ring_used(&r);
        h[DCC_RING_W_CAP_NOT] = ~64u;
        check((dcc_ring_faults(&w) & (DCC_RING_F_MAGIC | DCC_RING_F_VERSION | DCC_RING_F_CAPACITY)) == (DCC_RING_F_MAGIC | DCC_RING_F_VERSION | DCC_RING_F_CAPACITY) &&
              (dcc_ring_faults(&r) & DCC_RING_F_CAPACITY), "magic, version and capacity each have their own fault bit");
        dcc_ring_stats(&w, &s);
        check(s.faults == dcc_ring_faults(&w) && s.fault_count == w.fault_count && s.fault_count >= 8u, "the faults stay recorded and are counted (stats)");
    }
}

/* ---- 5. Neustart / restart ---- */
static void test_restart(void)
{
    static uint32_t store[(DCC_RING_HEAD_BYTES + 64u) / 4u];
    uint8_t *block = (uint8_t *)store, out[80];
    uint32_t *h = head_of(block);
    struct dcc_ring w, w2, w3, r, r2;
    struct dcc_ring_stats s;

    (void)dcc_ring_init(block, sizeof(store), 64);
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    check(dcc_ring_take_restart(&w) == 0 && dcc_ring_write(&w, "ab", 2) == 2, "a writer alone has nothing to report and may write");
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    check(dcc_ring_take_restart(&r) == 0 && dcc_ring_used(&r) == 0 && dcc_ring_read(&r, out, 80) == 0, "a reader that attaches drops what lay there and has nothing to report (the writer was there before)");
    check(dcc_ring_write(&w, "cd", 2) == 0 && dcc_ring_free(&w) == 0, "writer: nothing is accepted while the reader's (first) attach is not taken");
    check(dcc_ring_take_restart(&w) == 1 && dcc_ring_take_restart(&w) == 0 && dcc_ring_free(&w) == 64, "writer: the attach of the reader is reported exactly once");
    check(dcc_ring_write(&w, "old-old-ol", 10) == 10 && dcc_ring_read(&r, out, 3) == 3 && !memcmp(out, "old", 3), "data flows after that");

    /* der Schreiber startet neu: 7 alte Bytes liegen noch / the writer restarts: 7 old bytes still lie there */
    check(dcc_ring_attach(&w2, block, sizeof(store), DCC_RING_WRITER, 0) == DCC_RING_OK && w2.gen == 2 && h[DCC_RING_W_WGEN] == 2 && w2.index == 12 && w2.base == 12,
          "a writer that attaches again raises the generation and goes on at the old counter");
    check(dcc_ring_take_restart(&w2) == 0 && dcc_ring_write(&w2, "NEW12", 5) == 5, "the new writer writes at once (the reader did not change)");
    check(dcc_ring_read(&r, out, 80) == 0 && dcc_ring_used(&r) == 0, "reader: the call that sees the new writer delivers nothing");
    check(h[DCC_RING_W_READ] == 12, "reader: the stale bytes before the new generation are dropped");
    check(dcc_ring_read(&r, out, 80) == 0, "reader: still nothing until the restart is taken");
    check(dcc_ring_take_restart(&r) == 1 && dcc_ring_take_restart(&r) == 0, "reader: the restart of the writer is reported exactly once");
    check(dcc_ring_used(&r) == 5 && dcc_ring_read(&r, out, 80) == 5 && !memcmp(out, "NEW12", 5), "reader: then exactly the bytes of the new writer, none of the old one");
    dcc_ring_stats(&r, &s);
    check(s.peer_gen == 2 && s.own_gen == 1 && s.restarts == 1 && s.faults == 0, "stats: generations and restart count");

    /* zweimal neu, bevor der Leser schaut / twice new before the reader looks */
    (void)dcc_ring_write(&w2, "AAAA", 4);
    (void)dcc_ring_attach(&w3, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_write(&w3, "BB", 2);
    (void)dcc_ring_attach(&w2, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_write(&w2, "CCC", 3);
    check(dcc_ring_take_restart(&r) == 1 && dcc_ring_take_restart(&r) == 0 && dcc_ring_read(&r, out, 80) == 3 && !memcmp(out, "CCC", 3) && r.peer_gen == 4,
          "two writer restarts between two looks: one report, only the bytes of the last writer");
    /* neuer Schreiber, der noch nichts geschrieben hat / a new writer that has written nothing yet */
    (void)dcc_ring_write(&w2, "tail", 4);
    (void)dcc_ring_attach(&w3, block, sizeof(store), DCC_RING_WRITER, 0);
    check(dcc_ring_used(&r) == 0 && dcc_ring_take_restart(&r) == 1 && dcc_ring_used(&r) == 0 && dcc_ring_read(&r, out, 80) == 0, "a new writer that wrote nothing yet: the old bytes are gone, the ring is empty");
    check(dcc_ring_faults(&r) == 0 && dcc_ring_faults(&w3) == 0, "restarts are no faults");

    /* der Leser startet neu / the reader restarts */
    check(dcc_ring_write(&w3, "half a mess", 11) == 11, "writer fills");
    check(dcc_ring_attach(&r2, block, sizeof(store), DCC_RING_READER, 0) == DCC_RING_OK && r2.gen == 2 && h[DCC_RING_W_RGEN] == 2, "a reader that attaches again raises its generation");
    check(dcc_ring_used(&r2) == 0 && dcc_ring_read(&r2, out, 80) == 0 && dcc_ring_take_restart(&r2) == 0, "the new reader gets none of the stale bytes");
    check(dcc_ring_write(&w3, "more", 4) == 0 && dcc_ring_take_restart(&w3) == 1 && dcc_ring_used(&w3) == 0, "writer: sees the new reader, writes nothing before taking it, the ring is empty");
    check(dcc_ring_write(&w3, "more", 4) == 4 && dcc_ring_read(&r2, out, 80) == 4 && !memcmp(out, "more", 4), "data flows to the new reader");
    dcc_ring_stats(&w3, &s);
    check(s.peer_gen == 2 && s.restarts == 1 && s.own_gen == 5, "stats of the writer: generation of the reader, restart count");

    /* nur fragen, ohne zu lesen oder zu schreiben / only ask, without reading or writing */
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    check(dcc_ring_take_restart(&w3) == 1, "the question alone notices a restart (no read or write needed)");
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    check(dcc_ring_take_restart(&r) == 1, "the same for the reader");

    /* Reihenfolge Leser zuerst / reader first */
    (void)dcc_ring_init(block, sizeof(store), 64);
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    check(dcc_ring_take_restart(&w) == 0 && dcc_ring_write(&w, "xy", 2) == 2 && dcc_ring_read(&r, out, 80) == 0 && dcc_ring_take_restart(&r) == 1 &&
          dcc_ring_read(&r, out, 80) == 2 && !memcmp(out, "xy", 2), "reader first, writer second: the reader reports the writer's attach and loses no byte of it");

    /* die Generation ueberspringt 0 / the generation skips 0 */
    (void)dcc_ring_init(block, sizeof(store), 64);
    h[DCC_RING_W_WGEN] = 0xFFFFFFFFu; h[DCC_RING_W_RGEN] = 0xFFFFFFFFu;
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    check(w.gen == 1 && r.gen == 1 && h[DCC_RING_W_WGEN] == 1 && h[DCC_RING_W_RGEN] == 1, "the generation never becomes 0 (0 means never attached)");
}

/* ---- 6. Schliessen, Hoechststand, nur Zahlen / close, high-water mark, numbers only ---- */
static void test_close_high_privacy(void)
{
    static uint32_t store[(DCC_RING_HEAD_BYTES + 64u) / 4u], store2[(DCC_RING_HEAD_BYTES + 64u) / 4u];
    uint8_t *block = (uint8_t *)store, out[80], in[80];
    uint32_t *h = head_of(block), i;
    struct dcc_ring w, r;
    struct dcc_ring_stats s;
    for (i = 0; i < 80; ++i) in[i] = stream_byte(i);

    (void)dcc_ring_init(block, sizeof(store), 64);
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    (void)dcc_ring_take_restart(&w);
    check(dcc_ring_closed(&w) == 0 && dcc_ring_closed(&r) == 0, "open on both sides");
    (void)dcc_ring_write(&w, in, 6);
    dcc_ring_close(&w);
    check(h[DCC_RING_W_WCLOSED] == 1 && dcc_ring_closed(&w) == DCC_RING_CLOSED_OWN && dcc_ring_closed(&r) == DCC_RING_CLOSED_PEER, "the writer closes: both sides say so");
    check(dcc_ring_write(&w, in, 3) == 0 && dcc_ring_free(&w) == 0, "a closed writer writes nothing");
    check(dcc_ring_used(&r) == 6 && dcc_ring_read(&r, out, 80) == 6 && !memcmp(out, in, 6) && dcc_ring_read(&r, out, 80) == 0, "the reader still gets the rest after the writer closed");
    dcc_ring_stats(&r, &s);
    check(s.closed == DCC_RING_CLOSED_PEER && w.faults == 0 && r.faults == 0, "stats say closed; closing is no fault");
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    check(h[DCC_RING_W_WCLOSED] == 0 && dcc_ring_take_restart(&r) == 1 && dcc_ring_closed(&r) == 0 && dcc_ring_write(&w, in, 3) == 3 && dcc_ring_read(&r, out, 80) == 3,
          "attaching again opens the writer's side");
    (void)dcc_ring_write(&w, in, 5);
    dcc_ring_close(&r);
    check(h[DCC_RING_W_RCLOSED] == 1 && dcc_ring_closed(&r) == DCC_RING_CLOSED_OWN && dcc_ring_closed(&w) == DCC_RING_CLOSED_PEER, "the reader closes: both sides say so");
    check(dcc_ring_read(&r, out, 80) == 0 && dcc_ring_used(&r) == 0, "a closed reader reads nothing");
    check(dcc_ring_write(&w, in, 3) == 0 && dcc_ring_free(&w) == 0, "nothing is written for a reader that closed");
    dcc_ring_close(&w);
    check(dcc_ring_closed(&w) == (DCC_RING_CLOSED_OWN | DCC_RING_CLOSED_PEER), "both closed");
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_take_restart(&r);
    check(dcc_ring_closed(&w) == 0 && dcc_ring_closed(&r) == 0 && dcc_ring_write(&w, in, 3) == 3 && dcc_ring_read(&r, out, 80) == 3, "attaching again opens both");

    /* Hoechststand / high-water mark */
    (void)dcc_ring_init(block, sizeof(store), 64);
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    (void)dcc_ring_attach(&r, block, sizeof(store), DCC_RING_READER, 0);
    (void)dcc_ring_take_restart(&w);
    check(dcc_ring_high(&w) == 0 && dcc_ring_high(&r) == 0, "high-water mark starts at 0");
    (void)dcc_ring_write(&w, in, 10);
    (void)dcc_ring_read(&r, out, 10);
    check(dcc_ring_high(&w) == 10 && dcc_ring_high(&r) == 10, "high-water mark 10 after 10 bytes, on both sides, and it stays after reading");
    (void)dcc_ring_write(&w, in, 4);
    check(dcc_ring_high(&w) == 10, "a smaller fill does not lower it");
    (void)dcc_ring_write(&w, in, 36);
    check(dcc_ring_high(&w) == 40 && dcc_ring_high(&r) == 40, "it follows the largest fill (4 + 36)");
    (void)dcc_ring_write(&w, in, 80);
    dcc_ring_stats(&r, &s);
    check(dcc_ring_high(&w) == 64 && s.high == 64 && s.used == 64 && s.capacity == 64, "a full ring: high-water mark = capacity, also in the stats");
    (void)dcc_ring_attach(&w, block, sizeof(store), DCC_RING_WRITER, 0);
    check(dcc_ring_high(&w) == 0 && h[DCC_RING_W_HIGH] == 0, "a new writer starts its own high-water mark");

    /* Nur Zahlen: zwei Laeufe mit gleichen Laengen und verschiedenem Inhalt geben dieselben Journalwerte.
     * Numbers only: two runs with equal lengths and different content give the same journal values. */
    {
        static const char secret[] = "AA:BB:CC:DD:EE:FF iPhone von Jemand WPA-Schluessel 0123456789";
        uint8_t *blocks[2];
        struct dcc_ring_stats sw[2], sr[2];
        unsigned run;
        blocks[0] = (uint8_t *)store; blocks[1] = (uint8_t *)store2;
        for (run = 0; run < 2; ++run) {
            uint8_t payload[60];
            memset(payload, 0, sizeof(payload));
            if (run == 0) memcpy(payload, secret, sizeof(payload));
            (void)dcc_ring_init(blocks[run], sizeof(store), 64);
            (void)dcc_ring_attach(&w, blocks[run], sizeof(store), DCC_RING_WRITER, 0);
            (void)dcc_ring_attach(&r, blocks[run], sizeof(store), DCC_RING_READER, 0);
            (void)dcc_ring_take_restart(&w);
            (void)dcc_ring_write(&w, payload, 60);
            (void)dcc_ring_read(&r, out, 17);
            (void)dcc_ring_write(&w, payload, 60);
            dcc_ring_stats(&w, &sw[run]);
            dcc_ring_stats(&r, &sr[run]);
        }
        check(!memcmp(&sw[0], &sw[1], sizeof(sw[0])) && !memcmp(&sr[0], &sr[1], sizeof(sr[0])), "privacy: what the journal can read does not depend on the bytes that went through");
        check(sw[0].used == 64 && sw[0].high == 64 && sr[0].used == 64 && sr[0].high == 64 && sw[0].capacity == 64 && sw[0].own_gen == 1 && sw[0].peer_gen == 1 && sw[0].restarts == 1 &&
              sw[0].faults == 0 && sw[0].fault_count == 0 && sw[0].closed == 0, "privacy: the stats are sizes, generations and counters, each with the expected value");
    }
    dcc_ring_stats(NULL, &s);
    check(s.capacity == 0 && s.used == 0 && s.faults == 0, "stats without a handle are all 0");
}

/* ---- 7. Dauerlauf: ein Schreiber-Thread, ein Leser-Thread / stress run: one writer thread, one reader thread ---- */
struct stress {
    struct dcc_ring *ring;
    uint32_t total, cap;
    uint32_t sum;
    volatile int *stop;
    int bad;
    time_t deadline;
};
static uint32_t sum_step(uint32_t sum, uint8_t byte) { return (sum ^ byte) * 16777619u; }
static int late(const struct stress *s)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec >= s->deadline;
}
static void *stress_writer(void *arg)
{
    struct stress *s = arg;
    uint8_t chunk[600];
    uint32_t done = 0, seed = 7u, idle = 0;
    while (done < s->total && !*s->stop) {
        uint32_t len, i, off = 0;
        seed = seed * 1664525u + 1013904223u;
        len = 1u + (seed >> 9) % (sizeof(chunk) - 1u);
        if (len > s->total - done) len = s->total - done;
        for (i = 0; i < len; ++i) chunk[i] = stream_byte(done + i);
        while (off < len && !*s->stop) {
            uint32_t got = dcc_ring_write(s->ring, chunk + off, len - off);
            if (got > len - off) { s->bad = 1; *s->stop = 1; break; }
            for (i = 0; i < got; ++i) s->sum = sum_step(s->sum, chunk[off + i]);
            off += got;
            if (!got) { sched_yield(); if ((++idle & 1023u) == 0 && late(s)) { s->bad = 2; *s->stop = 1; } }
        }
        done += off;
    }
    return NULL;
}
static void *stress_reader(void *arg)
{
    struct stress *s = arg;
    uint8_t chunk[700];
    uint32_t done = 0, seed = 99u, idle = 0;
    while (done < s->total && !*s->stop) {
        uint32_t len, got, i;
        seed = seed * 1664525u + 1013904223u;
        len = 1u + (seed >> 9) % (sizeof(chunk) - 1u);
        got = dcc_ring_read(s->ring, chunk, len);
        if (got > len || got > s->total - done) { s->bad = 1; *s->stop = 1; break; }
        for (i = 0; i < got; ++i) {
            if (chunk[i] != stream_byte(done + i)) { s->bad = 3; *s->stop = 1; }
            s->sum = sum_step(s->sum, chunk[i]);
        }
        done += got;
        if (!got) { sched_yield(); if ((++idle & 1023u) == 0 && late(s)) { s->bad = 2; *s->stop = 1; } }
    }
    return NULL;
}
static void test_stress(void)
{
    static const uint32_t caps[] = {64u, 4096u};
    unsigned c;
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (c = 0; c < 2; ++c) {
        uint32_t cap = caps[c], bytes = DCC_RING_HEAD_BYTES + cap;
        struct place p;
        struct dcc_ring w, r;
        struct stress sw, sr;
        volatile int stop = 0;
        pthread_t tw, tr;
        place_make(&p, bytes, 1);
        (void)dcc_ring_init(p.block, bytes, cap);
        (void)dcc_ring_attach(&w, p.block, bytes, DCC_RING_WRITER, cap);
        (void)dcc_ring_attach(&r, p.block, bytes, DCC_RING_READER, cap);
        (void)dcc_ring_take_restart(&w);
        memset(&sw, 0, sizeof(sw)); memset(&sr, 0, sizeof(sr));
        sw.ring = &w; sr.ring = &r;
        sw.total = sr.total = 4u * 1024u * 1024u;
        sw.cap = sr.cap = cap;
        sw.sum = sr.sum = 2166136261u;
        sw.stop = sr.stop = &stop;
        sw.deadline = sr.deadline = start.tv_sec + 15;
        if (pthread_create(&tw, NULL, stress_writer, &sw) || pthread_create(&tr, NULL, stress_reader, &sr)) { printf("pthread_create failed\n"); exit(2); }
        pthread_join(tw, NULL);
        pthread_join(tr, NULL);
        check(sw.bad != 2 && sr.bad != 2, "two threads: finished inside the time limit");
        check(!sw.bad && !sr.bad && !stop, "two threads: every byte arrived in order, no count beyond what was asked");
        check(sw.sum == sr.sum && w.index == 4u * 1024u * 1024u && r.index == w.index, "two threads: 4 MiB written and read, check sums equal");
        check(!w.faults && !r.faults && w.restarts == 1u && r.restarts == 0u && dcc_ring_used(&r) == 0 && dcc_ring_high(&w) <= cap && dcc_ring_high(&w) > 0 && place_clean(&p),
              "two threads: no fault, ring empty at the end, high-water mark within the capacity, nothing beside the block touched");
        place_free(&p);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    check(end.tv_sec - start.tv_sec < 20, "two threads: the whole stress run stays under 20 s");
}

int main(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_crash;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    page = (size_t)sysconf(_SC_PAGESIZE);
    test_init_attach();
    test_wrap();
    test_edges();
    test_damage();
    test_restart();
    test_close_high_privacy();
    test_stress();
    printf("ring host test: %d checks, %d failures: %s\n", checks, failures, failures ? "FAILED" : "ALL OK");
    return failures ? 1 : 0;
}
