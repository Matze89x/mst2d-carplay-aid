/* Host test (hosted libc, no radio): the two hook layers of beta.17 against a fake memory.
 *
 *  - the GOT slot hook (src/got_hook.c): the stub and slot checks, every kind of slot content, the refusals and their step codes;
 *  - the code patch (src/runtime_hook.c): the W^X sequence (never writable AND executable at once), the clone of a page whose write permission
 *    is refused, every failing step with its errno, the trampoline words of all three hooked functions (Setup's PC-relative literal included);
 *  - the helper that finds the literal of a PC-relative load (the bug of beta.15/16: it read a branch word, not 0x10c28);
 *  - if a path to the real libAirPlay.so of P0879D is given as argument: the table of offsets, stub words and slots against the real file,
 *    in both states a loader can leave the slots in.
 * It proves the logic, not that the radio's QNX accepts the calls: that is what the diagnosis counters of the next car test will show. */
#include "../src/airplay_target.c"   /* brings dcc_qnx.h: no system headers here, they clash with its QNX types */
#include "../src/got_hook.c"
#include "../src/runtime_hook.c"
#include "../../video/src/dcc_arm32_hook.c"

extern void _exit(int);
static void out(const char *s) { size_t n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

static int fake_errno;
int *__get_errno_ptr(void) { return &fake_errno; }

/* ---- a fake library image: 256 KB, page aligned, with the three functions, their stubs and slots ---- */
#define LIB_SIZE 0x40000u
static uint8_t lib[LIB_SIZE] __attribute__((aligned(4096)));
static uint32_t *W(uint32_t offset) { return (uint32_t *)(lib + offset); }

static void lib_fill(void)
{
    const struct dcc_got_target *t = dcc_airplay_got_targets();
    unsigned i;
    memset(lib, 0, sizeof(lib));
    for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i) {
        W(t[i].function)[0] = dcc_airplay_hook_prologue(i)[0];
        W(t[i].function)[1] = dcc_airplay_hook_prologue(i)[1];
        W(t[i].stub)[0] = t[i].stub_words[0]; W(t[i].stub)[1] = t[i].stub_words[1]; W(t[i].stub)[2] = t[i].stub_words[2];
        *W(t[i].slot) = (uint32_t)(uintptr_t)lib + DCC_AIRPLAY_PLT_RESOLVER;   /* what lazy binding leaves: the rebased PLT resolver */
    }
    *W(0x17548u) = 0xea000042u;   /* the branch word that beta.15/16 read as Setup's literal */
    *W(0x1754cu) = DCC_AIRPLAY_SETUP_LITERAL;
}

/* ---- fake memory operations that play the rules of the radio ---- */
struct fake {
    int refuse_map, refuse_exec, refuse_rwx, refuse_text_write, refuse_fixed, refuse_final_exec, refuse_icache, refuse_data_write;
    int err;                    /* errno reported for a refusal */
    int rwx_requested;          /* a call asked for writable AND executable */
    int clones, maps, protects, syncs, unmaps;
    int last_error_value;
    uint8_t *pool_next;
    uint8_t *tramp_page;
};
static struct fake fk;
static uint8_t pool[16 * 4096] __attribute__((aligned(4096)));

static int in_lib(const void *address) { return (const uint8_t *)address >= lib && (const uint8_t *)address < lib + LIB_SIZE; }

static void *f_map(void *at, size_t length, int writable, int fixed)
{
    (void)writable;
    ++fk.maps;
    if (fixed) {
        if (fk.refuse_fixed) { fk.last_error_value = fk.err; return NULL; }
        ++fk.clones;
        memset(at, 0, length);   /* a real MAP_FIXED anonymous page replaces the content with zeros */
        return at;
    }
    if (fk.refuse_map) { fk.last_error_value = fk.err; return NULL; }
    if (!fk.pool_next) fk.pool_next = pool;
    fk.tramp_page = fk.pool_next;
    fk.pool_next += 4096;
    return fk.tramp_page;
}

static int f_protect(void *address, size_t length, int writable, int executable)
{
    (void)length;
    ++fk.protects;
    if (writable && executable) {
        fk.rwx_requested = 1;
        if (fk.refuse_rwx) { fk.last_error_value = fk.err; return -1; }
    }
    if (!writable && executable && fk.refuse_exec && !in_lib(address)) { fk.last_error_value = fk.err; return -1; }
    if (!writable && executable && fk.refuse_final_exec && in_lib(address)) { fk.last_error_value = fk.err; return -1; }
    if (writable && !executable && in_lib(address) && ((uintptr_t)address - (uintptr_t)lib) < 0x27000u && fk.refuse_text_write) { fk.last_error_value = fk.err; return -1; }
    if (writable && !executable && in_lib(address) && ((uintptr_t)address - (uintptr_t)lib) >= 0x27000u && fk.refuse_data_write) { fk.last_error_value = fk.err; return -1; }
    return 0;
}

