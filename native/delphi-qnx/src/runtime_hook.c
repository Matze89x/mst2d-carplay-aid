#include "dcc_qnx.h"
#include "dcc_runtime_hook.h"

#define PAGE DCC_HOOK_PAGE

/* ---- the memory calls of the radio (QNX 6.5) ---- */

static void *qnx_map_anon(void *at, size_t length, int writable, int fixed)
{
    void *memory = mmap(at, length, PROT_READ | (writable ? PROT_WRITE : 0),
                        MAP_PRIVATE | MAP_ANON | (fixed ? MAP_FIXED : 0), NOFD, 0);
    return memory == MAP_FAILED ? NULL : memory;
}

static int qnx_protect(void *address, size_t length, int writable, int executable)
{
    return mprotect(address, length, PROT_READ | (writable ? PROT_WRITE : 0) | (executable ? PROT_EXEC : 0));
}

/* QNX makes instructions written as data visible with msync(MS_INVALIDATE_ICACHE). beta.15/16 passed the unaligned function address to
 * it (a page-aligned address is what msync wants); the range is rounded to whole pages here and three flag combinations are tried, because
 * which of them the radio's libc accepts is not known. The first error stays in errno if none works. */
static int qnx_sync_icache(void *address, size_t length)
{
    static const int variants[3] = {MS_SYNC | MS_INVALIDATE_ICACHE | MS_CACHE_ONLY, MS_SYNC | MS_INVALIDATE_ICACHE, MS_INVALIDATE_ICACHE};
    uintptr_t start = (uintptr_t)address & ~(uintptr_t)(PAGE - 1u);
    uintptr_t end = ((uintptr_t)address + length + PAGE - 1u) & ~(uintptr_t)(PAGE - 1u);
    int first_error = 0;
    unsigned i;
    for (i = 0; i < 3u; ++i) {
        if (!msync((void *)start, end - start, variants[i])) return 0;
        if (!first_error) first_error = *__get_errno_ptr();
    }
    *__get_errno_ptr() = first_error;
    return -1;
}

static int qnx_unmap(void *address, size_t length)
{
    return munmap(address, length);
}

static int qnx_last_error(void)
{
    return *__get_errno_ptr();
}

static const struct dcc_mem_ops qnx_ops = {qnx_map_anon, qnx_protect, qnx_sync_icache, qnx_unmap, qnx_last_error};

const struct dcc_mem_ops *dcc_qnx_mem_ops(void)
{
    return &qnx_ops;
}

/* ---- the patch ---- */

static uint8_t clone_shadow[PAGE];   /* one page, used only in the constructor (single thread) */

static void sync_note(const struct dcc_mem_ops *ops, void *address, struct dcc_hook_diag *diag)
{
    if (ops->sync_icache(address, PAGE)) {
        if (!(diag->flags & DCC_HOOK_FLAG_ICACHE)) diag->sync_err = (uint32_t)ops->last_error();
        diag->flags |= DCC_HOOK_FLAG_ICACHE;
    }
}

void *dcc_runtime_hook_install_ex(const struct dcc_mem_ops *ops, void *target_pointer, void *replacement_pointer, const uint32_t expected[2],
                                  enum dcc_arm32_relocation relocation, uint32_t literal, int allow_clone, struct dcc_hook_diag *diag)
{
    struct dcc_hook_diag local;
    struct dcc_arm32_hook_plan plan;
    uint32_t *target = (uint32_t *)target_pointer;
    uint32_t *trampoline;
    uintptr_t page;
    if (!diag) diag = &local;
    diag->step = diag->err = diag->flags = diag->sync_err = 0;
    if (!ops || !target || !replacement_pointer || !expected || target[0] != expected[0] || target[1] != expected[1]) { diag->step = 1; return NULL; }
    if (dcc_arm32_plan_hook((uint32_t)(uintptr_t)target, (uint32_t)(uintptr_t)replacement_pointer, expected, relocation, literal, &plan) ||
        ((uintptr_t)target & (PAGE - 1u)) > PAGE - sizeof(plan.patch)) {
        diag->step = 2;
        return NULL;
    }
    /* trampoline: writable page, filled, then executable */
    trampoline = (uint32_t *)ops->map_anon(NULL, PAGE, 1, 0);
    if (!trampoline) { diag->step = 3; diag->err = (uint32_t)ops->last_error(); return NULL; }
    memcpy(trampoline, plan.trampoline, plan.trampoline_words * sizeof(uint32_t));
    sync_note(ops, trampoline, diag);
    if (ops->protect(trampoline, PAGE, 0, 1)) {
        diag->err = (uint32_t)ops->last_error();
        if (ops->protect(trampoline, PAGE, 1, 1)) { diag->step = 4; (void)ops->unmap(trampoline, PAGE); return NULL; }
        diag->flags |= DCC_HOOK_FLAG_RWX;
        diag->err = 0;
    }
    sync_note(ops, trampoline, diag);
    /* target page: writable (not executable) while it is patched */
    page = (uintptr_t)target & ~(uintptr_t)(PAGE - 1u);
    if (ops->protect((void *)page, PAGE, 1, 0)) {
        uint32_t refused = (uint32_t)ops->last_error();
        void *copy;
        if (!allow_clone) { diag->step = 5; diag->err = refused; (void)ops->unmap(trampoline, PAGE); return NULL; }
        memcpy(clone_shadow, (const void *)page, PAGE);
        copy = ops->map_anon((void *)page, PAGE, 1, 1);
        if (copy != (void *)page) {
            diag->step = 5; diag->err = (uint32_t)ops->last_error();
            if (copy) (void)ops->unmap(copy, PAGE);
            (void)ops->unmap(trampoline, PAGE);
            return NULL;
        }
        memcpy((void *)page, clone_shadow, PAGE);
        diag->flags |= DCC_HOOK_FLAG_CLONED;
        diag->err = refused;   /* what the refusal was, for the report */
    }
    /* Constructors run before receiver threads. This two-word patch must not be used later against a live multi-threaded CarPlay process. */
    memcpy(target, plan.patch, sizeof(plan.patch));
    sync_note(ops, (void *)page, diag);
    if (ops->protect((void *)page, PAGE, 0, 1)) {
        diag->err = (uint32_t)ops->last_error();
        if (ops->protect((void *)page, PAGE, 1, 1)) diag->step = 6;   /* patched, but the page may not be executable: reported, never hidden */
    }
    return trampoline;
}

void *dcc_runtime_hook_install(void *target, void *replacement, const uint32_t expected[2], enum dcc_arm32_relocation relocation, uint32_t literal)
{
    return dcc_runtime_hook_install_ex(dcc_qnx_mem_ops(), target, replacement, expected, relocation, literal, 1, NULL);
}
