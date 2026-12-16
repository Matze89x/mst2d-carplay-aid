#ifndef DCC_SWITCH_H
#define DCC_SWITCH_H
#include <stdint.h>

/* The switch of the arrow chain: a small RAM file (/dev/shmem/mst2-eu-feat-arrows) whose FIRST CHARACTER '0' means OFF. Any other first
 * character, an empty file and no file at all mean ON (so after a restart of the radio, when the RAM is empty, the chain is on again).
 *
 * This header is only the decision, as pure functions with an injected clock: when the file is due to be read again (at most once per
 * DCC_SWITCH_PERIOD_MS) and what a reading means. It never opens a file and never waits: the caller reads the first byte (one open, one
 * one-byte read, one close of a RAM file) when `dcc_switch_due` says so and hands the result to `dcc_switch_note`.
 *
 * The clock is a free-running 32-bit millisecond counter; only differences are used, so a wrap is harmless. A clock that steps back
 * makes the next reading due at once (the file is then read more often, never less often). */
#define DCC_SWITCH_PERIOD_MS 1000u
#define DCC_SWITCH_MISSING (-1)   /* no file, or an empty one: ON                                                              */
#define DCC_SWITCH_ERROR (-2)     /* the file is there but a read failed: the verdict stays as it was                        */

typedef struct {
    uint32_t last;   /* clock of the last reading */
    int have;        /* a reading has happened */
    int off;         /* the verdict: 1 = arrows OFF */
} DccSwitch;

static inline void dcc_switch_init(DccSwitch *s){s->last=0;s->have=0;s->off=0;}
/* 1 when the file has to be read now: never read yet, DCC_SWITCH_PERIOD_MS or more since the last reading, or the clock went back. */
static inline int dcc_switch_due(const DccSwitch *s,uint32_t now){
    uint32_t age;
    if(!s->have)return 1;
    age=(uint32_t)(now-s->last);
    return age>=DCC_SWITCH_PERIOD_MS||age>0x7fffffffu;
}
/* A reading at `now`: `first` is the first byte of the file (0..255), DCC_SWITCH_MISSING or DCC_SWITCH_ERROR. Returns 1 when the verdict changed. */
static inline int dcc_switch_note(DccSwitch *s,uint32_t now,int first){
    int off=s->off;
    s->have=1;s->last=now;
    if(first=='0')off=1;
    else if(first!=DCC_SWITCH_ERROR)off=0;
    if(off==s->off)return 0;
    s->off=off;
    return 1;
}
#endif
