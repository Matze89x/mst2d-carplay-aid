#ifndef DCC_ARM32_HOOK_H
#define DCC_ARM32_HOOK_H

#include <stddef.h>
#include <stdint.h>

#define DCC_ARM_LDR_PC_ABSOLUTE 0xe51ff004u

enum dcc_arm32_relocation {
    DCC_ARM32_COPY_TWO = 0,
    DCC_ARM32_RELOCATE_LDR_R4_LITERAL = 1
};

struct dcc_arm32_hook_plan {
    uint32_t patch[2];
    uint32_t trampoline[6];
    size_t trampoline_words;
};

/* Creates the instruction words only; allocation, page replacement and cache
 * maintenance remain target-runtime responsibilities. The literal argument is
 * the word loaded by the original PC-relative LDR, not its address. */
/* Address of the literal that a PC-relative load `ldr rN, [pc, #+-imm12]` (condition always) at address `at` reads, or 0 if `word` is not such
 * an instruction. beta.17: the setup hook of beta.15/16 read its literal from a fixed offset that was 4 bytes off (it read a branch word,
 * 0xea000042, instead of 0x10c28), so the trampoline of AirPlayReceiverSessionSetup would have loaded a wrong GOT base. The address is now
 * derived from the instruction itself. */
static inline uint32_t dcc_arm32_ldr_literal_address(uint32_t at, uint32_t word)
{
    if ((word & 0xff7f0000u) != 0xe51f0000u) return 0;
    return (word & 0x00800000u) ? at + 8u + (word & 0xfffu) : at + 8u - (word & 0xfffu);
}

int dcc_arm32_plan_hook(uint32_t target, uint32_t replacement,
                        const uint32_t original[2],
                        enum dcc_arm32_relocation relocation,
                        uint32_t literal, struct dcc_arm32_hook_plan *plan);

#endif
