#ifndef DCC_PLAYKEY_H
#define DCC_PLAYKEY_H

#include <stdint.h>

/* AID2 build: play and pause for the phone from the buttons of the radio.
 *
 * The CarPlay program of the radio offers the phone one button device whose reports are two bytes {bits, dial}: bit 0 next track, bit 1 previous track, bit 2 select,
 * bit 3 fast forward, bit 4 rewind, bits 5-7 unused filler. Play and pause are not in it, and the program answers those keys of the radio with an empty report, so
 * the phone never hears them. Here the three filler bits get the usages Play, Pause and Play/Pause (HID consumer page B0, B1, CD). The descriptor keeps its length
 * and the meaning of all other bits. It is changed only when it is byte for byte the one of P0879D.
 *
 * The HMI part (PlayKey.java) writes the key into a RAM file, always 11 bytes: eight digits (a count that goes up by one per key), a blank, one letter (p play,
 * s pause, t play/pause), a line feed. The controller thread sends one report with the bit and, a moment later, the empty one.
 * This header is the pure part. The first look of a session only takes the count over. */
#define DCC_PLAYKEY_FILE "/dev/shmem/mst2-eu-playkey"
#define DCC_PLAYKEY_SWITCH "/dev/shmem/mst2-eu-feat-playkey"      /* "0" as first character: the descriptor stays as the radio made it, nothing is sent */
#define DCC_PLAYKEY_PRESS_ACTION 11
#define DCC_PLAYKEY_RELEASE_ACTION 12
#define DCC_PLAYKEY_FILE_BYTES 11u
#define DCC_PLAYKEY_HOLD_MS 80u
#define DCC_PLAYKEY_WAIT_MS 3000u            /* a key that could not be sent for so long is dropped */
#define DCC_PLAYKEY_RELEASE_TRIES 5u
#define DCC_PLAYKEY_DESCRIPTOR_BYTES 63u
#define DCC_PLAYKEY_PATCH_AT 30u
#define DCC_PLAYKEY_PATCH_BYTES 18u

static const uint8_t dcc_playkey_stock[DCC_PLAYKEY_DESCRIPTOR_BYTES] = {
    0x05,0x0c,0x09,0x01,0xa1,0x01,0x05,0x0c,0x0a,0xb5,0x00,0x0a,0xb6,0x00,0x75,0x01,0x95,0x02,0x81,0x02,
    0x05,0x09,0x09,0x01,0x75,0x01,0x95,0x01,0x81,0x02,
    0x05,0x0c,0x09,0xb3,0x09,0xb4,0x75,0x01,0x95,0x02,0x81,0x02,0x75,0x01,0x95,0x03,0x81,0x03,        /* two bits, three filler bits */
    0x05,0x01,0x09,0x38,0x15,0x81,0x25,0x7f,0x75,0x08,0x95,0x01,0x81,0x06,0xc0
};
static const uint8_t dcc_playkey_part[DCC_PLAYKEY_PATCH_BYTES] = {
    0x05,0x0c,0x09,0xb3,0x09,0xb4,0x09,0xb0,0x09,0xb1,0x09,0xcd,0x75,0x01,0x95,0x05,0x81,0x02         /* five bits */
};

/* 1: `from` is the stock descriptor and `to` (as long) holds the one with the three keys */
static inline int dcc_playkey_describe(const uint8_t *from, long bytes, uint8_t *to)
{
    unsigned i;
    if (!from || bytes != (long)DCC_PLAYKEY_DESCRIPTOR_BYTES) return 0;
    for (i = 0; i < DCC_PLAYKEY_DESCRIPTOR_BYTES; ++i) if (from[i] != dcc_playkey_stock[i]) return 0;
    for (i = 0; i < DCC_PLAYKEY_DESCRIPTOR_BYTES; ++i)
        to[i] = i >= DCC_PLAYKEY_PATCH_AT && i < DCC_PLAYKEY_PATCH_AT + DCC_PLAYKEY_PATCH_BYTES ? dcc_playkey_part[i - DCC_PLAYKEY_PATCH_AT] : from[i];
    return 1;
}

static inline uint32_t dcc_playkey_bit(char letter) { return letter == 'p' ? 0x20u : letter == 's' ? 0x40u : letter == 't' ? 0x80u : 0u; }

struct dcc_playkey {
    uint32_t valid, count;           /* the count already seen */
    uint32_t pending, pending_at;    /* the bit still to be pressed */
    uint32_t down, last, release_tries;
    uint32_t seen, sent, refused, ok, failed, status, given_up;
};

static inline int dcc_playkey_parse(const char *t, unsigned n, uint32_t *count, char *letter)
{
    uint32_t v = 0;
    unsigned i;
    if (n != DCC_PLAYKEY_FILE_BYTES || t[8] != ' ' || t[10] != '\n' || !dcc_playkey_bit(t[9])) return 0;
    for (i = 0; i < 8u; ++i) {
        if (t[i] < '0' || t[i] > '9') return 0;
        v = v * 10u + (uint32_t)(t[i] - '0');
    }
    *count = v; *letter = t[9];
    return 1;
}

static inline void dcc_playkey_begin(struct dcc_playkey *k) { k->valid = 0; k->pending = 0; k->down = 0; k->last = 0; k->release_tries = 0; }

/* count 0 = no file yet */
static inline void dcc_playkey_observe(struct dcc_playkey *k, uint32_t now, uint32_t count, char letter)
{
    if (!k->valid || count < k->count) { k->valid = 1; k->count = count; return; }
    if (count == k->count) return;
    k->count = count;
    ++k->seen;
    if (k->pending) ++k->given_up;          /* only the newest key counts */
    k->pending = dcc_playkey_bit(letter);
    k->pending_at = now;
}

/* -1 = nothing to send now, else the first byte of the report (0 = all keys up). known: the phone was offered the changed descriptor in this session. */
static inline int dcc_playkey_step(struct dcc_playkey *k, uint32_t now, int ready, int known)
{
    if (k->down) return ready && now - k->last >= DCC_PLAYKEY_HOLD_MS ? 0 : -1;
    if (!k->pending) return -1;
    if (!known || now - k->pending_at >= DCC_PLAYKEY_WAIT_MS) { k->pending = 0; ++k->given_up; return -1; }
    return ready ? (int)k->pending : -1;
}

static inline void dcc_playkey_sent(struct dcc_playkey *k, uint32_t now, int report, int32_t result)
{
    k->last = now;
    if (result) { ++k->refused; k->status = (uint32_t)result; }
    if (report) {
        k->pending = 0;
        k->release_tries = 0;
        k->down = !result;
        if (!result) ++k->sent;
    } else if (!result || ++k->release_tries >= DCC_PLAYKEY_RELEASE_TRIES) {
        k->down = 0;
    }
}

static inline void dcc_playkey_done(struct dcc_playkey *k, int32_t status)
{
    k->status = (uint32_t)status;
    if (status) ++k->failed; else ++k->ok;
}

#endif
