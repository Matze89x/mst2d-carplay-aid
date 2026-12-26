/* H.264 decoding of the phone picture for the factory-encoder feed. Built with the QNX toolchain against the public headers of FFmpeg (LGPL, built as
 * a decoder only, see feed/build_decoder.sh); nothing of FFmpeg is copied into this repository. Only plain types cross the interface. */
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <libavcodec/avcodec.h>
#include <libavutil/log.h>
#include <libavutil/cpu.h>
#include "dcc_nv12.h"

static AVCodecContext *ctx;
static AVFrame *frame;
static AVPacket *packet;
static uint8_t *padded;
static size_t padded_cap;

static int want_neon, has_neon;

void dcc_dec_close(void);

/* Chosen before dcc_dec_open: 1 = the decoder may use the NEON routines (only in a build that has them, see feed/build_ffmpeg.sh), 0 = plain C.
 * The processor is not looked up on the radio; the caller knows it (Cortex-A9 with NEON). */
void dcc_dec_set_neon(int on) { want_neon = on ? 1 : 0; }
/* 1 = this build contains the NEON routines and they are in use */
int dcc_dec_neon(void) { return has_neon; }

/* After a fault inside the decoder: its memory is in an unknown state, so nothing is freed or touched; the next dcc_dec_open starts a new one. */
void dcc_dec_abandon(void) { ctx = NULL; frame = NULL; packet = NULL; padded = NULL; padded_cap = 0; has_neon = 0; }

/* The decoder never writes to a console: its messages would go through stdio, which the radio process may not have. */
static void quiet(void *a, int b, const char *c, va_list d) { (void)a; (void)b; (void)c; (void)d; }

int dcc_dec_open(void)
{
    const AVCodec *codec;
    if (ctx) return 0;
#if ARCH_ARM && HAVE_NEON
    av_force_cpu_flags(want_neon ? AV_CPU_FLAG_ARMV5TE | AV_CPU_FLAG_ARMV6 | AV_CPU_FLAG_ARMV6T2 | AV_CPU_FLAG_VFP | AV_CPU_FLAG_VFPV3 | AV_CPU_FLAG_NEON : 0);
    has_neon = want_neon;
#else
    av_force_cpu_flags(0);
    has_neon = 0;
#endif
    av_log_set_level(AV_LOG_QUIET);
    av_log_set_callback(quiet);
    codec = avcodec_find_decoder(AV_CODEC_ID_H264);
    if (!codec) return -1;
    ctx = avcodec_alloc_context3(codec);
    if (!ctx) return -2;
    ctx->flags |= AV_CODEC_FLAG_LOW_DELAY;
    ctx->thread_count = 1;
    ctx->err_recognition = 0;
    if (avcodec_open2(ctx, codec, NULL) < 0) { avcodec_free_context(&ctx); return -3; }
    frame = av_frame_alloc();
    packet = av_packet_alloc();
    if (!frame || !packet) { dcc_dec_close(); return -4; }
    return 0;
}

void dcc_dec_close(void)
{
    if (frame) av_frame_free(&frame);
    if (packet) av_packet_free(&packet);
    if (ctx) avcodec_free_context(&ctx);
    if (padded) { av_free(padded); padded = NULL; padded_cap = 0; }
}

/* Drops everything the decoder holds (after a gap in the phone's units). */
void dcc_dec_flush(void)
{
    if (ctx) avcodec_flush_buffers(ctx);
}

/* One access unit (Annex B) in; 1 = a picture came out (out points into the decoder and is valid until the next call), 0 = none yet, < 0 = error.
 * The data is copied once into a buffer with the padding the decoder reads past the end. */
int dcc_dec_decode(const uint8_t *au, size_t length, struct dcc_i420_source *out)
{
    int rc;
    if (!ctx || !au || !length || !out || length > (size_t)0x3fffffff) return -1;
    if (padded_cap < length + AV_INPUT_BUFFER_PADDING_SIZE) {
        uint8_t *bigger = av_realloc(padded, length + AV_INPUT_BUFFER_PADDING_SIZE);
        if (!bigger) return -2;
        padded = bigger;
        padded_cap = length + AV_INPUT_BUFFER_PADDING_SIZE;
    }
    memcpy(padded, au, length);
    memset(padded + length, 0, AV_INPUT_BUFFER_PADDING_SIZE);
    packet->data = padded;
    packet->size = (int)length;
    rc = avcodec_send_packet(ctx, packet);
    if (rc < 0) return -3;
    rc = avcodec_receive_frame(ctx, frame);
    if (rc == AVERROR(EAGAIN)) return 0;
    if (rc < 0) return -4;
    if (frame->format != AV_PIX_FMT_YUV420P && frame->format != AV_PIX_FMT_YUVJ420P) return -5;
    out->y = frame->data[0]; out->u = frame->data[1]; out->v = frame->data[2];
    out->y_stride = (uint32_t)frame->linesize[0]; out->u_stride = (uint32_t)frame->linesize[1]; out->v_stride = (uint32_t)frame->linesize[2];
    out->width = (uint32_t)frame->width; out->height = (uint32_t)frame->height;
    out->full = frame->format == AV_PIX_FMT_YUVJ420P || frame->color_range == AVCOL_RANGE_JPEG;
    return 1;
}
