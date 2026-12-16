#ifndef DCC_AVC_H
#define DCC_AVC_H

#include <stddef.h>
#include <stdint.h>

#define DCC_AVC_CONFIG_CAPACITY 4096u

struct dcc_avc {
    uint8_t length_bytes;
    size_t config_length;
    uint8_t config[DCC_AVC_CONFIG_CAPACITY];
};

void dcc_avc_init(struct dcc_avc *avc);
int dcc_avc_configure(struct dcc_avc *avc, const uint8_t *avcc, size_t length);
/* beta.23: 1 = a record whose SPS and PPS are complete but that has other bytes after them is accepted (the bytes are ignored); 0 = refused as before (default). Only the
 * second attempt at a refused configuration switches it on (alt111_ingress.c). */
void dcc_avc_loose(int on);

/* True when the avcC record that was just parsed would produce exactly the parameter sets and length size this one holds (the phone sends the
 * same configuration again with a key frame; that is not a new stream and must not restart the chain). */
int dcc_avc_same_config(const struct dcc_avc *a, const struct dcc_avc *b);

/* Size of one AVCC access unit as Annex B (the parameter sets in front of a key frame included) and whether it holds a key frame; 0 = the access
 * unit is malformed. Lets the caller tell "too large for the slot" from "garbage" before converting. */
size_t dcc_avc_annexb_size(const struct dcc_avc *avc, const uint8_t *input, size_t input_length, int *is_idr);

/* slice_type of the first slice of an AVCC access unit, reduced as the standard does (slice_type % 5): 0 = P, 1 = B, 2 = I, 3 = SP, 4 = SI.
 * -1 = no slice found or the header is not readable. Only the first bytes of the slice are looked at; nothing is modified. Used to count what the
 * phone really sends (B slices would need reordering, which the cluster's decoder may not do). */
int dcc_avc_first_slice_type(const struct dcc_avc *avc, const uint8_t *input, size_t input_length);

/* Converts one complete AVCC access unit. SPS/PPS from the avcC record are
 * prepended to IDR units so a consumer can join at every accepted key frame. */
size_t dcc_avc_to_annexb(const struct dcc_avc *avc, const uint8_t *input,
                         size_t input_length, uint8_t *output,
                         size_t output_capacity, int *is_idr);

#endif
