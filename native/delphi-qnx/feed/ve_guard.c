/* Crash guard for the decoder. The decoder runs inside the NavigationServer; a fault in it would end that program, and the radio restarts when one of
 * its programs ends that way. While one access unit is being decoded, the four fault signals (illegal instruction, arithmetic, bus, memory) lead back
 * here instead: the call returns DCC_DEC_FAULT, the caller drops the decoder and goes on with the factory map. A fault on any other thread, or outside
 * a decode call, is not ours: the handler puts the earlier action back and returns, the fault repeats and is treated exactly as without this guard.
 * Built with the QNX toolchain and its own headers (feed/build_decoder.sh). Switch: see docs/SCHALTER.md (feat-guard). */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <setjmp.h>
#include <signal.h>
#include <pthread.h>
#include "dcc_nv12.h"

#define DCC_DEC_FAULT (-100)
int dcc_dec_decode(const uint8_t *au, size_t length, struct dcc_i420_source *out);

static const int faults[4] = { SIGILL, SIGFPE, SIGBUS, SIGSEGV };
static struct sigaction earlier[4];
static sigjmp_buf back;
static volatile int inside, armed;
static pthread_t owner;
static volatile int last_signal;

static void on_fault(int number)
{
    int i;
    if (inside && pthread_equal(pthread_self(), owner)) { inside = 0; last_signal = number; siglongjmp(back, 1); }
    for (i = 0; i < 4; ++i) if (faults[i] == number) sigaction(number, &earlier[i], NULL);
}

/* 0 = the guard stands (or stood already) */
int dcc_dec_guard(int on)
{
    struct sigaction mine;
    int i;
    if (!on) {
        if (armed) { for (i = 0; i < 4; ++i) sigaction(faults[i], &earlier[i], NULL); armed = 0; }
        return 0;
    }
    if (armed) return 0;
    memset(&mine, 0, sizeof mine);
    mine.sa_handler = on_fault;
    sigemptyset(&mine.sa_mask);
    for (i = 0; i < 4; ++i) if (sigaction(faults[i], &mine, &earlier[i]) != 0) { while (i-- > 0) sigaction(faults[i], &earlier[i], NULL); return -1; }
    armed = 1;
    return 0;
}

int dcc_dec_last_fault(void) { return last_signal; }

/* As dcc_dec_decode; DCC_DEC_FAULT when the decoder faulted (then nothing of the decoder may be used or freed any more: dcc_dec_abandon). */
int dcc_dec_decode_guarded(const uint8_t *au, size_t length, struct dcc_i420_source *out)
{
    volatile int rc;
    if (!armed) return dcc_dec_decode(au, length, out);
    owner = pthread_self();
    if (sigsetjmp(back, 1) != 0) return DCC_DEC_FAULT;
    inside = 1;
    rc = dcc_dec_decode(au, length, out);
    inside = 0;
    return rc;
}
