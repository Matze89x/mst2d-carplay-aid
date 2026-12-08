#include "dcc_got_hook.h"

/* The immediate of an ARM data-processing word: 8 bits rotated right by twice the 4-bit field. */
static uint32_t rotated_immediate(uint32_t word)
{
    uint32_t value = word & 0xffu;
    uint32_t rotation = ((word >> 8) & 0xfu) * 2u;
    return rotation ? (value >> rotation) | (value << (32u - rotation)) : value;
}

int dcc_got_hook_install(const struct dcc_mem_ops *ops, uintptr_t base, uint32_t text_size, const struct dcc_got_target *target,
                         void *replacement, uint32_t lazy, struct dcc_got_result *result)
{
    struct dcc_got_result local;
    const volatile uint32_t *stub;
    volatile uint32_t *slot;
    uint32_t decoded, content, ours, i;
    if (!result) result = &local;
    result->step = result->value = result->err = result->kind = 0;
    if (!ops || !base || !target || !replacement) { result->step = 5; return -1; }
    stub = (const volatile uint32_t *)(base + target->stub);
    for (i = 0; i < 3u; ++i) {
        uint32_t word = stub[i];
        if (word != target->stub_words[i]) { result->step = 1u + i; result->value = word; return -1; }
    }
    /* The stub is: add ip, pc, #a ; add ip, ip, #b ; ldr pc, [ip, #c]!  -> the slot is stub + 8 + a + b + c. */
    decoded = target->stub + 8u + rotated_immediate(target->stub_words[0]) + rotated_immediate(target->stub_words[1]) +
              (target->stub_words[2] & 0xfffu);
    if (decoded != target->slot) { result->step = 4; result->value = decoded; return -1; }
    slot = (volatile uint32_t *)(base + target->slot);
    content = *slot;
    ours = (uint32_t)(uintptr_t)replacement;
    if (content == ours) result->kind = 3;
    else if (content == (uint32_t)base + lazy) result->kind = 1;
    else if (content == (uint32_t)base + target->function) result->kind = 2;
    else if (content >= (uint32_t)base && content - (uint32_t)base < text_size) result->kind = 4;
    else { result->step = 5; result->value = content; return -1; }
    if (result->kind != 3) {
        /* The slot lives in the library's data segment, which is writable by design (lazy binding writes it). The call only makes sure
         * of it before the store, so that a refusal is a counted result and not a crash. */
        if (ops->protect((void *)(((uintptr_t)slot) & ~(uintptr_t)(DCC_HOOK_PAGE - 1u)), DCC_HOOK_PAGE, 1, 0)) {
            result->step = 6; result->err = (uint32_t)ops->last_error(); return -1;
        }
        *slot = ours;
        if (*slot != ours) { result->step = 7; result->value = *slot; return -1; }
    }
    return 0;
}

int dcc_got_hook_holds(uintptr_t base, const struct dcc_got_target *target, const void *replacement)
{
    const volatile uint32_t *slot = (const volatile uint32_t *)(base + target->slot);
    return *slot == (uint32_t)(uintptr_t)replacement;
}

int dcc_got_hook_restore(uintptr_t base, const struct dcc_got_target *target, void *replacement)
{
    volatile uint32_t *slot = (volatile uint32_t *)(base + target->slot);
    *slot = (uint32_t)(uintptr_t)replacement;
    return *slot == (uint32_t)(uintptr_t)replacement ? 0 : -1;
}
