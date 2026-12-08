/* Optional check against an independent reader (ffprobe/ffmpeg), not part of ctest: muxes a real H.264 Annex-B file (one access unit per frame,
 * 25 frames per second, no AUD) with the factory-like profile, paced by simulated time (one block every 13 ms, one frame every 40 ms), and
 * writes the transport stream. Usage: tsf_mux_tool in.h264 out.ts [fps]
 *   ffmpeg -f lavfi -i testsrc=size=1010x376:rate=25 -t 6 -c:v libx264 -profile:v baseline -x264-params aud=0:keyint=50 -bsf:v h264_mp4toannexb -f h264 in.h264
 *   ffprobe -show_streams -show_format out.ts ; ffmpeg -v error -i out.ts -f null - */
#include "dcc_tsf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct dcc_tsf tsf;

/* offset of the next start code (00 00 01 or 00 00 00 01) at or after from, or length */
static size_t next_start(const uint8_t *d, size_t n, size_t from)
{
    size_t i;
    for (i = from; i + 3 <= n; ++i) if (d[i] == 0 && d[i + 1] == 0 && (d[i + 2] == 1 || (d[i + 2] == 0 && i + 4 <= n && d[i + 3] == 1))) return i;
    return n;
}

int main(int argc, char **argv)
{
    FILE *in, *out;
    uint8_t *data;
    long size;
    size_t pos = 0, au_start = 0, au_len = 0;
    int have_au = 0, au_key = 0;
    unsigned fps = argc > 3 ? (unsigned)atoi(argv[3]) : 25u, frame = 0;
    uint32_t t_ms = 0, next_block = 0, next_frame = 0;
    struct dcc_tsf_cfg cfg;
    static uint8_t block[DCC_TSF_MAX_BLOCK_PACKETS * DCC_TSF_PACKET];
    static uint8_t au[400000];
    unsigned aus = 0;
    if (argc < 3) { fprintf(stderr, "usage: %s in.h264 out.ts [fps]\n", argv[0]); return 2; }
    in = fopen(argv[1], "rb"); out = fopen(argv[2], "wb");
    if (!in || !out) { perror("open"); return 2; }
    fseek(in, 0, SEEK_END); size = ftell(in); fseek(in, 0, SEEK_SET);
    data = malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, in) != (size_t)size) return 2;
    dcc_tsf_default_cfg(&cfg);
    cfg.avc_profile = 66; cfg.avc_compat = 0xc0; cfg.avc_level = 31;
    if (dcc_tsf_start(&tsf, &cfg)) return 2;
    /* split into access units: a new AU starts at a slice NAL whose first_mb is 0 (first byte after the NAL header has the top bit set) or at an SPS */
    while (pos < (size_t)size) {
        size_t start = next_start(data, (size_t)size, pos), sc, nal_at, end;
        if (start >= (size_t)size) break;
        sc = data[start + 2] == 1 ? 3u : 4u;
        nal_at = start + sc;
        end = next_start(data, (size_t)size, nal_at);
        {
            unsigned type = data[nal_at] & 0x1fu;
            int starts_au = type == 7 || ((type == 1 || type == 5) && (data[nal_at + 1] & 0x80u) && !(have_au && au_len && 0));
            if (type == 8) starts_au = 0;
            if (starts_au && have_au && !(type != 7 && au_key && 0)) {
                /* a new AU begins unless the previous NALs were only SPS/PPS of this very AU */
                int prev_only_params = 1;
                size_t q = au_start;
                while (q < au_start + au_len) {
                    size_t s2 = next_start(data, au_start + au_len, q), n2;
                    if (s2 >= au_start + au_len) break;
                    n2 = s2 + (data[s2 + 2] == 1 ? 3u : 4u);
                    if ((data[n2] & 0x1fu) != 7 && (data[n2] & 0x1fu) != 8) prev_only_params = 0;
                    q = n2 + 1;
                }
                if (!prev_only_params || type == 7) {
                    if (!prev_only_params) {
                        /* flush the finished AU at its arrival time */
                        while (t_ms < next_frame) {
                            if (t_ms >= next_block) { dcc_tsf_next_block(&tsf, block); fwrite(block, DCC_TSF_PACKET, cfg.block_packets, out); next_block += cfg.block_ms; }
                            ++t_ms;
                        }
                        memcpy(au, data + au_start, au_len);
                        if (dcc_tsf_push_au(&tsf, au, au_len, au_key) != 0) { fprintf(stderr, "queue full at AU %u\n", aus); dcc_tsf_flush(&tsf); }
                        ++aus; ++frame;
                        next_frame = (uint32_t)((uint64_t)frame * 1000u / fps);
                        have_au = 0; au_len = 0; au_key = 0;
                    }
                }
            }
            if (!have_au) { have_au = 1; au_start = start; au_len = 0; au_key = 0; }
            if (type == 5) au_key = 1;
            au_len = end - au_start;
        }
        pos = end;
    }
    if (have_au && au_len) {
        memcpy(au, data + au_start, au_len);
        if (dcc_tsf_push_au(&tsf, au, au_len, au_key) == 0) ++aus;
    }
    while (dcc_tsf_queued(&tsf)) { dcc_tsf_next_block(&tsf, block); fwrite(block, DCC_TSF_PACKET, cfg.block_packets, out); }
    fprintf(stderr, "access units: %u, blocks: %u, video packets: %u, null packets: %u, max queue: %u packets, overflows: %u\n",
            aus, tsf.stats.blocks, tsf.stats.video_packets, tsf.stats.null_packets, tsf.stats.max_queue, tsf.stats.overflows);
    fclose(out); free(data);
    return 0;
}
