/* mst2-eu-pkgtool: the small program of the SD package (from 0.5.0).
 *
 * Why it exists: the package carries no file of the radio any more. The changed files are made on the radio from the radio's own
 * files, with a recipe ("delta") that holds only our own bytes and the places where they go. The SystemManager of the radio checks
 * length and CRC32 of procman_core.cfg and runHMI.sh, so the result must be exact to the byte; the radio itself has no program to
 * compare or to hash files (no cmp, no sha256sum, no cksum in the start context of the card). This program does both.
 *
 *   mst2-eu-pkgtool sha   FILE            prints "<size> <sha256>"
 *   mst2-eu-pkgtool same  A B             exit 0 = identical
 *   mst2-eu-pkgtool apply DELTA IN OUT    makes OUT from IN; IN and OUT must have the SHA-256 the delta names
 *
 * apply never touches IN, writes OUT only after the result is right in memory, reads OUT back and removes it when it differs.
 * Exit: 0 ok, 1 files differ (same), 2 usage, 3 IN is not the file the delta was made for, 4 the delta is damaged,
 *       5 reading or writing failed, 6 the result is not the expected one.
 * Uses only open, read, write, close, fsync and unlink of the C library. */
#include <fcntl.h>
#include <unistd.h>

typedef unsigned char u8;
typedef unsigned int u32;

#define MAXFILE (1024u * 1024u)
#define MAGIC "MST2DELTA1\n"
#define MAGIC_LEN 11u

static u8 buf_in[MAXFILE], buf_out[MAXFILE], buf_delta[MAXFILE], buf_back[MAXFILE];

static u32 slen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static void say(const char *s) { u32 n = slen(s), done = 0; while (done < n) { int w = (int)write(1, s + done, n - done); if (w <= 0) return; done += (u32)w; } }
static int same_bytes(const u8 *a, const u8 *b, u32 n) { u32 i; u8 d = 0; for (i = 0; i < n; i++) d |= (u8)(a[i] ^ b[i]); return d == 0; }
static int str_is(const char *a, const char *b) { u32 i = 0; while (a[i] && a[i] == b[i]) i++; return a[i] == b[i]; }

/* SHA-256 (FIPS 180-4) */
static const u32 K[64] = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,
    0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,
    0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,
    0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u };
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
static void sha_block(u32 *h, const u8 *p)
{
    u32 w[64], a, b, c, d, e, f, g, hh, t1, t2; int i;
    for (i = 0; i < 16; i++) w[i] = ((u32)p[4 * i] << 24) | ((u32)p[4 * i + 1] << 16) | ((u32)p[4 * i + 2] << 8) | (u32)p[4 * i + 3];
    for (i = 16; i < 64; i++) w[i] = (ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10)) + w[i - 7] + (ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 16];
    a = h[0]; b = h[1]; c = h[2]; d = h[3]; e = h[4]; f = h[5]; g = h[6]; hh = h[7];
    for (i = 0; i < 64; i++) {
        t1 = hh + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}
static void sha_start(u32 *h)
{
    h[0] = 0x6a09e667u; h[1] = 0xbb67ae85u; h[2] = 0x3c6ef372u; h[3] = 0xa54ff53au; h[4] = 0x510e527fu; h[5] = 0x9b05688cu; h[6] = 0x1f83d9abu; h[7] = 0x5be0cd19u;
}
/* the last bytes (rest < 64) and the length of everything; n < 2^29, so the length in bits fits into 32 bits */
static void sha_end(u32 *h, const u8 *tail, u32 rest, u32 n, u8 *out)
{
    u8 last[128]; u32 i, pad;
    for (i = 0; i < rest; i++) last[i] = tail[i];
    last[rest] = 0x80; pad = rest < 56u ? 64u : 128u;
    for (i = rest + 1u; i < pad; i++) last[i] = 0;
    last[pad - 4] = (u8)(n >> 21); last[pad - 3] = (u8)(n >> 13); last[pad - 2] = (u8)(n >> 5); last[pad - 1] = (u8)(n << 3);
    sha_block(h, last); if (pad == 128u) sha_block(h, last + 64);
    for (i = 0; i < 8; i++) { out[4 * i] = (u8)(h[i] >> 24); out[4 * i + 1] = (u8)(h[i] >> 16); out[4 * i + 2] = (u8)(h[i] >> 8); out[4 * i + 3] = (u8)h[i]; }
}
static void sha256(const u8 *data, u32 n, u8 *out)
{
    u32 h[8], i, full = n / 64u;
    sha_start(h);
    for (i = 0; i < full; i++) sha_block(h, data + 64u * i);
    sha_end(h, data + 64u * full, n % 64u, n, out);
}

