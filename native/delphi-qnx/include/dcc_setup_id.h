#ifndef DCC_SETUP_ID_H
#define DCC_SETUP_ID_H

#include <stdint.h>

/* What SETUP says about the second-display stream: the decision is pure so that the host test can go through every case.
 * The phone names the stream with a 64-bit number (streamConnectionID); it is the salt of the screen cipher and not a count, so it may well have the
 * top bit set: read as a signed number such an ID is negative and still a perfectly good ID. Only 0 (or no number at all) cannot be used: the cipher
 * derivation in alt111_ingress.c refuses it. Before beta.25 every ID <= 0 was refused with the text "the phone did not ask for stream 111", which hid
 * the difference between the two cases; now they are told apart:
 *   DCC_SETUP_ID_OK        the stream is there and its ID is usable (*id = the 64-bit value, the bits of the signed number as they came)
 *   DCC_SETUP_ID_NO_STREAM the request holds no stream 111: the phone did not ask for the second display
 *   DCC_SETUP_ID_BAD       stream 111 is there, but its streamConnectionID is missing, unreadable or 0 (counted: setup_alt_bad_id) */
#define DCC_SETUP_ID_OK 0
#define DCC_SETUP_ID_NO_STREAM 1
#define DCC_SETUP_ID_BAD 2

/* has_stream: the request holds stream 111 (0/1); read_failed: the number could not be read from it (non-zero = failed); value: the number as read. */
static inline int dcc_setup_id_judge(int has_stream, int read_failed, int64_t value, uint64_t *id)
{
    if (!has_stream) return DCC_SETUP_ID_NO_STREAM;
    if (read_failed || value == 0) return DCC_SETUP_ID_BAD;
    if (id) *id = (uint64_t)value;
    return DCC_SETUP_ID_OK;
}

#endif