static int f_sync(void *address, size_t length) { (void)address; (void)length; ++fk.syncs; if (fk.refuse_icache) { fk.last_error_value = fk.err; return -1; } return 0; }
static int f_unmap(void *address, size_t length) { (void)address; (void)length; ++fk.unmaps; return 0; }
static int f_error(void) { return fk.last_error_value; }
static const struct dcc_mem_ops fake_ops = {f_map, f_protect, f_sync, f_unmap, f_error};

static void fake_reset(void)
{
    memset(&fk, 0, sizeof(fk));
    fk.err = 13;   /* EACCES */
    lib_fill();
}

#define REPLACEMENT ((void *)0x00123450u)

static void test_literal_helper(void)
{
    CHECK(dcc_arm32_ldr_literal_address(0x165e4u, 0xe59f4f60u) == 0x1754cu, "Setup: the literal of 'ldr r4,[pc,#0xf60]' at 0x165e4 is at 0x1754c (not 0x17548)");
    CHECK(dcc_arm32_ldr_literal_address(0x1000u, 0xe51f2010u) == 0x1000u + 8u - 0x10u, "negative offset (U bit clear)");
    CHECK(dcc_arm32_ldr_literal_address(0x1000u, 0xe24dd04cu) == 0, "not a load: 0");
    CHECK(dcc_arm32_ldr_literal_address(0x1000u, 0xe5920000u) == 0, "ldr from a register other than pc: 0");
    CHECK(dcc_arm32_ldr_literal_address(0x1000u, 0xe59f4f60u) != 0x1000u + 8u + 0xf5cu, "no off-by-4 (pc is address + 8)");
}

static void test_got(void)
{
    const struct dcc_got_target *t = dcc_airplay_got_targets();
    struct dcc_got_result r;
    uint32_t base = (uint32_t)(uintptr_t)lib;
    unsigned i;

    /* decoded slots equal the relocation entries of the real library (readelf -rW) */
    CHECK(t[0].slot == 0x2764cu && t[1].slot == 0x27270u && t[2].slot == 0x27320u && t[3].slot == 0x2771cu, "table: slot offsets of the real R_ARM_JUMP_SLOT entries");
    CHECK(t[0].function == 0xffacu && t[1].function == 0x165e0u && t[2].function == 0x15cb8u && t[3].function == 0xc7c8u, "table: function offsets");
    CHECK(DCC_AIRPLAY_HOOK_COUNT == 4u && DCC_AIRPLAY_REQUIRED_HOOKS == 3u, "four hooks, three of them required");

    for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i) {
        fake_reset();
        CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[i], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == 0 && r.step == 0 && r.kind == 1,
              "unresolved (lazy) slot: installed, kind 1");
        CHECK(*W(t[i].slot) == (uint32_t)(uintptr_t)REPLACEMENT, "the slot holds the replacement");
        CHECK(fk.protects == 1 && !fk.rwx_requested, "one protect call for the slot's page, never executable");
        CHECK(dcc_got_hook_holds((uintptr_t)lib, &t[i], REPLACEMENT) == 1, "holds: yes");
        *W(t[i].slot) = 0;
        CHECK(dcc_got_hook_holds((uintptr_t)lib, &t[i], REPLACEMENT) == 0, "holds: no after a change");
        CHECK(dcc_got_hook_restore((uintptr_t)lib, &t[i], REPLACEMENT) == 0 && *W(t[i].slot) == (uint32_t)(uintptr_t)REPLACEMENT, "restore writes it again");
    }

    fake_reset(); *W(t[1].slot) = base + t[1].function;
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[1], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == 0 && r.kind == 2, "slot already bound to the stock function: kind 2");
    fake_reset(); *W(t[1].slot) = (uint32_t)(uintptr_t)REPLACEMENT;
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[1], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == 0 && r.kind == 3 && fk.protects == 0, "slot already ours: kind 3, nothing written");
    fake_reset(); *W(t[1].slot) = base + 0x1234u;
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[1], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == 0 && r.kind == 4, "slot points elsewhere inside the library: kind 4");
    fake_reset(); *W(t[1].slot) = DCC_AIRPLAY_PLT_RESOLVER;   /* the file value: relocations not applied yet */
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[1], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1 && r.step == 5 && r.value == DCC_AIRPLAY_PLT_RESOLVER,
          "unrelocated slot (0x7908): refused, step 5, the value is reported");
    CHECK(*W(t[1].slot) == DCC_AIRPLAY_PLT_RESOLVER, "refusal leaves the slot untouched");
    fake_reset(); *W(t[1].slot) = 0x12345678u;
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[1], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1 && r.step == 5 && r.value == 0x12345678u, "slot points outside the library: refused, step 5");

    for (i = 0; i < 3u; ++i) {
        fake_reset(); W(t[0].stub)[i] ^= 0x100u;
        CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[0], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1 && r.step == 1u + i && r.value == (t[0].stub_words[i] ^ 0x100u),
              "a stub word differs: step 1..3 with the word found");
        CHECK(*W(t[0].slot) == base + DCC_AIRPLAY_PLT_RESOLVER, "no write after a failed stub check");
    }
    {
        struct dcc_got_target wrong = t[0];
        fake_reset(); wrong.slot += 4u;
        CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &wrong, REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1 && r.step == 4 && r.value == t[0].slot,
              "the stub decodes to another slot than the table says: step 4 with the decoded offset");
    }
    fake_reset(); fk.refuse_data_write = 1; fk.err = 1;
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[2], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1 && r.step == 6 && r.err == 1, "write permission for the slot's page refused: step 6 with errno");
    CHECK(*W(t[2].slot) == base + DCC_AIRPLAY_PLT_RESOLVER, "no store after a refusal (no crash on a read-only page)");
    fake_reset();
    CHECK(dcc_got_hook_install(NULL, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[0], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1, "no ops table: refused");
    CHECK(dcc_got_hook_install(&fake_ops, 0, DCC_AIRPLAY_TEXT_SIZE, &t[0], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == -1, "no base: refused");
    CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[0], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, NULL) == 0, "no result pointer: still works");
}

