/* Host test (hosted libc, no radio): the fifth hook of beta.25, AirPlayReceiverSessionSetNightMode, in the slot of the CarPlay PROGRAM (not of libAirPlay.so).
 *
 *  - dcc_airplay_night_resolve(): the checks and the reason codes, against a fake dlsym over two buffers (the library and the program);
 *  - the GOT hook with the program's image as base: the stub and slot checks of dcc_got_hook_install() for this stub, every state the slot can be in
 *    (unbound, bound to the stock function of ANOTHER module, already ours, something else), the refusals, holds/restore;
 *  - dcc_night.h: the value that reaches the logic through a call of the radio (dcc_night_call): flag from the register, change detection, the same decisions
 *    for the controller as the value of /info;
 *  - with the paths of the real files as arguments (bin/CarPlay and lib/libAirPlay.so of P0879D): the table (stub words, slot, anchor words, prologue words)
 *    against the real bytes, and the whole chain on the real images in both loader states.
 * It proves the logic, not that the radio's QNX accepts the calls: the diagnosis counters of the next test drive show that. */
#include "../src/airplay_target.c"   /* brings dcc_qnx.h: no system headers here, they clash with its QNX types */
#include "../src/got_hook.c"
#include "../include/dcc_night.h"

extern void _exit(int);
static void out(const char *s) { size_t n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int same(const char *a, const char *b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

static int fake_errno;
int *__get_errno_ptr(void) { return &fake_errno; }

#define LIB_SIZE 0x40000u
#define CAR_SIZE 0xa0000u            /* the program: first segment 0x9bea0, data up to 0x9d9c4 */
#define CAR_SLOT 0x0009d9c0u
#define CAR_STUB 0x00007adcu
static uint8_t lib[LIB_SIZE] __attribute__((aligned(4096)));
static uint8_t car[CAR_SIZE] __attribute__((aligned(4096)));
static uint32_t *LW(uint32_t offset) { return (uint32_t *)(lib + offset); }
static uint32_t *CW(uint32_t offset) { return (uint32_t *)(car + offset); }
static uint32_t lib32(void) { return (uint32_t)(uintptr_t)lib; }
static uint32_t car32(void) { return (uint32_t)(uintptr_t)car; }

static const char anchor_name[] = "_Z22Callback_SessionFailedP28AirPlayReceiverServerPrivateiPv";
static int blind_default, blind_main, missing_night, missing_anchor;
static uint32_t shift_night;      /* dlsym finds SetNightMode this many bytes too far */

void *dlopen(const char *path, int flags)
{
    (void)flags;
    if (!path) return (void *)10;
    return same(path, "libAirPlay.so") ? (void *)11 : NULL;
}

void *dlsym(void *handle, const char *name)
{
    if (handle == RTLD_DEFAULT && blind_default) return NULL;
    if (handle == (void *)10 && blind_main) return NULL;
    if (same(name, "AirPlayReceiverSessionSetNightMode") && !missing_night) return lib + DCC_AIRPLAY_NIGHT_OFFSET + shift_night;
    if (same(name, anchor_name) && !missing_anchor) return car + DCC_CARPLAY_ANCHOR_OFFSET;
    return NULL;
}

static void fill(void)
{
    memset(lib, 0, sizeof(lib));
    memset(car, 0, sizeof(car));
    LW(DCC_AIRPLAY_NIGHT_OFFSET)[0] = 0xe92d4ff0u; LW(DCC_AIRPLAY_NIGHT_OFFSET)[1] = 0xe24dd01cu;   /* push {r4-fp,lr} ; sub sp,sp,#28 */
    CW(DCC_CARPLAY_ANCHOR_OFFSET)[0] = 0xe92d4010u; CW(DCC_CARPLAY_ANCHOR_OFFSET)[1] = 0xe24dd020u;   /* push {r4,lr} ; sub sp,sp,#32 */
    CW(CAR_STUB)[0] = 0xe28fc600u; CW(CAR_STUB)[1] = 0xe28cca95u; CW(CAR_STUB)[2] = 0xe5bcfedcu;
    *CW(CAR_SLOT) = car32() + DCC_CARPLAY_PLT_RESOLVER;   /* an unbound slot: the program's PLT0 */
    blind_default = blind_main = missing_night = missing_anchor = 0;
    shift_night = 0;
}

/* fake memory operations: only the call that opens the slot's page for writing */
static int refuse_protect, protects, rwx, last_err;
static void *f_map(void *at, size_t length, int writable, int fixed) { (void)at; (void)length; (void)writable; (void)fixed; return NULL; }
static int f_protect(void *address, size_t length, int writable, int executable)
{
    (void)address; (void)length;
    ++protects;
    if (writable && executable) rwx = 1;
    if (refuse_protect) { last_err = 13; return -1; }
    return 0;
}
static int f_sync(void *address, size_t length) { (void)address; (void)length; return 0; }
static int f_unmap(void *address, size_t length) { (void)address; (void)length; return 0; }
static int f_error(void) { return last_err; }
static const struct dcc_mem_ops fake_ops = {f_map, f_protect, f_sync, f_unmap, f_error};
#define REPLACEMENT ((void *)0x00123450u)

static void test_resolve(void)
{
    struct dcc_airplay_hook_target tg;
    struct dcc_night_hook_target n;
    struct dcc_night_resolve_info info;

    memset(&tg, 0, sizeof(tg));
    tg.base = (uintptr_t)lib;
    fill();
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == 0 && info.code == 0, "complete images: accepted");
    CHECK(n.image == (uintptr_t)car && n.stock == lib + 0x17e84u, "the image of the program is derived from the exported function, the stock function is the library's");
    CHECK(n.got.slot == 0x9d9c0u && n.got.stub == 0x7adcu && n.got.stub_words[0] == 0xe28fc600u && n.got.stub_words[1] == 0xe28cca95u && n.got.stub_words[2] == 0xe5bcfedcu,
          "the table: stub 0x7adc, slot 0x9d9c0 (0x19d9c0 in the program), the three stub words");
    CHECK(n.got.function == (uint32_t)((uintptr_t)lib + 0x17e84u - (uintptr_t)car), "function = stock address minus image (modulo 2^32): the slot content check works across two modules");
    CHECK(DCC_NIGHT_HOOK_INDEX == 4u && (1u << DCC_NIGHT_HOOK_INDEX) == 16u && ((1u << DCC_NIGHT_HOOK_INDEX) & 15u) == 0, "bit 16: the four bits 1, 2, 4, 8 of the other hooks stay as they are");
    CHECK(dcc_airplay_night_resolve(&tg, &n, NULL) == 0, "no info pointer: still works");

    fill(); blind_default = 1;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == 0, "RTLD_DEFAULT blind: found through the main program handle");
    fill(); blind_default = blind_main = 1;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 5, "both blind: the library's function is found by name, the program's is not (no library to ask): code 5");

    fill();
    CHECK(dcc_airplay_night_resolve(NULL, &n, &info) == -1 && info.code == 1, "no target: code 1");
    tg.base = 0;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 1 && n.image == 0, "no library base: code 1, result cleared");
    tg.base = (uintptr_t)lib;
    CHECK(dcc_airplay_night_resolve(&tg, NULL, &info) == -1 && info.code == 1, "no result pointer: refused");

    fill(); missing_night = 1;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 2 && n.stock == NULL && n.got.slot == 0, "SetNightMode not found: code 2, nothing left in the result");
    fill(); shift_night = 16;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == 0 && info.code == 0 && info.delta == 16u && n.stock == (void *)(lib + DCC_AIRPLAY_NIGHT_OFFSET), "the name is found 16 bytes elsewhere (in the car: the stub of the program): the library's own address is taken");
    fill(); shift_night = 16; LW(DCC_AIRPLAY_NIGHT_OFFSET)[1] = 0xdeadbeefu;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 4 && n.stock == NULL, "and refused when the words there differ");
    fill(); LW(DCC_AIRPLAY_NIGHT_OFFSET)[1] = 0xdeadbeefu;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 4 && info.word0 == 0xe92d4ff0u && info.word1 == 0xdeadbeefu, "its words differ: code 4, the words found are reported");
    fill(); missing_anchor = 1;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 5, "exported function of the program not found: code 5");
    fill(); CW(DCC_CARPLAY_ANCHOR_OFFSET)[0] = 0xe1a00000u;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == -1 && info.code == 6 && info.word0 == 0xe1a00000u && info.word1 == 0xe24dd020u && n.image == 0, "its words differ: code 6");
}

