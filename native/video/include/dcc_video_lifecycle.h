#ifndef DCC_VIDEO_LIFECYCLE_H
#define DCC_VIDEO_LIFECYCLE_H

#include <stdint.h>

enum dcc_video_state {
    DCC_VIDEO_INACTIVE = 0,
    DCC_VIDEO_WAIT_IDR = 1,
    DCC_VIDEO_ACTIVE = 2
};

struct dcc_video_lifecycle {
    enum dcc_video_state state;
    uint64_t last_frame_ms;
    uint32_t stale_after_ms;
};

void dcc_video_lifecycle_init(struct dcc_video_lifecycle *life,
                              uint32_t stale_after_ms);
void dcc_video_lifecycle_config(struct dcc_video_lifecycle *life);
int dcc_video_lifecycle_frame(struct dcc_video_lifecycle *life,
                              int is_idr, uint64_t now_ms);
int dcc_video_lifecycle_poll(struct dcc_video_lifecycle *life, uint64_t now_ms);
void dcc_video_lifecycle_stop(struct dcc_video_lifecycle *life);
/* beta.25: a sign of life that is not a picture (a keepalive packet of the phone: the map has not changed): a running stream is not stale because it stands still.
 * Moves the time of the last frame to now_ms; no effect unless the stream is ACTIVE, and the chain (key frame, state) is never touched. */
void dcc_video_lifecycle_alive(struct dcc_video_lifecycle *life, uint64_t now_ms);
/* Continuity was lost on this side (an access unit was dropped): dependent frames are refused until the next key frame. No effect while inactive. */
void dcc_video_lifecycle_lost(struct dcc_video_lifecycle *life);

#endif