static void test_patch(void)
{
    struct dcc_hook_diag d;
    uint32_t *target, *trampoline;
    uint32_t original[2];
    unsigned i;
    const struct dcc_got_target *t = dcc_airplay_got_targets();

    /* all three functions, the normal case with W^X enforced */
    for (i = 0; i < 3u; ++i) {
        const uint32_t *expected = dcc_airplay_hook_prologue(i);
        enum dcc_arm32_relocation rel = i == 1u ? DCC_ARM32_RELOCATE_LDR_R4_LITERAL : DCC_ARM32_COPY_TWO;
        uint32_t literal = i == 1u ? *W(dcc_arm32_ldr_literal_address(t[1].function + 4u, expected[1])) : 0;
        fake_reset(); fk.refuse_rwx = 1;
        target = W(t[i].function);
        original[0] = target[0]; original[1] = target[1];
        trampoline = (uint32_t *)dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, expected, rel, literal, 1, &d);
        CHECK(trampoline != NULL && d.step == 0 && d.flags == 0, "patch with RWX refused: installed (it never asks for RWX)");
        CHECK(!fk.rwx_requested, "never writable and executable at once");
        CHECK(target[0] == 0xe51ff004u && target[1] == (uint32_t)(uintptr_t)REPLACEMENT, "target patched: ldr pc,[pc,#-4] ; .word replacement");
        if (i != 1u) {
            CHECK(trampoline[0] == original[0] && trampoline[1] == original[1] && trampoline[2] == 0xe51ff004u && trampoline[3] == (uint32_t)(uintptr_t)target + 8u,
                  "trampoline: the two original words, then a jump to target + 8");
        } else {
            CHECK(trampoline[0] == original[0] && trampoline[1] == 0xe59f4004u && trampoline[2] == 0xe59ff004u && trampoline[4] == DCC_AIRPLAY_SETUP_LITERAL &&
                  trampoline[5] == (uint32_t)(uintptr_t)target + 8u,
                  "Setup trampoline: push, ldr r4 <- 0x10c28 (the correct literal), jump to target + 8");
        }
        CHECK(fk.syncs >= 2, "instruction cache made consistent");
    }

    /* the page-crossing patch is refused */
    fake_reset();
    target = W(0xffcu);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, (const uint32_t[2]){0, 0}, DCC_ARM32_COPY_TWO, 0, 1, &d) == NULL && d.step == 2, "an 8-byte patch across a page boundary: refused, step 2");

    /* wrong prologue */
    fake_reset();
    target = W(t[0].function);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(2), DCC_ARM32_COPY_TWO, 0, 1, &d) == NULL && d.step == 1, "prologue differs: step 1");
    CHECK(target[0] == dcc_airplay_hook_prologue(0)[0] && fk.maps == 0, "nothing mapped, nothing patched");

    /* trampoline page: no memory */
    fake_reset(); fk.refuse_map = 1; fk.err = 12;
    target = W(t[0].function);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d) == NULL && d.step == 3 && d.err == 12, "no page for the trampoline: step 3 with errno");
    CHECK(target[0] == dcc_airplay_hook_prologue(0)[0], "target untouched");

    /* trampoline page cannot become executable: RWX fallback, then nothing */
    fake_reset(); fk.refuse_exec = 1; fk.err = 13;
    target = W(t[0].function);
    trampoline = (uint32_t *)dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d);
    CHECK(trampoline != NULL && d.step == 0 && (d.flags & DCC_HOOK_FLAG_RWX), "RX refused for the trampoline, RWX allowed: installed, flag RWX");
    fake_reset(); fk.refuse_exec = 1; fk.refuse_rwx = 1; fk.err = 13;
    target = W(t[0].function);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d) == NULL && d.step == 4 && fk.unmaps == 1, "trampoline page cannot be executable at all: step 4, page given back");
    CHECK(target[0] == dcc_airplay_hook_prologue(0)[0], "target untouched");

    /* write permission on the library page refused */
    fake_reset(); fk.refuse_text_write = 1; fk.err = 13;
    target = W(t[0].function);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 0, &d) == NULL && d.step == 5 && d.err == 13, "write permission refused, clone not allowed: step 5 with errno");
    CHECK(target[0] == dcc_airplay_hook_prologue(0)[0] && fk.clones == 0, "target untouched");
    fake_reset(); fk.refuse_text_write = 1; fk.err = 13;
    target = W(t[0].function);
    {
        const uint32_t neighbour = 0xcafe0001u;
        *W((t[0].function & ~0xfffu) + 0x10u) = neighbour;
        trampoline = (uint32_t *)dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d);
        CHECK(trampoline != NULL && d.step == 0 && (d.flags & DCC_HOOK_FLAG_CLONED) && d.err == 13 && fk.clones == 1, "write permission refused, clone allowed: installed on a private copy, flag CLONED, the refusal's errno kept");
        CHECK(target[0] == 0xe51ff004u && target[1] == (uint32_t)(uintptr_t)REPLACEMENT, "patched on the clone");
        CHECK(*W((t[0].function & ~0xfffu) + 0x10u) == neighbour, "the rest of the page is preserved byte for byte (the fake zeroes the page on a fixed map)");
        CHECK(!fk.rwx_requested, "clone path: still never writable and executable at once");
    }
    fake_reset(); fk.refuse_text_write = 1; fk.refuse_fixed = 1; fk.err = 22;
    target = W(t[0].function);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d) == NULL && d.step == 5 && d.err == 22, "clone refused too: step 5 with the clone's errno");

    /* the page cannot be made executable again after the patch */
    fake_reset(); fk.refuse_final_exec = 1; fk.err = 13;
    target = W(t[0].function);
    trampoline = (uint32_t *)dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d);
    CHECK(trampoline != NULL && d.step == 0, "page back to RX refused, RWX allowed: installed");
    fake_reset(); fk.refuse_final_exec = 1; fk.refuse_rwx = 1; fk.err = 13;
    target = W(t[0].function);
    trampoline = (uint32_t *)dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d);
    CHECK(trampoline != NULL && d.step == 6 && d.err == 13, "page cannot be executable again: step 6, but the trampoline is returned (the patch is in, never hide it)");

    /* instruction cache failures are reported, not fatal */
    fake_reset(); fk.refuse_icache = 1; fk.err = 22;
    target = W(t[0].function);
    trampoline = (uint32_t *)dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d);
    CHECK(trampoline != NULL && d.step == 0 && (d.flags & DCC_HOOK_FLAG_ICACHE) && d.sync_err == 22, "instruction-cache call fails: installed, flag ICACHE, errno kept");

    /* no diag pointer, bad arguments */
    fake_reset();
    target = W(t[0].function);
    CHECK(dcc_runtime_hook_install_ex(&fake_ops, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, NULL) != NULL, "no diag pointer: still works");
    CHECK(dcc_runtime_hook_install_ex(NULL, target, REPLACEMENT, dcc_airplay_hook_prologue(0), DCC_ARM32_COPY_TWO, 0, 1, &d) == NULL && d.step == 1, "no ops: refused");
    CHECK(dcc_qnx_mem_ops() != NULL && dcc_qnx_mem_ops()->map_anon != NULL && dcc_qnx_mem_ops()->last_error != NULL, "the radio's table exists");
}