static void test_install(void)
{
    struct dcc_airplay_hook_target tg;
    struct dcc_night_hook_target n;
    struct dcc_night_resolve_info info;
    struct dcc_got_result r;
    uint32_t stock;

    memset(&tg, 0, sizeof(tg));
    tg.base = (uintptr_t)lib;
    fill();
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == 0, "setup: resolved");
    stock = lib32() + 0x17e84u;

    /* an unbound slot (the loader is lazy): the program's PLT0 */
    protects = rwx = refuse_protect = 0;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == 0 && r.step == 0 && r.kind == 1, "unbound slot: installed, kind 1");
    CHECK(*CW(CAR_SLOT) == (uint32_t)(uintptr_t)REPLACEMENT && protects == 1 && !rwx, "the slot holds the replacement; one protect call, never executable");
    CHECK(dcc_got_hook_holds(n.image, &n.got, REPLACEMENT) == 1, "holds: yes");
    *CW(CAR_SLOT) = 0;
    CHECK(dcc_got_hook_holds(n.image, &n.got, REPLACEMENT) == 0, "holds: no after a change");
    CHECK(dcc_got_hook_restore(n.image, &n.got, REPLACEMENT) == 0 && *CW(CAR_SLOT) == (uint32_t)(uintptr_t)REPLACEMENT, "restore writes it again");

    /* the slot is bound to the stock function, which lives in ANOTHER module (the library) */
    *CW(CAR_SLOT) = stock;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == 0 && r.kind == 2 && *CW(CAR_SLOT) == (uint32_t)(uintptr_t)REPLACEMENT,
          "slot bound to the stock function in libAirPlay.so: installed, kind 2");
    *CW(CAR_SLOT) = (uint32_t)(uintptr_t)REPLACEMENT; protects = 0;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == 0 && r.kind == 3 && protects == 0, "already ours: kind 3, nothing written");
    *CW(CAR_SLOT) = car32() + 0x7698u;   /* another PLT stub of the program */
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == 0 && r.kind == 4, "a stub of the program itself: accepted as kind 4");
    *CW(CAR_SLOT) = 0x00001234u;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == -1 && r.step == 5 && r.value == 0x1234u, "an unexpected content: step 5, nothing written");
    CHECK(*CW(CAR_SLOT) == 0x1234u, "and the slot is left as it was");

    *CW(CAR_SLOT) = car32() + DCC_CARPLAY_PLT_RESOLVER;
    CW(CAR_STUB)[1] = 0xe28cca96u;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == -1 && r.step == 2 && r.value == 0xe28cca96u, "a stub word differs: step 2");
    CW(CAR_STUB)[1] = 0xe28cca95u; CW(CAR_STUB)[0] = 0;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == -1 && r.step == 1, "stub word 0 differs: step 1");
    CW(CAR_STUB)[0] = 0xe28fc600u;

    refuse_protect = 1;
    CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == -1 && r.step == 6 && r.err == 13u, "write permission refused: step 6 with errno");
    CHECK(*CW(CAR_SLOT) == car32() + DCC_CARPLAY_PLT_RESOLVER, "and the slot is untouched");
    refuse_protect = 0;
}

