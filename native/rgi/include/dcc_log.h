#ifndef DCC_LOG_H
#define DCC_LOG_H
#include "dcc_rgi.h"

typedef void (*DccLogCallback)(void *context,const DccMessage *message);
/* Two phrases of the decoded stock log that tell where a session stands (see the README of this module for the evidence):
 *   LOCATION   "[FFFB] LocationInformation"  the radio sent its first position to the phone (decoded text, direction radio -> phone)
 *   LINK_START "[1D00] StartIdentification"  the phone asks the radio to identify itself: the first message of every iAP2 link */
typedef enum { DCC_LOG_MARK_LOCATION=1, DCC_LOG_MARK_LINK_START=2 } DccLogMark;
typedef void (*DccLogMarkCallback)(void *context,DccLogMark mark);
typedef struct {
    uint8_t frame[DCC_MAX_FRAME];
    size_t used;
    unsigned marker;
    int high_nibble;
    int capturing;
    unsigned location_match,link_match;   /* progress of the two phrases above */
    unsigned other_52;                    /* CTRL captures of a 0x52xx message that were refused or are not 0x5200..0x5204; the owner may reset it */
} DccLogReader;

void dcc_log_init(DccLogReader *reader);
/* Consume arbitrary splits of the stock mm-ipod diagnostic stream. Only bytes
 * inside CTRL[...] are decoded. A callback borrows reader storage until the
 * next feed call. Malformed captures reset atomically and report an error. */
DccResult dcc_log_feed(DccLogReader *reader,const char *text,size_t bytes,
    DccLogCallback callback,void *context,size_t *messages);
/* The same, and it also reports the two phrases above, in stream order between the message callbacks (mark may be NULL). The phrases
 * are found in any split of the stream; a phrase is reported once per occurrence. */
DccResult dcc_log_feed_marked(DccLogReader *reader,const char *text,size_t bytes,
    DccLogCallback callback,DccLogMarkCallback mark,void *context,size_t *messages);

#endif
