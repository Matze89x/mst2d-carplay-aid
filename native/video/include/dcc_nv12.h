#ifndef DCC_NV12_H
#define DCC_NV12_H

#include <stddef.h>
#include <stdint.h>

/* The phone picture (planar YUV 4:2:0, any size) placed into the factory encoder's input buffer (NV12: a luma plane, then one plane of interleaved
 * U/V). The picture is cropped (centred) to the target\'s proportions and fills the whole visible area (no bars); the padding is limited-range black Y=16 U=V=128; it is scaled bilinearly.
 * Nothing is written outside dst[0 .. dst_stride * buffer_rows * 3 / 2). All sizes must be even; returns 0 or -1 for sizes it cannot handle. */
struct dcc_nv12_target {
    uint8_t *data;
    uint32_t stride;        /* bytes per row of both planes */
    uint32_t buffer_rows;   /* rows of the luma plane in the buffer (the chroma plane follows it) */
    uint32_t width;         /* visible target width */
    uint32_t height;        /* visible target height (<= buffer_rows) */
};

struct dcc_i420_source {
    const uint8_t *y, *u, *v;
    uint32_t y_stride, u_stride, v_stride;
    uint32_t width, height;
    uint32_t full;          /* 1 = full range (0..255, as an iPhone sends it), 0 = limited range (16..235) */
};

int dcc_nv12_fit(const struct dcc_nv12_target *dst, const struct dcc_i420_source *src);

/* beta.50, for the measurement with the debug file only: the mean brightness (luma, 0..255) of a picture, from every 16th point of every 16th row
 * (about 1500 points of 800 x 480). A light map lies far above 128, a dark one far below. 0 for an empty picture. */
static inline uint32_t dcc_nv12_mean(const uint8_t *luma, uint32_t stride, uint32_t width, uint32_t height)
{
    uint32_t x, y, sum = 0, count = 0;
    for (y = 8u; y < height; y += 16u)
        for (x = 8u; x < width; x += 16u) { sum += luma[(size_t)y * stride + x]; ++count; }
    return count ? (sum + count / 2u) / count : 0u;
}

/* Bytes the buffer needs for the given geometry. */
static inline size_t dcc_nv12_bytes(uint32_t stride, uint32_t rows) { return (size_t)stride * rows + (size_t)stride * rows / 2u; }

#endif
