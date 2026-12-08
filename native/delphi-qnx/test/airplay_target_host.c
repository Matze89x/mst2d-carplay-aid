/* Host test (hosted libc, no radio): the check of the CarPlay target in src/airplay_target.c and the REASON it records (beta.16).
 * dlsym is a fake over a buffer that plays the part of libAirPlay.so. It proves the logic of the check, not that the real library or the
 * real dynamic loader behave this way. */
#include "../src/airplay_target.c"   /* brings dcc_qnx.h: no system headers here, they clash with its QNX types */

extern void _exit(int);
static int same(const char *a, const char *b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
static void out(const char *s) { size_t n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(int v) { char b[12]; int n = 0, i; if (v < 0) v = 0; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }

static uint32_t image[0x8000] __attribute__((aligned(16)));   /* 128 KB: covers the highest offset (0x1c344) */
static const struct { const char *name; uint32_t offset, w0, w1; } table[] = {
    {"AirPlayCopyServerInfo", 0x0000ffacu, 0xe92d4ff0u, 0xe24dde4du},
    {"AirPlayReceiverSessionSetup", 0x000165e0u, 0xe92d4ff0u, 0xe59f4f60u},
    {"AirPlayReceiverSessionStart", 0x00014124u, 0xe92d4ff0u, 0xe24dd0c4u},
    {"AirPlayReceiverSessionTearDown", 0x00015cb8u, 0xe92d4ff0u, 0xe24dd04cu},
    {"AirPlayReceiverSessionPlatformControl", 0x0000c7c8u, 0xe92d4ff0u, 0xed2d8b04u},
    {"AirPlayReceiverSessionControl", 0x00018b1cu, 0xe92d4ff0u, 0xe1a07002u},
    {"AirPlayReceiverSessionSetSecurityInfo", 0x00018950u, 0xe92d45f0u, 0xe1a04000u},
    {"AirPlayReceiverSessionScreen_SetSecurityInfo", 0x00019e9cu, 0xe92d40f0u, 0xe5d031e4u},
    {"AirPlay_DeriveAESKeySHA512ForScreen", 0x0001c344u, 0xe92d4ff0u, 0xe59f40d8u}
};
#define N (sizeof(table) / sizeof(table[0]))
static int blind_default, blind_main;   /* dlsym(RTLD_DEFAULT) / dlsym(main program handle) find nothing */
static const char *missing;      /* name dlsym does not find */
static const char *shifted;      /* name dlsym finds 16 bytes too far */
static int failures, checks;

void *dlopen(const char *path, int flags)
{
    (void)flags;
    if (!path) return (void *)10;                        /* the main program */
    return same(path, "libAirPlay.so") || same(path, "libAirPlaySupport.so") ? (void *)11 : NULL;
}

void *dlsym(void *handle, const char *name)
{
    size_t i;
    if (handle == RTLD_DEFAULT && blind_default) return NULL;
    if (handle == (void *)10 && blind_main) return NULL;
    if (missing && same(missing, name)) return NULL;
    for (i = 0; i < N; ++i)
        if (same(table[i].name, name))
            return (void *)((uintptr_t)image + table[i].offset + (shifted && same(shifted, name) ? 16u : 0u));
    return NULL;
}

#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; { out("FAIL: "); out(text); out("\n"); } } } while (0)

static void fill(void)
{
    size_t i;
    memset(image, 0, sizeof(image));
    for (i = 0; i < N; ++i) {
        uint32_t *w = (uint32_t *)((uintptr_t)image + table[i].offset);
        w[0] = table[i].w0; w[1] = table[i].w1;
    }
    missing = shifted = NULL;
    blind_default = blind_main = 0;
}

int main(void)
{
    struct dcc_airplay_hook_target t;
    struct dcc_airplay_resolve_info info;

    fill();
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == 0 && info.code == 0, "complete image: accepted");
    CHECK(t.base == (uintptr_t)image && t.derive_key == (void *)((uintptr_t)image + 0x1c344u), "base and key function found");

    fill(); blind_default = 1;
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == 0 && info.code == 0 && info.via == 1, "RTLD_DEFAULT blind: found through the main program handle (via 1)");
    fill(); blind_default = blind_main = 1;
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == 0 && info.code == 0 && info.via == 2, "both blind: found through the named library (via 2)");
    fill();
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == 0 && info.via == 0, "normal case: via 0");
    CHECK(dcc_airplay_find("libAirPlaySupport.so", "AirPlayCopyServerInfo", NULL) != NULL, "find works without a via pointer");
    blind_default = blind_main = 1;
    CHECK(dcc_airplay_find("libOther.so", "AirPlayCopyServerInfo", NULL) == NULL, "unknown library and both blind: nothing found");

    fill(); missing = "AirPlayCopyServerInfo";
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == -1 && info.code == 1, "first symbol not visible: code 1 (worth a retry)");
    CHECK(t.base == 0, "target cleared on failure");

    fill(); missing = "AirPlayReceiverSessionStart";
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == -1 && info.code == 2 && info.index == 2, "a later symbol missing: code 2, binding 2");

    fill(); shifted = "AirPlayReceiverSessionTearDown";
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == -1 && info.code == 3 && info.index == 3 && info.delta == 16u, "symbol 16 bytes elsewhere: code 3, binding 3, delta 16");

    fill();
    ((uint32_t *)((uintptr_t)image + 0x165e0u))[1] = 0xdeadbeefu;
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == -1 && info.code == 4 && info.index == 1 && info.word0 == 0xe92d4ff0u && info.word1 == 0xdeadbeefu,
          "instruction word differs: code 4, binding 1, the words found are reported");

    fill(); missing = "AirPlay_DeriveAESKeySHA512ForScreen";
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == -1 && info.code == 5, "key function missing: code 5");

    fill(); shifted = "AirPlay_DeriveAESKeySHA512ForScreen";
    CHECK(dcc_airplay_hook_resolve_ex(&t, &info) == -1 && info.code == 5 && info.delta == 16u, "key function elsewhere: code 5 with delta");

    fill();
    CHECK(dcc_airplay_hook_resolve_ex(&t, NULL) == 0, "no info pointer: still works");
    CHECK(dcc_airplay_hook_resolve(&t) == 0, "old entry point still works");
    missing = "AirPlayReceiverSessionControl";
    CHECK(dcc_airplay_hook_resolve(&t) == -1 && t.base == 0, "old entry point rejects and clears");
    CHECK(dcc_airplay_hook_resolve_ex(NULL, &info) == -1, "no target pointer: refused");

    out_int(checks); out(" checks, "); out_int(failures); out(" failed\n");
    out(failures ? "AIRPLAY TARGET HOST TEST FAILED\n" : "AIRPLAY TARGET HOST TEST PASSED\n");
    _exit(failures ? 1 : 0);
    return 0;
}
