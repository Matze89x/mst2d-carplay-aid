#include "dcc_qnx.h"
#include "dcc_got_hook.h"
#include "dcc_runtime_hook.h"

struct binding {
    const char *name;
    uint32_t offset;
    uint32_t word0;
    uint32_t word1;
};

/* Why a check failed (beta.16): the log of beta.15 only said "does not match the target". Now the reason is recorded for the stage file:
 * code 1 = the first symbol is not visible (yet), 2 = another symbol missing, 3 = a symbol is at a different offset, 4 = the first two
 * instruction words differ, 5 = the key function is missing or elsewhere. index = binding number (0-based), delta = address minus the
 * expected address, word0/word1 = the instruction words found (0 if not read). */
void *dcc_airplay_find(const char *library, const char *name, uint32_t *via)
{
    void *symbol = dlsym(RTLD_DEFAULT, name);
    void *handle;
    if (via) *via = 0;
    if (symbol) return symbol;
    handle = dlopen(NULL, RTLD_LAZY);
    if (handle && (symbol = dlsym(handle, name)) != NULL) { if (via) *via = 1; return symbol; }
    handle = library ? dlopen(library, RTLD_LAZY) : NULL;
    if (handle && (symbol = dlsym(handle, name)) != NULL) { if (via) *via = 2; return symbol; }
    return NULL;
}

static int bind(uintptr_t base, const struct binding *binding, void **result, struct dcc_airplay_resolve_info *info, unsigned index)
{
    void *symbol = dcc_airplay_find("libAirPlay.so", binding->name, NULL);
    const uint32_t *words = (const uint32_t *)(base + binding->offset);
    if (!symbol) { info->code = 2; info->index = index; return -1; }
    if ((uintptr_t)symbol != base + binding->offset) {
        info->code = 3; info->index = index; info->delta = (uint32_t)((uintptr_t)symbol - (base + binding->offset));
        return -1;
    }
    info->word0 = words[0]; info->word1 = words[1];
    if (words[0] != binding->word0 || words[1] != binding->word1) { info->code = 4; info->index = index; return -1; }
    *result = symbol;
    return 0;
}