static void test_night_logic(void)
{
    struct dcc_night n;
    dcc_night_init(&n);
    CHECK(dcc_night_flag(0) == 0 && dcc_night_flag(1) == 1 && dcc_night_flag(0xffu) == 1 && dcc_night_flag(0x100u) == 0 && dcc_night_flag(0xabcd0001u) == 1 && dcc_night_flag(0xabcd0000u) == 0,
          "only the low byte of the register is the Boolean");
    CHECK(dcc_night_call(&n, 1) == 0 && n.known && n.value == 1 && n.calls == 1 && n.seen == 0 && n.changes == 0, "the first call: value known, no change, counted as a call and not as a /info answer");
    dcc_night_begin(&n);
    CHECK(dcc_night_step(&n, 1000, 1), "a call before the session: the value is sent when the session starts");
    dcc_night_sent(&n, 1000, 1, 0); dcc_night_done(&n, 0);
    CHECK(!dcc_night_step(&n, 1100, 1), "accepted: rest");
    CHECK(dcc_night_call(&n, 1) == 0 && !dcc_night_step(&n, 1200, 1), "the same value again: nothing");
    CHECK(dcc_night_call(&n, 0) == 1 && n.changes == 1 && n.value == 0 && dcc_night_step(&n, 1200, 1), "day: a change, sent at the next step (no waiting for /info)");
    dcc_night_sent(&n, 1200, 0, 0);
    CHECK(dcc_night_call(&n, 1) == 1 && !dcc_night_step(&n, 1300, 0) && dcc_night_step(&n, 1300, 1), "night again while day is in flight: the new value is due, sent only when the caller says it is ready");
    CHECK(dcc_night_observe(&n, 1) == 0 && n.seen == 1 && n.calls == 4, "/info showing the same value: no change; the two counters are separate");
    CHECK(dcc_night_observe(&n, 0) == 1 && dcc_night_call(&n, 0) == 0, "both ways share one value: after /info said day a call with day is no change");
    CHECK(dcc_night_call(NULL, 1) == 0, "NULL: no crash");
    dcc_night_init(&n);
    dcc_night_begin(&n);
    dcc_night_call(&n, 1); dcc_night_sent(&n, 0, 1, -1);
    CHECK(n.refused == 1 && !n.sent_valid, "a refusal of SendCommand for a value that came with a call is retried like any other");
    CHECK(dcc_night_step(&n, DCC_NIGHT_RETRY_MS, 1), "retry after the retry time");
}

