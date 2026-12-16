#include "dcc_avc.h"
#include <string.h>

static const uint8_t start_code[4] = {0,0,0,1};

void dcc_avc_init(struct dcc_avc *avc)
{
    if (avc) memset(avc, 0, sizeof(*avc));
}

static int append_parameter(struct dcc_avc *avc, const uint8_t *data, size_t length)
{
    if (!length || avc->config_length + sizeof(start_code) + length > sizeof(avc->config))
        return -1;
    memcpy(avc->config + avc->config_length, start_code, sizeof(start_code));
    avc->config_length += sizeof(start_code);
    memcpy(avc->config + avc->config_length, data, length);
    avc->config_length += length;
    return 0;
}

static int loose_trailing;
void dcc_avc_loose(int on) { loose_trailing = on ? 1 : 0; }

int dcc_avc_configure(struct dcc_avc *avc, const uint8_t *data, size_t length)
{
    size_t offset = 6;
    unsigned count, i;
    struct dcc_avc next;
    if (!avc || !data || length < 7 || data[0] != 1) return -1;
    dcc_avc_init(&next);
    next.length_bytes = (uint8_t)((data[4] & 3u) + 1u);
    count = data[5] & 0x1fu;
    if (!count) return -1;
    for (i = 0; i < count; ++i) {
        size_t n;
        if (offset + 2u > length) return -1;
        n = ((size_t)data[offset] << 8) | data[offset + 1u]; offset += 2u;
        if (offset + n > length || append_parameter(&next, data + offset, n)) return -1;
        offset += n;
    }
    if (offset >= length) return -1;
    count = data[offset++];
    if (!count) return -1;
    for (i = 0; i < count; ++i) {
        size_t n;
        if (offset + 2u > length) return -1;
        n = ((size_t)data[offset] << 8) | data[offset + 1u]; offset += 2u;
        if (offset + n > length || append_parameter(&next, data + offset, n)) return -1;
        offset += n;
    }
    /* High profiles (100, 110, 122, 144) may end with the four extension bytes chroma_format, bit depths and the SPS-extension count
     * (x264/ffmpeg write them; found with a real High 3.1 stream). Anything else after the PPS is refused as before. */
    if (offset != length && !loose_trailing) {
        int high = data[1] == 100 || data[1] == 110 || data[1] == 122 || data[1] == 144;
        /* beta.24: the iPhone's own avcC (measured in the car, Apple's encoder, High 3.1) ends with the four bytes 02 00 00 00 instead of the x264 form fd f8 f8 00: any four bytes
         * are accepted when the last one, the number of SPS extensions, is 0. Refusing them cut the video at every configuration (once per key frame). */
        if (!high || length - offset != 4u || data[offset + 3u] != 0u) return -1;
    }
    *avc = next;
    return 0;
}

static int inspect(const struct dcc_avc *avc, const uint8_t *input, size_t length,
                   size_t *converted, int *idr)
{
    size_t offset = 0, total = 0;
    int found_idr = 0;
    if (!avc || !avc->length_bytes || !input || !length) return -1;
    while (offset < length) {
        size_t n = 0;
        unsigned i;
        if (offset + avc->length_bytes > length) return -1;
        for (i = 0; i < avc->length_bytes; ++i) n = (n << 8) | input[offset++];
        if (!n || offset + n > length || total > (size_t)-1 - sizeof(start_code) - n) return -1;
        if ((input[offset] & 0x1fu) == 5u) found_idr = 1;
        total += sizeof(start_code) + n;
        offset += n;
    }
    if (found_idr) {
        if (total > (size_t)-1 - avc->config_length) return -1;
        total += avc->config_length;
    }
    *converted = total;
    *idr = found_idr;
    return 0;
}