/* Files of any size (the libraries of the package are larger than MAXFILE) are read piece by piece. */
#define CHUNK 65536u
#define BIGGEST 0x1fffffffu
/* fills buf with up to CHUNK bytes; -1 = read error, otherwise the number read (less than CHUNK only at the end of the file) */
static int read_chunk(int fd, u8 *buf)
{
    u32 got = 0; int r;
    while (got < CHUNK) {
        r = (int)read(fd, buf + got, CHUNK - got);
        if (r < 0) return -1;
        if (r == 0) break;
        got += (u32)r;
    }
    return (int)got;
}
/* size and SHA-256 of a file; -1 = cannot read, -2 = too large */
static int sha_file(const char *path, u32 *n, u8 *out)
{
    u32 h[8], total = 0, i; int fd = open(path, O_RDONLY), r;
    if (fd < 0) return -1;
    sha_start(h);
    for (;;) {
        r = read_chunk(fd, buf_in);
        if (r < 0) { close(fd); return -1; }
        if (total > BIGGEST - (u32)r) { close(fd); return -2; }
        total += (u32)r;
        if ((u32)r < CHUNK) break;
        for (i = 0; i < CHUNK / 64u; i++) sha_block(h, buf_in + 64u * i);
    }
    close(fd);
    for (i = 0; i < (u32)r / 64u; i++) sha_block(h, buf_in + 64u * i);
    sha_end(h, buf_in + 64u * ((u32)r / 64u), (u32)r % 64u, total, out);
    *n = total; return 0;
}

/* whole file into a buffer; -1 = cannot read, -2 = larger than MAXFILE */
static int load(const char *path, u8 *buf, u32 *n)
{
    int fd = open(path, O_RDONLY), r; u32 got = 0;
    if (fd < 0) return -1;
    for (;;) {
        if (got == MAXFILE) { u8 one; r = (int)read(fd, &one, 1); close(fd); return r == 0 ? 0 : -2; }
        r = (int)read(fd, buf + got, MAXFILE - got);
        if (r < 0) { close(fd); return -1; }
        if (r == 0) break;
        got += (u32)r;
    }
    close(fd); *n = got; return 0;
}
static void say_num(u32 v) { char t[12]; int i = 11; t[11] = 0; do { t[--i] = (char)('0' + v % 10u); v /= 10u; } while (v); say(t + i); }
static void say_hex(const u8 *p, u32 n) { static const char H[] = "0123456789abcdef"; char t[3]; u32 i; t[2] = 0; for (i = 0; i < n; i++) { t[0] = H[p[i] >> 4]; t[1] = H[p[i] & 15]; say(t); } }
static u32 rd32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }

