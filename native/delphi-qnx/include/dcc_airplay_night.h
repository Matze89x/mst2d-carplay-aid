#ifndef DCC_AIRPLAY_NIGHT_H
#define DCC_AIRPLAY_NIGHT_H

#include "dcc_got_hook.h"
#include "dcc_runtime_hook.h"

/* The fifth hook (beta.25): AirPlayReceiverSessionSetNightMode(session, Boolean night, completion, context), the call the radio makes whenever its day/night
 * state changes. The hook calls the stock function and then hands the new value to dcc_night.h (dcc_night_call), so that setNightMode for the second display
 * follows at once and not only at the start of a connection (the value in /info).
 *
 * Where it is called (measured on the firmware files of P0879D, readelf -rW / objdump -d):
 *   - the function lives in libAirPlay.so at 0x17e84 (exported; it builds {type: setNightMode, params: {nightMode}} and calls AirPlayReceiverSessionSendCommand);
 *   - libAirPlay.so itself never calls it (no PLT stub, no relocation for it);
 *   - the program bin/CarPlay is the only caller found in the whole firmware tree: ONE call site (0x136104, inside the handler of the radio's day/night event)
 *     through the PLT stub 0x107adc, whose GOT slot is 0x19d9c0 (R_ARM_JUMP_SLOT). The call passes (session, flag, 0, 0).
 * So the GOT layer is applied to the slot of the PROGRAM, not of libAirPlay.so: the same mechanism as dcc_got_hook.h, with the image of the program as the base.
 * bin/CarPlay is an ET_EXEC file that is linked at 0x100000; all its offsets below are relative to that address, so that they work for any base the check
 * below finds (the base is derived from an exported function of the program, whose first two words are checked, the way the own-process guard finds it).
 * The stock function's address is base(libAirPlay) + 0x17e84 in the slot once the loader has bound it; dcc_got_hook_install() compares it as
 * image + function in 32-bit arithmetic, so `function` is stored as the difference of the two bases (it may wrap): that is correct modulo 2^32. */
#define DCC_NIGHT_HOOK_INDEX 4u                     /* its bit in the mask of the GOT hooks: 1 << 4 = 16 (the four hooks of libAirPlay.so keep bits 0..3) */
#define DCC_AIRPLAY_NIGHT_OFFSET 0x00017e84u        /* AirPlayReceiverSessionSetNightMode in libAirPlay.so */
#define DCC_CARPLAY_ANCHOR_OFFSET 0x000320bcu       /* Callback_SessionFailed of bin/CarPlay (exported), relative to the image base 0x100000 */
#define DCC_CARPLAY_TEXT_SIZE 0x0009bea0u           /* size of the first LOAD segment of bin/CarPlay */
#define DCC_CARPLAY_PLT_RESOLVER 0x00007684u        /* PLT0 of bin/CarPlay: what an unbound slot holds (relative to the image base) */

/* why the check failed: 1 = no target or no libAirPlay base, 2 = SetNightMode not found, (3 = not used any more: the name was found at another address, `delta` says how far from the
 * library's; AID2 build: that is the stub of the program and the library's own address is taken), 4 = its first two words differ
 * (word0/word1), 5 = the exported function of the program was not found, 6 = its first two words differ (word0/word1). 0 = ok. */
struct dcc_night_resolve_info {
    uint32_t code;
    uint32_t delta;
    uint32_t word0;
    uint32_t word1;
};

struct dcc_night_hook_target {
    uintptr_t image;              /* the base of bin/CarPlay (0x100000 on the radio) */
    struct dcc_got_target got;    /* offsets relative to `image`; got.function = stock - image (modulo 2^32) */
    void *stock;                  /* AirPlayReceiverSessionSetNightMode in libAirPlay.so */
};

/* Finds and checks everything for the fifth hook, after dcc_airplay_hook_resolve_ex() has accepted libAirPlay.so (target->base). 0 = ok, -1 = not possible
 * (then the radio simply runs without this hook: the other four do not depend on it). */
int dcc_airplay_night_resolve(const struct dcc_airplay_hook_target *target, struct dcc_night_hook_target *out, struct dcc_night_resolve_info *info);

#endif