/* ---- the real files of P0879D ---- */
static int load_elf(const char *path, uint8_t *image, uint32_t image_size, uint32_t vaddr_base)
{
    static uint8_t file[0xa0000];
    int fd = open(path, O_RDONLY);
    ssize_t n;
    uint32_t phoff, i, phnum;
    if (fd < 0) return -1;
    n = read(fd, file, sizeof(file));
    close(fd);
    if (n < 0x100 || memcmp(file, "\x7f""ELF", 4)) return -1;
    memset(image, 0, image_size);
    memcpy(&phoff, file + 0x1c, 4);
    phnum = (uint32_t)file[0x2c] | ((uint32_t)file[0x2d] << 8);
    for (i = 0; i < phnum; ++i) {
        uint32_t ph[8];
        memcpy(ph, file + phoff + i * 32u, 32);
        if (ph[0] == 1u && ph[1] + ph[4] <= (uint32_t)n && ph[2] - vaddr_base + ph[4] <= image_size) memcpy(image + (ph[2] - vaddr_base), file + ph[1], ph[4]);
    }
    return 0;
}

static void test_real(const char *car_path, const char *lib_path)
{
    struct dcc_airplay_hook_target tg;
    struct dcc_night_hook_target n;
    struct dcc_night_resolve_info info;
    struct dcc_got_result r;
    unsigned state;
    if (!car_path || !lib_path || load_elf(car_path, car, CAR_SIZE, 0x100000u) || load_elf(lib_path, lib, LIB_SIZE, 0)) {
        out("real bin/CarPlay and libAirPlay.so: not given, SKIPPED\n");
        return;
    }
    blind_default = blind_main = missing_night = missing_anchor = 0; shift_night = 0;
    memset(&tg, 0, sizeof(tg));
    tg.base = (uintptr_t)lib;
    CHECK(LW(DCC_AIRPLAY_NIGHT_OFFSET)[0] == 0xe92d4ff0u && LW(DCC_AIRPLAY_NIGHT_OFFSET)[1] == 0xe24dd01cu, "real file: the words of AirPlayReceiverSessionSetNightMode at 0x17e84");
    CHECK(CW(DCC_CARPLAY_ANCHOR_OFFSET)[0] == 0xe92d4010u && CW(DCC_CARPLAY_ANCHOR_OFFSET)[1] == 0xe24dd020u, "real file: the words of the exported function of the program");
    CHECK(CW(CAR_STUB)[0] == 0xe28fc600u && CW(CAR_STUB)[1] == 0xe28cca95u && CW(CAR_STUB)[2] == 0xe5bcfedcu, "real file: the three words of the PLT stub at 0x107adc");
    CHECK(*CW(CAR_SLOT) == 0x00107684u, "real file: the slot 0x19d9c0 starts as the program's PLT0 (0x107684)");
    shift_night = car32() + CAR_STUB - (lib32() + DCC_AIRPLAY_NIGHT_OFFSET);   /* what the lookup gave in the car: the stub of the program */
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == 0 && info.code == 0 && n.stock == (void *)(lib + DCC_AIRPLAY_NIGHT_OFFSET), "real files, the name found at the stub: the function of the library is taken");
    shift_night = 0;
    CHECK(dcc_airplay_night_resolve(&tg, &n, &info) == 0 && info.code == 0, "real files: the whole check passes");
    for (state = 0; state < 2u; ++state) {   /* 0 = lazy loader (PLT0 rebased to the program's address), 1 = slot bound to the stock function of the library */
        *CW(CAR_SLOT) = state ? lib32() + 0x17e84u : car32() + DCC_CARPLAY_PLT_RESOLVER;
        CHECK(dcc_got_hook_install(&fake_ops, n.image, DCC_CARPLAY_TEXT_SIZE, &n.got, REPLACEMENT, DCC_CARPLAY_PLT_RESOLVER, &r) == 0 && r.kind == (state ? 2u : 1u),
              "real files: the GOT hook is accepted in both loader states");
    }
}

int main(int argc, char **argv)
{
    test_resolve();
    test_install();
    test_night_logic();
    test_real(argc > 2 ? argv[1] : NULL, argc > 2 ? argv[2] : NULL);
    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures ? "AIRPLAY NIGHT HOST TEST FAILED\n" : "AIRPLAY NIGHT HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
