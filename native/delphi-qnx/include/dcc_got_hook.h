#ifndef DCC_GOT_HOOK_H
#define DCC_GOT_HOOK_H

#include "dcc_hook_mem.h"

/* Hooking a function through the GOT slot of its PLT stub (beta.17). Only DATA is written: no code page is touched, so no write or execute
 * permission on library code is needed (beta.16's code patch failed on the radio at an unknown step; 1mikew's reference says QNX may refuse
 * write permission on a library's code).
 *
 * Valid only if EVERY call of the function goes through that stub. For libAirPlay.so of P0879D this was checked on the firmware file
 * (tools: scan of all B/BL words, all literal words and all PC-relative address formations, plus the dynamic relocations): AirPlayCopyServerInfo,
 * AirPlayReceiverSessionSetup and AirPlayReceiverSessionTearDown are called only through their PLT stubs (1, 1 and 3 call sites), no other
 * module imports them, and nobody stores their address.
 *
 * Everything is checked before the one word is written: the three words of the PLT stub, the slot the stub decodes to, and the content of the
 * slot (not yet resolved = still the PLT resolver, or already bound to the stock function, or already ours). */

struct dcc_got_target {
    uint32_t function;        /* offset of the stock function in the library */
    uint32_t stub;            /* offset of its PLT stub (add ip,pc,#a ; add ip,ip,#b ; ldr pc,[ip,#c]!) */
    uint32_t stub_words[3];   /* the exact words of the stub */
    uint32_t slot;            /* offset of its GOT slot */
};

/* step: 0 = installed (nothing else to read); 1..3 = stub word 0..2 differs (value = the word found); 4 = the stub decodes to another slot
 * (value = the offset it decodes to); 5 = the slot holds something unexpected (value = the content found); 6 = write permission for the
 * slot's page was refused (err = errno); 7 = the word did not stick (value = content read back).
 * kind (step 0): 1 = the slot was still unresolved, 2 = it was bound to the stock function, 3 = it was already ours, 4 = it pointed somewhere else
 * inside the library's code (a loader variant that binds differently; accepted because it can only be the library's own stub or function). */
struct dcc_got_result {
    uint32_t step;
    uint32_t value;
    uint32_t err;
    uint32_t kind;
};

/* lazy = offset of the PLT resolver (the content of an unresolved slot, relative to the library base); text_size = size of the library's
 * code segment. 0 = installed, -1 = refused. */
int dcc_got_hook_install(const struct dcc_mem_ops *ops, uintptr_t base, uint32_t text_size, const struct dcc_got_target *target,
                         void *replacement, uint32_t lazy, struct dcc_got_result *result);

/* 1 if the slot still holds `replacement`, 0 if not. */
int dcc_got_hook_holds(uintptr_t base, const struct dcc_got_target *target, const void *replacement);

/* Writes `replacement` into the slot again (after dcc_got_hook_holds reported that something replaced it). 0 = done. */
int dcc_got_hook_restore(uintptr_t base, const struct dcc_got_target *target, void *replacement);

#endif
