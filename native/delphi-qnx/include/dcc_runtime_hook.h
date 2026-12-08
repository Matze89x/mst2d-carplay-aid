#ifndef DCC_RUNTIME_HOOK_H
#define DCC_RUNTIME_HOOK_H

#include "dcc_arm32_hook.h"
#include "dcc_hook_mem.h"
#include <stdint.h>

/* Code patch of a function's first two words (layer 2 of the CarPlay hooks since beta.17; layer 1 is the GOT slot, see dcc_got_hook.h).
 * Install only during the preload constructor, before CarPlay worker threads can execute libAirPlay.
 *
 * beta.17 never asks for writable AND executable memory at the same time (beta.15/16 asked for RWX twice; 1mikew's reference says older QNX
 * targets reject RWX although a switch from writable to executable is allowed): the trampoline page is mapped writable, filled and then
 * switched to executable; the target page is switched to writable, patched and switched back to executable. If write permission on the
 * target page is refused (QNX may refuse it on a library's code), and allow_clone != 0, the page is replaced by a private anonymous copy of
 * itself at the same address (the method 1mikew's reference calls vehicle-proven), patched there and made executable.
 *
 * step (diag->step), 0 = installed. 1 = the first two words of the target are not the expected ones (or an argument is missing), 2 = no plan
 * for the trampoline, 3 = no page for the trampoline (err = errno), 4 = the trampoline page could not be made executable (neither RX nor RWX),
 * 5 = write permission on the target page refused and no clone allowed or the clone failed, 6 = PATCHED, but the target page could not be made
 * executable again (the hook counts as installed, the page state is uncertain), 8 = refused by the caller (literal check).
 * flags: 1 = the target page was replaced by a private copy, 2 = an instruction-cache call failed (the patch was done anyway),
 * 4 = the trampoline page had to be RWX. */
#define DCC_HOOK_FLAG_CLONED 1u
#define DCC_HOOK_FLAG_ICACHE 2u
#define DCC_HOOK_FLAG_RWX 4u

struct dcc_hook_diag {
    uint32_t step;
    uint32_t err;       /* errno of the failing step; with flag 1 (clone): the errno of the refused write permission */
    uint32_t flags;
    uint32_t sync_err;  /* errno of the first failed instruction-cache call (flag 2) */
};

/* Returns the callable original (trampoline), or NULL. A non-NULL result may carry diag->step 6 (see above). */
void *dcc_runtime_hook_install_ex(const struct dcc_mem_ops *ops, void *target, void *replacement, const uint32_t expected[2],
                                  enum dcc_arm32_relocation relocation, uint32_t literal, int allow_clone, struct dcc_hook_diag *diag);

/* The old entry point (beta.15/16): the table of the radio, clone allowed, no diagnosis. */
void *dcc_runtime_hook_install(void *target, void *replacement,
                               const uint32_t expected[2],
                               enum dcc_arm32_relocation relocation,
                               uint32_t literal);

struct dcc_airplay_hook_target {
    uintptr_t base;
    void *copy_server_info;
    void *setup;
    void *start;
    void *teardown;
    void *platform_control;
    void *control;
    void *session_security_info;
    void *screen_security_info;
    void *derive_key;
};

/* Why the check failed (see src/airplay_target.c): code 0 = ok, 1 = first symbol not found (yet), 2 = another symbol missing,
 * 3 = symbol at another offset, 4 = first two instruction words differ, 5 = key function missing or elsewhere. */
struct dcc_airplay_resolve_info {
    uint32_t via;     /* how the first symbol was found: 0 dlsym(RTLD_DEFAULT), 1 dlsym on the handle of the main program, 2 dlsym on the named library */
    uint32_t code;
    uint32_t index;
    uint32_t delta;
    uint32_t word0;
    uint32_t word1;
};

/* Resolves and verifies all exact stock addresses/prologues of the EU target as one unit.
 * A partial or shifted match is rejected. */
int dcc_airplay_hook_resolve(struct dcc_airplay_hook_target *target);
int dcc_airplay_hook_resolve_ex(struct dcc_airplay_hook_target *target, struct dcc_airplay_resolve_info *info);

/* Finds a symbol of the CarPlay program's libraries: dlsym(RTLD_DEFAULT) first; if that does not see it (beta.15: it did not, in the first radio
 * test), dlsym on the handle of the main program (this works for the other parts: the own-process check), then on the named library.
 * The named library is already loaded in the CarPlay program (it links it), so nothing new is loaded; call this ONLY after the own-process
 * check. *via (may be NULL) receives 0, 1 or 2 as in struct dcc_airplay_resolve_info. */
void *dcc_airplay_find(const char *library, const char *name, uint32_t *via);

/* The hooked functions of libAirPlay.so in the order ServerInfo (0), Setup (1), TearDown (2), PlatformControl (3): offsets, PLT stub words and GOT
 * slot (verified on the firmware file of P0879D). Also the offset of the PLT resolver and the size of the library's code segment.
 * The first three are required (and have the code patch as a second layer); PlatformControl is optional (beta.17: the phone's suggestUI
 * command is answered with success while the second display is up) and has the GOT layer only. */
struct dcc_got_target;
const struct dcc_got_target *dcc_airplay_got_targets(void);
#define DCC_AIRPLAY_HOOK_COUNT 4u
#define DCC_AIRPLAY_REQUIRED_HOOKS 3u
#define DCC_AIRPLAY_PLT_RESOLVER 0x7908u
#define DCC_AIRPLAY_TEXT_SIZE 0x260a4u
/* The first two words of the three functions (same order). Setup's second word is a PC-relative load that a trampoline must relocate. */
const uint32_t *dcc_airplay_hook_prologue(unsigned index);
/* AirPlayReceiverSessionSendCommand (the call that sends showUI and forceKeyFrame to the phone) is not hooked, only called: 1 if `function` is
 * exactly where it must be for this base (offset 0x17a18) and starts with the expected two words. */
#define DCC_AIRPLAY_SENDCOMMAND_OFFSET 0x00017a18u
int dcc_airplay_sendcommand_ok(const struct dcc_airplay_hook_target *target, const void *function);
/* The value the relocated PC-relative load of Setup reads (a GOT offset); the trampoline of beta.15/16 was given a wrong one. */
#define DCC_AIRPLAY_SETUP_LITERAL 0x00010c28u

#endif
