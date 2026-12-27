#ifndef DCC_COLOUR_H
#define DCC_COLOUR_H

#include <stdint.h>

/* AID2 build: the colour test of the menu ("Map colours: test"). In the car (2026-12-27) the phone accepted every command for a light map on the second display with status 0 and
 * went on drawing a dark one, by day too. Which way of telling it works, or whether none does, is found out here in one go and without anybody judging colours: every connection
 * offers the display in another form, and while the map runs the known ways are tried one after the other. Behind each of them a key frame is asked for and stored as a file
 * (one picture of the map, H.264), so that the pictures can be compared at a desk.
 *
 *   form 0  the display as this build offers it (its own nightMode, four appearance fields)
 *   form 1  no nightMode of its own; the four fields in BOTH displays, features and input device as other receivers with a second display declare them; nightMode of /info: day
 *   form 2  none of all this; nightMode of /info: day
 * The form of a connection is its round modulo 3; after DCC_COLOUR_ROUNDS rounds since the start of the radio the test rests and everything is as with "automatic".
 * Decision logic only (no CoreFoundation, no files, no clock of its own; test/night_host.c). */

#define DCC_COLOUR_ROUND_FILE "/dev/shmem/mst2-eu-colour.round"
#define DCC_COLOUR_LOG "/dev/shmem/mst2-eu-colour.log"            /* what happened, line by line; the common log of events is full after some minutes */
#define DCC_COLOUR_LOG_LINES 250u
#define DCC_COLOUR_PICTURE "/dev/shmem/mst2-eu-colour-00.h264"    /* the two digits: round, step */
#define DCC_COLOUR_DIGITS 26u                                     /* where they stand in it */
#define DCC_COLOUR_MAIN_ACTION 23        /* setNightMode without a uuid: the whole car */
#define DCC_COLOUR_FORMS 3u
#define DCC_COLOUR_ROUNDS 6u
#define DCC_COLOUR_STEPS 7u
#define DCC_COLOUR_START_MS 5000u        /* from the first key frame to the first step */
#define DCC_COLOUR_GAP_MS 800u           /* between two commands of a step */
#define DCC_COLOUR_SETTLE_MS 2500u       /* from the last command of a step to its picture */
#define DCC_COLOUR_PICTURE_MS 3000u      /* so long a key frame is waited for */

enum { DCC_COLOUR_NOTHING = 0, DCC_COLOUR_SEND, DCC_COLOUR_TAKE, DCC_COLOUR_END };

struct dcc_colour {
    uint32_t on, round, step, command, phase;   /* phase: 0 waits for the map, 1 commands, 2 settles, 3 waits for the picture, 4 over */
    uint32_t at, asked, seen;
    int action;
    uint32_t arg;
    uint32_t sent, refused, failed, pictures, rounds_done;
};

/* One command: the action of the controller and its argument (4: 1 = night; 21/22: mode + 2 * setting; 23: 1 = night; 5: showUI). 0 = the step has no more. */
static inline int dcc_colour_command(uint32_t step, uint32_t n, uint32_t *arg)
{
    static const struct { uint8_t action, arg; } table[DCC_COLOUR_STEPS][5] = {
        {{0, 0}},                                             /* 0 nothing: what the phone draws by itself */
        {{4, 0}},                                             /* 1 day for this display */
        {{21, 4}, {22, 4}},                                   /* 2 map and rest of this display: light, always */
        {{21, 0}, {22, 0}},                                   /* 3 the same: light, automatic */
        {{23, 0}},                                            /* 4 day for the whole car */
        {{5, 0}},                                             /* 5 the map is drawn anew */
        {{23, 1}, {21, 5}, {23, 0}, {21, 4}, {5, 0}},         /* 6 a real change: dark, then light, then drawn anew */
    };
    if (step >= DCC_COLOUR_STEPS || n >= 5u) return 0;
    *arg = table[step][n].arg;
    return table[step][n].action;
}

static inline uint32_t dcc_colour_form(uint32_t round) { return round < DCC_COLOUR_ROUNDS ? round % DCC_COLOUR_FORMS : 0u; }

static inline void dcc_colour_begin(struct dcc_colour *c, uint32_t round)
{
    c->on = round < DCC_COLOUR_ROUNDS;
    c->round = round;
    c->step = c->command = c->phase = c->at = 0;
}

/* map = the phone's map runs; taken = pictures stored so far; ready = nothing else is on its way to the phone. */
static inline int dcc_colour_next(struct dcc_colour *c, uint32_t now, int ready, int map, uint32_t taken)
{
    if (!c->on || c->phase == 4u) return DCC_COLOUR_NOTHING;
    if (c->phase == 0u) {
        if (!map) { c->at = 0; return DCC_COLOUR_NOTHING; }
        if (!c->at) { c->at = now + DCC_COLOUR_START_MS; if (!c->at) c->at = 1; }
        if ((int32_t)(now - c->at) < 0) return DCC_COLOUR_NOTHING;
        c->phase = 1; c->step = c->command = 0; c->at = now;
    }
    if (c->phase == 1u) {
        if (!ready || (int32_t)(now - c->at) < 0) return DCC_COLOUR_NOTHING;
        c->action = dcc_colour_command(c->step, c->command, &c->arg);
        if (c->action) { ++c->command; c->at = now + DCC_COLOUR_GAP_MS; return DCC_COLOUR_SEND; }
        c->phase = 2; c->at = now + DCC_COLOUR_SETTLE_MS;
        return DCC_COLOUR_NOTHING;
    }
    if (c->phase == 2u) {
        if (!ready || (int32_t)(now - c->at) < 0) return DCC_COLOUR_NOTHING;
        c->phase = 3; c->at = now + DCC_COLOUR_PICTURE_MS; c->seen = taken;
        return DCC_COLOUR_TAKE;
    }
    if (taken == c->seen && (int32_t)(now - c->at) < 0) return DCC_COLOUR_NOTHING;
    if (taken != c->seen) ++c->pictures;
    c->command = 0; c->at = now;
    if (++c->step < DCC_COLOUR_STEPS) { c->phase = 1; return DCC_COLOUR_NOTHING; }
    c->phase = 4; ++c->rounds_done;
    return DCC_COLOUR_END;
}

#endif