int dcc_airplay_hook_resolve_ex(struct dcc_airplay_hook_target *target, struct dcc_airplay_resolve_info *info)
{
    static const struct binding bindings[] = {
        {"AirPlayCopyServerInfo", 0x0000ffacu, 0xe92d4ff0u, 0xe24dde4du},
        {"AirPlayReceiverSessionSetup", 0x000165e0u, 0xe92d4ff0u, 0xe59f4f60u},
        {"AirPlayReceiverSessionStart", 0x00014124u, 0xe92d4ff0u, 0xe24dd0c4u},
        {"AirPlayReceiverSessionTearDown", 0x00015cb8u, 0xe92d4ff0u, 0xe24dd04cu},
        {"AirPlayReceiverSessionPlatformControl", 0x0000c7c8u, 0xe92d4ff0u, 0xed2d8b04u},
        {"AirPlayReceiverSessionControl", 0x00018b1cu, 0xe92d4ff0u, 0xe1a07002u},
        {"AirPlayReceiverSessionSetSecurityInfo", 0x00018950u, 0xe92d45f0u, 0xe1a04000u},
        {"AirPlayReceiverSessionScreen_SetSecurityInfo", 0x00019e9cu, 0xe92d40f0u, 0xe5d031e4u}
    };
    void *copy;
    void **outputs;
    size_t i;
    struct dcc_airplay_resolve_info local;
    if (!info) info = &local;
    memset(info, 0, sizeof(*info));
    if (!target) { info->code = 2; return -1; }
    memset(target, 0, sizeof(*target));
    copy = dcc_airplay_find("libAirPlay.so", bindings[0].name, &info->via);
    if (!copy || (uintptr_t)copy < bindings[0].offset) { info->code = 1; return -1; }
    target->base = (uintptr_t)copy - bindings[0].offset;
    outputs = &target->copy_server_info;
    for (i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
        if (bind(target->base, &bindings[i], &outputs[i], info, (unsigned)i)) {
            memset(target, 0, sizeof(*target));
            return -1;
        }
    target->derive_key = dcc_airplay_find("libAirPlay.so", "AirPlay_DeriveAESKeySHA512ForScreen", NULL);
    if (!target->derive_key ||
        (uintptr_t)target->derive_key != target->base + 0x0001c344u) {
        info->code = 5; info->index = (unsigned)i;
        if (target->derive_key) info->delta = (uint32_t)((uintptr_t)target->derive_key - (target->base + 0x0001c344u));
        memset(target, 0, sizeof(*target));
        return -1;
    }
    return 0;
}

int dcc_airplay_hook_resolve(struct dcc_airplay_hook_target *target)
{
    return dcc_airplay_hook_resolve_ex(target, NULL);
}

/* The PLT stubs and GOT slots of the three hooked functions in libAirPlay.so of P0879D (beta.17). Every stub is
 *   add ip, pc, #0 ; add ip, ip, #0x1f000 ; ldr pc, [ip, #c]!
 * so its slot is stub + 8 + 0x1f000 + c: 0x857c + 8 + 0x1f000 + 0xc8 = 0x2764c for AirPlayCopyServerInfo, 0x79e8 -> 0x27270 for
 * AirPlayReceiverSessionSetup, 0x7bf8 -> 0x27320 for AirPlayReceiverSessionTearDown. These agree with the R_ARM_JUMP_SLOT relocations of the
 * library (readelf -rW). Every slot starts as the PLT resolver (0x7908 in the file). */
static const struct dcc_got_target got_targets[DCC_AIRPLAY_HOOK_COUNT] = {
    {0x0000ffacu, 0x0000857cu, {0xe28fc600u, 0xe28cca1fu, 0xe5bcf0c8u}, 0x0002764cu},
    {0x000165e0u, 0x000079e8u, {0xe28fc600u, 0xe28cca1fu, 0xe5bcf880u}, 0x00027270u},
    {0x00015cb8u, 0x00007bf8u, {0xe28fc600u, 0xe28cca1fu, 0xe5bcf720u}, 0x00027320u},
    {0x0000c7c8u, 0x000087ecu, {0xe28fc600u, 0xe28cca1eu, 0xe5bcff28u}, 0x0002771cu}   /* PlatformControl (stub word 1 differs: the PLT's second page) */
};

const struct dcc_got_target *dcc_airplay_got_targets(void)
{
    return got_targets;
}

static const uint32_t prologues[DCC_AIRPLAY_HOOK_COUNT][2] = {
    {0xe92d4ff0u, 0xe24dde4du},   /* push {r4-fp,lr} ; sub sp,sp,#0x4d0 */
    {0xe92d4ff0u, 0xe59f4f60u},   /* push {r4-fp,lr} ; ldr r4,[pc,#0xf60]  (PC-relative: relocated in the trampoline) */
    {0xe92d4ff0u, 0xe24dd04cu},   /* push {r4-fp,lr} ; sub sp,sp,#0x4c */
    {0xe92d4ff0u, 0xed2d8b04u}    /* push {r4-fp,lr} ; vpush {d8-d9}   (PlatformControl: GOT layer only) */
};

const uint32_t *dcc_airplay_hook_prologue(unsigned index)
{
    return index < DCC_AIRPLAY_HOOK_COUNT ? prologues[index] : (const uint32_t *)0;
}

int dcc_airplay_sendcommand_ok(const struct dcc_airplay_hook_target *target, const void *function)
{
    const uint32_t *words = (const uint32_t *)function;
    if (!target || !target->base || !function) return 0;
    if ((uintptr_t)function != target->base + DCC_AIRPLAY_SENDCOMMAND_OFFSET) return 0;
    return words[0] == 0xe92d4ff0u && words[1] == 0xe1a08002u;   /* push {r4-fp,lr} ; mov r8,r2 */
}
