#ifndef DCC_SPS_H
#define DCC_SPS_H

#include <stddef.h>
#include <stdint.h>

/* beta.25: the picture size of an H.264 sequence parameter set (SPS), written from the public standard (ITU-T H.264 7.3.2.1.1 and 7.4.2.1.1): macroblocks of the
 * coded picture, frame_mbs_only, cropping. It only READS bytes that the caller already holds (the video part has the SPS of every key frame anyway) and has no
 * influence on any stream: the numbers go into the diagnosis counters sps_width / sps_height. No libc, no allocation, no division. */

struct dcc_sps_info {
    uint8_t profile_idc;
    uint8_t constraint_flags;
    uint8_t level_idc;
    uint8_t chroma_format_idc;   /* 1 (4:2:0) when the SPS does not say (profiles without the chroma fields) */
    uint8_t frame_mbs_only;      /* 1 = frames only, 0 = fields / macroblock pairs possible */
    uint32_t coded_width;        /* width of the macroblock grid in pixels (a multiple of 16), before cropping */
    uint32_t coded_height;       /* height of the macroblock grid in pixels (a multiple of 16, or 32 with frame_mbs_only = 0), before cropping */
    uint32_t width;              /* the picture the decoder shows: after the cropping rectangle */
    uint32_t height;
    uint8_t max_num_ref_frames;  /* the number of reference pictures the SPS announces (saturated at 255): diagnosis only */
    uint16_t crop[4];            /* the cropping rectangle as the SPS gives it: left, right, top, bottom, in crop units (see above), 0 without cropping */
};

/* nal = the bytes of ONE sequence parameter set NAL unit from its NAL header byte (nal_unit_type 7) up to the next start code or the end of the unit, with the
 * emulation prevention bytes (00 00 03) still in. At most the first DCC_SPS_MAX_BYTES bytes are used (everything up to the cropping fields has to fit in them:
 * a scaling matrix in the SPS may use a good part).
 * 0 = read, *out is filled; -1 = not an SPS, cut off before the cropping fields, a value the standard does not allow (or this reader does not carry), or a
 * picture that would have no size. *out is not written then. */
#define DCC_SPS_MAX_BYTES 256u
int dcc_sps_parse(const uint8_t *nal, size_t length, struct dcc_sps_info *out);

#endif