int dcc_avc_same_config(const struct dcc_avc *a, const struct dcc_avc *b)
{
    size_t i;
    if (!a || !b || !a->length_bytes || !b->length_bytes) return 0;
    if (a->length_bytes != b->length_bytes || a->config_length != b->config_length) return 0;
    for (i = 0; i < a->config_length; ++i) if (a->config[i] != b->config[i]) return 0;   /* no memcmp: the part keeps the short list of libc imports that was checked on the radio */
    return 1;
}

size_t dcc_avc_annexb_size(const struct dcc_avc *avc, const uint8_t *input, size_t input_length, int *is_idr)
{
    size_t needed = 0;
    int idr = 0;
    if (!is_idr || inspect(avc, input, input_length, &needed, &idr)) return 0;
    *is_idr = idr;
    return needed;
}

/* Exp-Golomb code number ue(v) at bit position *pos of b[0..bytes); -1 when it does not fit. k zeros, a 1 and k more bits give 2^k - 1 + those bits. */
static int read_ue(const uint8_t *b, unsigned bytes, unsigned *pos, uint32_t *value)
{
    unsigned zeros = 0, left, total = bytes * 8u;
    uint32_t v = 0;
    while (*pos < total && !((b[*pos >> 3] >> (7u - (*pos & 7u))) & 1u)) {
        ++*pos;
        if (++zeros > 16u) return -1;
    }
    if (*pos >= total) return -1;
    ++*pos;                                        /* the 1 that ends the zeros */
    if (*pos + zeros > total) return -1;
    for (left = zeros; left; --left) {
        v = (v << 1) | (uint32_t)((b[*pos >> 3] >> (7u - (*pos & 7u))) & 1u);
        ++*pos;
    }
    *value = ((1u << zeros) - 1u) + v;
    return 0;
}

int dcc_avc_first_slice_type(const struct dcc_avc *avc, const uint8_t *input, size_t input_length)
{
    size_t offset = 0;
    if (!avc || !avc->length_bytes || !input || !input_length) return -1;
    while (offset < input_length) {
        size_t n = 0;
        unsigned i;
        if (offset + avc->length_bytes > input_length) return -1;
        for (i = 0; i < avc->length_bytes; ++i) n = (n << 8) | input[offset++];
        if (!n || offset + n > input_length) return -1;
        if ((input[offset] & 0x1fu) == 1u || (input[offset] & 0x1fu) == 5u) {
            uint8_t rbsp[8];
            unsigned used = 0, pos = 0, zeros = 0;
            size_t k;
            uint32_t first_mb = 0, type = 0;
            for (k = 1; k < n && used < sizeof(rbsp); ++k) {       /* the first bytes after the NAL header, emulation prevention bytes removed */
                uint8_t c = input[offset + k];
                if (zeros >= 2u && c == 3u) { zeros = 0; continue; }
                zeros = c == 0u ? zeros + 1u : 0u;
                rbsp[used++] = c;
            }
            if (read_ue(rbsp, used, &pos, &first_mb) || read_ue(rbsp, used, &pos, &type) || type > 9u) return -1;
            return (int)(type % 5u);
        }
        offset += n;
    }
    return -1;
}

size_t dcc_avc_to_annexb(const struct dcc_avc *avc, const uint8_t *input,
                         size_t input_length, uint8_t *output,
                         size_t output_capacity, int *is_idr)
{
    size_t needed, in_offset = 0, out_offset = 0;
    int idr;
    if (!output || !is_idr || inspect(avc,input,input_length,&needed,&idr) ||
        needed > output_capacity) return 0;
    if (idr && avc->config_length) {
        memcpy(output, avc->config, avc->config_length);
        out_offset = avc->config_length;
    }
    while (in_offset < input_length) {
        size_t n = 0;
        unsigned i;
        for (i = 0; i < avc->length_bytes; ++i) n = (n << 8) | input[in_offset++];
        memcpy(output + out_offset, start_code, sizeof(start_code));
        out_offset += sizeof(start_code);
        memcpy(output + out_offset, input + in_offset, n);
        out_offset += n; in_offset += n;
    }
    *is_idr = idr;
    return out_offset;
}
