#ifndef DCC_SILENCE_H
#define DCC_SILENCE_H

#include <stdint.h>

/* AID2 build: the phone's picture stands still. Is the map only standing (a car at a red light: the phone sends no picture then, only a sign of life about once a second), or is it
 * gone? The phone is asked: a key frame is always answered when the picture is alive. The idea and the steps are those of costyn33l's MST2-Delphi-CP-AA-Maps-Waze-on-VC (described
 * in its documents), the code is our own. Pure decisions with a clock from outside, for the controller thread of the second display:
 *   - no picture for DCC_SILENCE_FIRST_MS: ask for a key frame. Answered: all is well, the next question comes after twice the time, at most DCC_SILENCE_LONGEST_MS. A picture that
 *     comes by itself starts anew with the first time;
 *   - no answer within DCC_SILENCE_ANSWER_MS: ask again; the third question is showUI (the phone is asked to draw the map anew);
 *   - DCC_SILENCE_LOST questions without an answer: the map is lost. The file DCC_SILENCE_FILE tells the video part, which gives the cluster back to the factory map until the
 *     phone sends again; the questions go on every DCC_SILENCE_AGAIN_MS. Only when the phone has answered such a question before in this connection or shows no sign of life any
 *     more: a phone that never answers by habit must not cost a map that is only standing.
 * Nothing is asked before the first picture, while the caller is not ready (another command under way, the map switched off) and without a clock. */
#define DCC_SILENCE_FILE "/dev/shmem/mst2-eu-map.lost"
#define DCC_SILENCE_FIRST_MS 6000u
#define DCC_SILENCE_LONGEST_MS 60000u
#define DCC_SILENCE_ANSWER_MS 3000u
#define DCC_SILENCE_AGAIN_MS 30000u
#define DCC_SILENCE_ALIVE_MS 10000u
#define DCC_SILENCE_SHOW_AT 3u
#define DCC_SILENCE_LOST 6u

enum { DCC_SILENCE_NONE = 0, DCC_SILENCE_KEY = 1, DCC_SILENCE_SHOW = 2 };

struct dcc_silence {
    uint32_t started, frames, last_ms;       /* a picture was seen; their number and the time of the last one */
    uint32_t signs, sign_ms;                 /* signs of life and the time of the last one */
    uint32_t gap_ms, asks, asked_ms;         /* the time until the first question; questions in this silence, the time of the last one */
    uint32_t habit;                          /* the phone has answered a question in this connection */
    uint32_t lost;                           /* the map is lost now */
    uint32_t questions, answers, shows, losses, longest_ms;   /* counted over the whole run */
};

static inline void dcc_silence_begin(struct dcc_silence *s)
{
    if (!s) return;
    s->started = s->frames = s->last_ms = s->signs = s->sign_ms = s->asks = s->asked_ms = s->habit = s->lost = 0;
    s->gap_ms = DCC_SILENCE_FIRST_MS;
}

/* Call it often. frames and signs: numbers that only go up. */
static inline int dcc_silence_step(struct dcc_silence *s, uint32_t now, uint32_t frames, uint32_t signs, int ready)
{
    if (!s || !now) return DCC_SILENCE_NONE;
    if (frames != s->frames) {
        if (s->started && now - s->last_ms > s->longest_ms) s->longest_ms = now - s->last_ms;
        if (s->asks) {
            ++s->answers; s->habit = 1;
            s->gap_ms = s->gap_ms >= DCC_SILENCE_LONGEST_MS / 2u ? DCC_SILENCE_LONGEST_MS : s->gap_ms * 2u;
        } else if (!s->asked_ms || now - s->asked_ms > DCC_SILENCE_ANSWER_MS) s->gap_ms = DCC_SILENCE_FIRST_MS;   /* by itself, not the tail of an answer */
        s->started = 1; s->frames = frames; s->last_ms = now; s->asks = 0; s->lost = 0;
    }
    if (signs != s->signs || !s->sign_ms) { s->signs = signs; s->sign_ms = now; }
    if (!s->started || !ready) return DCC_SILENCE_NONE;
    if (!s->asks) { if (now - s->last_ms < s->gap_ms) return DCC_SILENCE_NONE; }
    else {
        if (now - s->asked_ms < (s->asks < DCC_SILENCE_LOST ? DCC_SILENCE_ANSWER_MS : DCC_SILENCE_AGAIN_MS)) {
            if (s->asks == DCC_SILENCE_LOST && !s->lost && now - s->asked_ms >= DCC_SILENCE_ANSWER_MS && (s->habit || now - s->sign_ms > DCC_SILENCE_ALIVE_MS)) { s->lost = 1; ++s->losses; }
            return DCC_SILENCE_NONE;
        }
    }
    if (s->asks < DCC_SILENCE_LOST) ++s->asks;
    s->asked_ms = now;
    ++s->questions;
    if (s->asks == DCC_SILENCE_SHOW_AT) { ++s->shows; return DCC_SILENCE_SHOW; }
    return DCC_SILENCE_KEY;
}

#endif