static int cmd_sha(const char *path)
{
    u32 n = 0; u8 d[32];
    if (sha_file(path, &n, d) != 0) { say("pkgtool: cannot read "); say(path); say("\n"); return 5; }
    say_num(n); say(" "); say_hex(d, 32); say("\n"); return 0;
}
static int cmd_same(const char *a, const char *b)
{
    int fa = open(a, O_RDONLY), fb = open(b, O_RDONLY), ra, rb, res = 0;
    if (fa < 0 || fb < 0) { if (fa >= 0) close(fa); if (fb >= 0) close(fb); return 5; }
    for (;;) {
        ra = read_chunk(fa, buf_in); rb = read_chunk(fb, buf_out);
        if (ra < 0 || rb < 0) { res = 5; break; }
        if (ra != rb || !same_bytes(buf_in, buf_out, (u32)ra)) { res = 1; break; }
        if ((u32)ra < CHUNK) break;
    }
    close(fa); close(fb); return res;
}
static int cmd_apply(const char *delta, const char *in, const char *out)
{
    u32 nd = 0, ni = 0, no = 0, nb = 0, pos, want_in, want_out, done = 0; u8 d[32]; int fd;
    if (load(delta, buf_delta, &nd) != 0) { say("pkgtool: cannot read the recipe\n"); return 5; }
    /* the recipe checks itself: its last 32 bytes are the SHA-256 of all bytes before */
    if (nd < MAGIC_LEN + 4u + 32u + 4u + 32u + 1u + 32u || !same_bytes(buf_delta, (const u8 *)MAGIC, MAGIC_LEN)) { say("pkgtool: not a recipe of this package\n"); return 4; }
    sha256(buf_delta, nd - 32u, d);
    if (!same_bytes(d, buf_delta + nd - 32u, 32)) { say("pkgtool: the recipe is damaged\n"); return 4; }
    nd -= 32u; pos = MAGIC_LEN;
    want_in = rd32(buf_delta + pos); pos += 4u;
    if (load(in, buf_in, &ni) != 0) { say("pkgtool: cannot read the file of the radio\n"); return 5; }
    sha256(buf_in, ni, d);
    if (ni != want_in || !same_bytes(d, buf_delta + pos, 32)) { say("pkgtool: the file of the radio is not the one this recipe was made for\n"); return 3; }
    pos += 32u; want_out = rd32(buf_delta + pos); pos += 4u;
    if (want_out > MAXFILE) return 4;
    {
        const u8 *out_sha = buf_delta + pos; int ended = 0;
        pos += 32u;
        while (pos < nd && !ended) {
            u8 op = buf_delta[pos++];
            if (op == 'E') { ended = 1; }
            else if (op == 'C') {
                u32 off, len, i;
                if (nd - pos < 8u) return 4;
                off = rd32(buf_delta + pos); len = rd32(buf_delta + pos + 4u); pos += 8u;
                if (off > ni || len > ni - off || len > want_out - no) return 4;
                for (i = 0; i < len; i++) buf_out[no + i] = buf_in[off + i];
                no += len;
            } else if (op == 'I') {
                u32 len, i;
                if (nd - pos < 4u) return 4;
                len = rd32(buf_delta + pos); pos += 4u;
                if (len > nd - pos || len > want_out - no) return 4;
                for (i = 0; i < len; i++) buf_out[no + i] = buf_delta[pos + i];
                pos += len; no += len;
            } else return 4;
        }
        if (!ended || pos != nd) return 4;
        sha256(buf_out, no, d);
        if (no != want_out || !same_bytes(d, out_sha, 32)) { say("pkgtool: the result is not the expected file\n"); return 6; }
    }
    fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { say("pkgtool: cannot write the result\n"); return 5; }
    while (done < no) { int w = (int)write(fd, buf_out + done, no - done); if (w <= 0) { close(fd); unlink(out); say("pkgtool: writing failed\n"); return 5; } done += (u32)w; }
    fsync(fd);
    if (close(fd) != 0) { unlink(out); return 5; }
    if (load(out, buf_back, &nb) != 0 || nb != no || !same_bytes(buf_back, buf_out, no)) { unlink(out); say("pkgtool: the written file differs, removed\n"); return 6; }
    say_num(no); say(" "); say_hex(d, 32); say("\n");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && str_is(argv[1], "sha")) return cmd_sha(argv[2]);
    if (argc == 4 && str_is(argv[1], "same")) return cmd_same(argv[2], argv[3]);
    if (argc == 5 && str_is(argv[1], "apply")) return cmd_apply(argv[2], argv[3], argv[4]);
    say("usage: mst2-eu-pkgtool sha FILE | same A B | apply DELTA IN OUT\n");
    return 2;
}
