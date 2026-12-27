/* Host test (no radio): play and pause for the phone (include/dcc_playkey.h). It proves the descriptor and what is sent when, not what the phone does with it. */
#include "../include/dcc_playkey.h"
extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static int failures;
#define CHECK(cond, text) do { if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

/* A small reader of HID descriptors: the usage of every input bit (0 = filler). Returns the number of bits, -1 when it is not well formed. */
static int bits_of(const uint8_t *d, unsigned n, uint32_t *usage)
{
    unsigned i = 0, page = 0, size = 0, count = 0, queued = 0, bits = 0, open = 0, b, c;
    uint32_t queue[16];
    while (i < n) {
        unsigned tag = d[i] & 0xfcu, len = d[i] & 3u, v = 0;
        if (len == 3u) len = 4u;
        if (i + 1u + len > n) return -1;
        for (b = 0; b < len; ++b) v |= (unsigned)d[i + 1u + b] << (8u * b);
        i += 1u + len;
        if (tag == 0x04u) page = v;
        else if (tag == 0x74u) size = v;
        else if (tag == 0x94u) count = v;
        else if (tag == 0x08u) { if (queued >= 16u) return -1; queue[queued++] = page << 16 | v; }
        else if (tag == 0xa0u) { ++open; queued = 0; }
        else if (tag == 0xc0u) { if (!open) return -1; --open; }
        else if (tag == 0x80u) {
            if (!(v & 1u) && queued != count) return -1;
            for (c = 0; c < count; ++c) for (b = 0; b < size; ++b) usage[bits++] = (v & 1u) ? 0u : queue[c];
            queued = 0;
        } else if (tag != 0x14u && tag != 0x24u) return -1;
    }
    return open ? -1 : (int)bits;
}

int main(void)
{
    static struct dcc_playkey k;
    static uint32_t before[64], after[64];
    uint8_t changed[DCC_PLAYKEY_DESCRIPTOR_BYTES], other[DCC_PLAYKEY_DESCRIPTOR_BYTES];
    uint32_t count = 0;
    char letter = 0;
    unsigned i;
    CHECK(dcc_playkey_describe(dcc_playkey_stock, 63, changed) == 1, "the stock descriptor is known");
    CHECK(bits_of(dcc_playkey_stock, 63, before) == 16 && bits_of(changed, 63, after) == 16, "both descriptors are well formed, two bytes per report");
    for (i = 0; i < 16u; ++i) CHECK(i >= 5u && i <= 7u ? !before[i] : before[i] && before[i] == after[i], "the other bits keep their meaning");
    CHECK(after[5] == 0xc00b0u && after[6] == 0xc00b1u && after[7] == 0xc00cdu, "bits 5, 6 and 7 are play, pause and play/pause");
    CHECK(before[0] == 0xc00b5u && before[1] == 0xc00b6u && before[2] == 0x90001u && before[3] == 0xc00b3u, "next, previous, select, fast forward");
    CHECK(!dcc_playkey_describe(changed, 63, other), "changed already: not a second time");
    CHECK(!dcc_playkey_describe(dcc_playkey_stock, 62, other) && !dcc_playkey_describe(0, 63, other), "another length or none: left alone");
    CHECK(dcc_playkey_parse("00000012 p\n", 11, &count, &letter) && count == 12 && letter == 'p', "the file");
    CHECK(!dcc_playkey_parse("00000012 x\n", 11, &count, &letter) && !dcc_playkey_parse("0000001 p\n", 10, &count, &letter) && !dcc_playkey_parse("0000001a p\n", 11, &count, &letter), "damaged: not used");
    dcc_playkey_begin(&k);
    dcc_playkey_observe(&k, 100, 5, 'p');
    CHECK(dcc_playkey_step(&k, 100, 1, 1) == -1, "a key from before the session is not sent");
    dcc_playkey_observe(&k, 1000, 6, 'p');
    CHECK(dcc_playkey_step(&k, 1000, 0, 1) == -1, "not ready: wait");
    CHECK(dcc_playkey_step(&k, 1100, 1, 1) == 0x20, "play is pressed");
    dcc_playkey_sent(&k, 1100, 0x20, 0);
    CHECK(dcc_playkey_step(&k, 1120, 1, 1) == -1 && dcc_playkey_step(&k, 1200, 0, 1) == -1 && dcc_playkey_step(&k, 1200, 1, 1) == 0, "and let go a moment later");
    dcc_playkey_sent(&k, 1200, 0, 0);
    CHECK(dcc_playkey_step(&k, 1300, 1, 1) == -1 && k.sent == 1, "once only");
    dcc_playkey_observe(&k, 2000, 7, 's');
    dcc_playkey_sent(&k, 2000, dcc_playkey_step(&k, 2000, 1, 1), 0);
    dcc_playkey_observe(&k, 2010, 8, 't');
    CHECK(dcc_playkey_step(&k, 2100, 1, 1) == 0, "the key that is down is let go before the next one");
    dcc_playkey_sent(&k, 2100, 0, 0);
    CHECK(dcc_playkey_step(&k, 2200, 1, 1) == 0x80, "then the next one");
    dcc_playkey_sent(&k, 2200, 0x80, 0);
    for (i = 0; i < 20u && k.down; ++i) if (!dcc_playkey_step(&k, 2300 + i * 100u, 1, 1)) dcc_playkey_sent(&k, 2300 + i * 100u, 0, -1);
    CHECK(!k.down && i == DCC_PLAYKEY_RELEASE_TRIES, "letting go is tried again, not for ever");
    dcc_playkey_observe(&k, 9000, 9, 'p');
    CHECK(dcc_playkey_step(&k, 9000, 1, 0) == -1 && !k.pending, "the phone does not know the keys: dropped");
    dcc_playkey_observe(&k, 9000, 10, 'p');
    CHECK(dcc_playkey_step(&k, 9000 + DCC_PLAYKEY_WAIT_MS, 1, 1) == -1 && !k.pending, "too late: dropped");
    dcc_playkey_observe(&k, 9500, 11, 'p');
    dcc_playkey_sent(&k, 9500, 0x20, -6728);
    CHECK(!k.down && !k.pending, "a refused key is not repeated");
    dcc_playkey_observe(&k, 9600, 0, 'p');
    CHECK(!k.pending && !k.count, "the HMI started again: count taken over");
    dcc_playkey_done(&k, 0); dcc_playkey_done(&k, 5);
    CHECK(k.ok == 1 && k.failed == 1 && k.status == 5, "completions");
    out(failures ? "PLAYKEY HOST TEST FAILED\n" : "PLAYKEY HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