/* The real libAirPlay.so of P0879D: load it like the radio does and run the checks of both layers against it. */
static int load_real(const char *path)
{
    static uint8_t file[0x40000];
    int fd = open(path, O_RDONLY);
    ssize_t n;
    uint32_t phoff, i, phnum;
    if (fd < 0) return -1;
    n = read(fd, file, sizeof(file));
    close(fd);
    if (n < 0x100 || memcmp(file, "\x7f""ELF", 4)) return -1;
    memset(lib, 0, sizeof(lib));
    memcpy(&phoff, file + 0x1c, 4);
    phnum = (uint32_t)file[0x2c] | ((uint32_t)file[0x2d] << 8);
    for (i = 0; i < phnum; ++i) {
        uint32_t ph[8];
        memcpy(ph, file + phoff + i * 32u, 32);
        if (ph[0] == 1u && ph[1] + ph[4] <= (uint32_t)n && ph[2] + ph[4] <= LIB_SIZE) memcpy(lib + ph[2], file + ph[1], ph[4]);
    }
    return 0;
}

static void test_real(const char *path)
{
    const struct dcc_got_target *t = dcc_airplay_got_targets();
    struct dcc_got_result r;
    uint32_t base = (uint32_t)(uintptr_t)lib;
    unsigned i, state;
    if (!path || load_real(path)) { out("real libAirPlay.so: not given, SKIPPED\n"); return; }
    for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i) {
        CHECK(*W(t[i].function) == dcc_airplay_hook_prologue(i)[0] && W(t[i].function)[1] == dcc_airplay_hook_prologue(i)[1], "real file: prologue words of the function");
        CHECK(W(t[i].stub)[0] == t[i].stub_words[0] && W(t[i].stub)[1] == t[i].stub_words[1] && W(t[i].stub)[2] == t[i].stub_words[2], "real file: PLT stub words");
        CHECK(*W(t[i].slot) == DCC_AIRPLAY_PLT_RESOLVER, "real file: the slot starts as the PLT resolver (0x7908)");
    }
    CHECK(*W(dcc_arm32_ldr_literal_address(t[1].function + 4u, dcc_airplay_hook_prologue(1)[1])) == DCC_AIRPLAY_SETUP_LITERAL, "real file: the literal of Setup's PC-relative load is 0x10c28");
    CHECK(*W(0x17548u) != DCC_AIRPLAY_SETUP_LITERAL, "real file: the word beta.15/16 read (0x17548) is not the literal");
    {   /* AirPlayReceiverSessionSendCommand: called, not hooked */
        struct dcc_airplay_hook_target tg;
        memset(&tg, 0, sizeof(tg));
        tg.base = (uintptr_t)lib;
        CHECK(dcc_airplay_sendcommand_ok(&tg, lib + DCC_AIRPLAY_SENDCOMMAND_OFFSET) == 1, "real file: SendCommand at 0x17a18 starts with push {r4-fp,lr} ; mov r8,r2");
        CHECK(dcc_airplay_sendcommand_ok(&tg, lib + DCC_AIRPLAY_SENDCOMMAND_OFFSET + 4u) == 0, "SendCommand: another address is refused");
        CHECK(dcc_airplay_sendcommand_ok(&tg, NULL) == 0 && dcc_airplay_sendcommand_ok(NULL, lib) == 0, "SendCommand: NULL arguments refused");
        tg.base = (uintptr_t)lib + 4u;
        CHECK(dcc_airplay_sendcommand_ok(&tg, lib + DCC_AIRPLAY_SENDCOMMAND_OFFSET) == 0, "SendCommand: wrong base refused");
    }
    for (state = 0; state < 2u; ++state) {   /* state 0: lazy loader (rebased resolver), state 1: slots bound to the stock functions */
        for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i) *W(t[i].slot) = base + (state ? t[i].function : DCC_AIRPLAY_PLT_RESOLVER);
        for (i = 0; i < DCC_AIRPLAY_HOOK_COUNT; ++i) {
            memset(&fk, 0, sizeof(fk)); fk.err = 13;
            CHECK(dcc_got_hook_install(&fake_ops, (uintptr_t)lib, DCC_AIRPLAY_TEXT_SIZE, &t[i], REPLACEMENT, DCC_AIRPLAY_PLT_RESOLVER, &r) == 0 && r.kind == (state ? 2u : 1u),
                  "real file: GOT hook accepted in both loader states");
        }
    }
}

int main(int argc, char **argv)
{
    test_literal_helper();
    test_got();
    test_patch();
    test_real(argc > 1 ? argv[1] : NULL);
    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "HOOK HOST TEST FAILED\n" : "HOOK HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
