#include <string.h>
#include "dcc_nv12.h"

/* One plane, bilinear, 16.16 fixed point. The destination rectangle is (ox, oy, dw, dh) inside a plane of the given stride; the source is sw x sh.
 * pitch: 1 = plain plane, 2 = interleaved (the destination samples sit every second byte, starting at the pointer). */
static void scale_plane(uint8_t *dst, uint32_t dst_stride, uint32_t pitch, uint32_t ox, uint32_t oy, uint32_t dw, uint32_t dh,
                        const uint8_t *src, uint32_t src_stride, uint32_t sw, uint32_t sh)
{
    uint32_t x, y;
    uint32_t xs = dw > 1u ? (uint32_t)(((uint64_t)(sw - 1u) << 16) / (dw - 1u)) : 0u;
    uint32_t ys = dh > 1u ? (uint32_t)(((uint64_t)(sh - 1u) << 16) / (dh - 1u)) : 0u;
    for (y = 0; y < dh; ++y) {
        uint32_t fy = y * ys, y0 = fy >> 16, wy = (fy >> 8) & 0xffu, y1 = y0 + 1u < sh ? y0 + 1u : y0;
        const uint8_t *r0 = src + (size_t)y0 * src_stride, *r1 = src + (size_t)y1 * src_stride;
        uint8_t *d = dst + (size_t)(oy + y) * dst_stride + (size_t)ox * pitch;
        for (x = 0; x < dw; ++x) {
            uint32_t fx = x * xs, x0 = fx >> 16, wx = (fx >> 8) & 0xffu, x1 = x0 + 1u < sw ? x0 + 1u : x0;
            uint32_t top = r0[x0] * (256u - wx) + r0[x1] * wx;
            uint32_t bot = r1[x0] * (256u - wx) + r1[x1] * wx;
            d[(size_t)x * pitch] = (uint8_t)((top * (256u - wy) + bot * wy + 32768u) >> 16);
        }
    }
}

int dcc_nv12_fit(const struct dcc_nv12_target *dst, const struct dcc_i420_source *src)
{
    uint32_t y;
    uint8_t *uv;
    if (!dst || !src || !dst->data || !src->y || !src->u || !src->v) return -1;
    if (!dst->width || !dst->height || !src->width || !src->height) return -1;
    if ((dst->width | dst->height | src->width | src->height | dst->stride | dst->buffer_rows) & 1u) return -1;
    if (dst->height > dst->buffer_rows || dst->width > dst->stride) return -1;
    if (src->width > 4096u || src->height > 4096u) return -1;
    /* fill: the source is cropped (centred) to the proportions of the target, so the whole visible area is picture and no bars are left */
    {
        uint32_t cw = src->width, ch = src->height, cx, cy;
        if ((uint64_t)src->width * dst->height > (uint64_t)src->height * dst->width) cw = (uint32_t)(((uint64_t)src->height * dst->width / dst->height) & ~1u);
        else ch = (uint32_t)(((uint64_t)src->width * dst->height / dst->width) & ~1u);
        if (cw < 2u) cw = 2u;
        if (ch < 2u) ch = 2u;
        cx = ((src->width - cw) / 2u) & ~1u;
        cy = ((src->height - ch) / 2u) & ~1u;
        uv = dst->data + (size_t)dst->stride * dst->buffer_rows;
        if (cw == dst->width && ch == dst->height) {      /* the phone picture already has the size of the window: copied, nothing is computed */
            uint32_t x, half = cw / 2u;
            if (dst->stride != dst->width || dst->buffer_rows != dst->height) {
                for (y = 0; y < dst->buffer_rows; ++y) memset(dst->data + (size_t)y * dst->stride, 16, dst->stride);
                memset(uv, 128, (size_t)dst->stride * dst->buffer_rows / 2u);
            }
            for (y = 0; y < ch; ++y) memcpy(dst->data + (size_t)y * dst->stride, src->y + (size_t)(cy + y) * src->y_stride + cx, cw);
            for (y = 0; y < ch / 2u; ++y) {
                const uint8_t *u = src->u + (size_t)(cy / 2u + y) * src->u_stride + cx / 2u, *v = src->v + (size_t)(cy / 2u + y) * src->v_stride + cx / 2u;
                uint8_t *d = uv + (size_t)y * dst->stride;
                for (x = 0; x < half; ++x) { d[0] = u[x]; d[1] = v[x]; d += 2; }
            }
            return 0;
        }
        /* the padding (below the visible rows and right of them) stays black */
        for (y = 0; y < dst->buffer_rows; ++y) memset(dst->data + (size_t)y * dst->stride, 16, dst->stride);
        memset(uv, 128, (size_t)dst->stride * dst->buffer_rows / 2u);
        scale_plane(dst->data, dst->stride, 1u, 0u, 0u, dst->width, dst->height, src->y + (size_t)cy * src->y_stride + cx, src->y_stride, cw, ch);
        scale_plane(uv, dst->stride, 2u, 0u, 0u, dst->width / 2u, dst->height / 2u, src->u + (size_t)(cy / 2u) * src->u_stride + cx / 2u, src->u_stride, cw / 2u, ch / 2u);
        scale_plane(uv + 1, dst->stride, 2u, 0u, 0u, dst->width / 2u, dst->height / 2u, src->v + (size_t)(cy / 2u) * src->v_stride + cx / 2u, src->v_stride, cw / 2u, ch / 2u);
    }
    return 0;
}
