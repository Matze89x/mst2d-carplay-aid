/* Host test (no libc, no radio): the colour part of the REAL src/airplay_hook.c against a small CoreFoundation of its own that counts every reference: what /info carries in
 * each form of the colour test and without it, the commands for the phone, and one whole round of the test with files and clock of this program.
 *   clang -std=gnu99 -ffreestanding -fno-builtin -nostdlib -static -fno-stack-protector -Iinclude -I../rgi/include -I../video/include -Wl,--unresolved-symbols=ignore-all test/colour_host.c
 * Functions of other files that are not needed here stay unresolved on purpose: a call of one would end the program at once. Without a libc the constructor of the hook does not run. */
#include "../src/airplay_hook.c"

static long syscall(long n, long a, const void *b, unsigned long c)
{
    long r;
    __asm__ volatile ("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory");
    return r;
}
void _exit(int code) { for (;;) (void)syscall(60, code, NULL, 0); }
void *memset(void *p, int v, size_t n) { size_t i; for (i = 0; i < n; ++i) ((volatile uint8_t *)p)[i] = (uint8_t)v; return p; }
void *memcpy(void *d, const void *s, size_t n) { size_t i; for (i = 0; i < n; ++i) ((volatile uint8_t *)d)[i] = ((const uint8_t *)s)[i]; return d; }
size_t strlen(const char *s) { size_t n = 0; while (((const volatile char *)s)[n]) ++n; return n; }
static void out(const char *s) { size_t n = 0; while (s[n]) ++n; (void)syscall(1, 1L, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0; char r[12]; int i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10u); v /= 10u; } for (i = 0; i < n; ++i) r[i] = b[n - 1 - i]; r[n] = 0; out(r); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)
static int same(const char *a, const char *b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }

/* ---- CoreFoundation: strings, numbers, dictionaries, arrays, two booleans ---- */
struct obj { int kind, refs; int64_t number; char text[128]; struct obj *key[48], *value[48]; int count; };      /* kind 1 string, 2 number, 3 dictionary, 4 array, 5 boolean */
static struct obj pool[6000];
static int used, live, misuse;
static struct obj yes = {5, 1000, 1, "", {0}, {0}, 0}, no = {5, 1000, 0, "", {0}, {0}, 0};
static struct obj *make(int kind) { struct obj *o; if (used >= 6000) { out("pool\n"); _exit(2); } o = &pool[used++]; o->kind = kind; o->refs = 1; ++live; return o; }
static struct obj *O(const void *p) { struct obj *o = (struct obj *)(uintptr_t)p; if (!o || o->refs < 1) { ++misuse; out("dead object used\n"); _exit(3); } return o; }
static struct obj *hold(const void *p) { struct obj *o = O(p); ++o->refs; return o; }
static void drop(const void *p) { struct obj *o = O(p); int i; if (--o->refs) return; --live; for (i = 0; i < o->count; ++i) { if (o->key[i]) drop(o->key[i]); drop(o->value[i]); } }
static CFStringRef f_string(void *a, const char *t, uint32_t e) { struct obj *o = make(1); int i = 0; (void)a; (void)e; while (t[i] && i < 127) { o->text[i] = t[i]; ++i; } return (CFStringRef)o; }
static int at(struct obj *d, const char *k) { int i; for (i = 0; i < d->count; ++i) if (same(d->key[i]->text, k)) return i; return -1; }
static CFTypeRef f_get(CFDictionaryRef d, CFTypeRef k) { int i; if (O(d)->kind != 3) ++misuse; i = at(O(d), O(k)->text); return i < 0 ? NULL : (CFTypeRef)O(d)->value[i]; }
static void f_set(CFMutableDictionaryRef d, CFTypeRef k, CFTypeRef v)
{
    struct obj *o = O(d), *n = hold(v);
    int i = at(o, O(k)->text);
    if (o->kind != 3) ++misuse;
    if (i >= 0) { drop(o->value[i]); o->value[i] = n; return; }
    o->key[o->count] = hold(k); o->value[o->count++] = n;
}
static int64_t f_get_i64(CFDictionaryRef d, CFTypeRef k, OSStatus *e) { int i = at(O(d), O(k)->text); if (i < 0 || O(d)->value[i]->kind != 2) { *e = -1; return 0; } *e = 0; return O(d)->value[i]->number; }
static void f_set_i64(CFMutableDictionaryRef d, CFTypeRef k, int64_t v) { struct obj *n = make(2); n->number = v; f_set(d, k, (CFTypeRef)n); drop(n); }
static void f_remove(CFMutableDictionaryRef d, CFTypeRef k) { struct obj *o = O(d); int i = at(o, O(k)->text); if (i < 0) return; drop(o->key[i]); drop(o->value[i]); --o->count; o->key[i] = o->key[o->count]; o->value[i] = o->value[o->count]; }
static CFIndex f_count(const void *d) { return O(d)->count; }
static void f_pairs(CFDictionaryRef d, const void **k, const void **v) { struct obj *o = O(d); int i; for (i = 0; i < o->count; ++i) { k[i] = o->key[i]; v[i] = o->value[i]; } }
static CFMutableDictionaryRef f_dict(void *a, CFIndex n, const void *k, const void *v) { (void)a; (void)n; (void)k; (void)v; return (CFMutableDictionaryRef)make(3); }
static CFTypeRef f_at(CFArrayRef a, CFIndex i) { struct obj *o = O(a); if (o->kind != 4 || i < 0 || i >= o->count) { ++misuse; return NULL; } return (CFTypeRef)o->value[i]; }
static void f_append(CFMutableArrayRef a, CFTypeRef v) { struct obj *o = O(a); if (o->kind != 4) ++misuse; o->key[o->count] = NULL; o->value[o->count++] = hold(v); }
static CFMutableArrayRef f_array(void *a, CFIndex n, const void *c) { (void)a; (void)n; (void)c; return (CFMutableArrayRef)make(4); }
static CFTypeRef f_retain(CFTypeRef v) { return (CFTypeRef)hold(v); }
static void f_release(CFTypeRef v) { drop(v); }
static CFTypeRef true_word = (CFTypeRef)&yes, false_word = (CFTypeRef)&no;

/* ---- files and clock ---- */
static int fake_errno;
int *__get_errno_ptr(void) { return &fake_errno; }
static char menu[16], round_text[16], scale_text[16], sign_text[8], view_text[8], auto_text[8];
static int reading; static unsigned read_at;
int open(const char *path, int flags, ...)
{
    read_at = 0;
    if (same(path, DCC_NIGHT_FILE) && menu[0]) { reading = 1; return 50; }
    if (same(path, DCC_COLOUR_ROUND_FILE) && ((flags & O_WRONLY) || round_text[0])) { reading = 2; if (flags & O_WRONLY) round_text[0] = 0; return 51; }
    if (same(path, DCC_MAINSCALE_FILE) && scale_text[0]) { reading = 3; return 52; }
    if (same(path, DCC_MAPURL_RAM "speedlimit.mode") && sign_text[0]) { reading = 4; return 53; }
    if (same(path, DCC_MAPURL_RAM "cards.mode") && view_text[0]) { reading = 5; return 54; }
    if (same(path, DCC_MAPURL_RAM "cards.auto") && auto_text[0]) { reading = 6; return 55; }
    return -1;
}
ssize_t read(int fd, void *to, size_t n)
{
    const char *from = fd == 50 ? menu : fd == 51 ? round_text : fd == 52 ? scale_text : fd == 53 ? sign_text : fd == 54 ? view_text : fd == 55 ? auto_text : "";
    size_t i = 0;
    while (i < n && from[read_at]) ((char *)to)[i++] = from[read_at++];
    return (ssize_t)i;
}
ssize_t write(int fd, const void *from, size_t n) { size_t i; if (fd == 51) { for (i = 0; i < n && i < 15u; ++i) round_text[i] = ((const char *)from)[i]; round_text[i] = 0; } return (ssize_t)n; }
int close(int fd) { (void)fd; return 0; }
off_t lseek(int fd, off_t o, int w) { (void)fd; (void)o; (void)w; return 0; }
void *dlsym(void *h, const char *n) { (void)h; (void)n; return NULL; }
void *dlopen(const char *p, int f) { (void)p; (void)f; return NULL; }
int fsync(int fd) { (void)fd; return 0; }
int fstat(int fd,void *p){(void)fd;(void)p;return -1;}   /* no file times here: the boot breaker counts as before beta.43 */
int rename(const char *a, const char *b) { (void)a; (void)b; return -1; }
int delay(unsigned ms) { (void)ms; return 0; }

/* ---- the phone ---- */
static uint32_t clock_now, taken_pictures;
static const char *asked_picture;
static char picture_names[16][48];
static int names, silent_phone;
void dcc_alt111_ingress_picture(const char *path) { asked_picture = path; }
void dcc_alt111_ingress_stats(struct dcc_alt111_stats *s) { memset(s, 0, sizeof(*s)); }
int dcc_alt111_ingress_fps(void) { return 15; }
uint32_t dcc_alt111_ingress_pictures(void) { return taken_pictures; }
struct sent_one { char type[32]; int has_uuid, night, mode, setting, url; } sent[64];
static int sent_count, refuse;
static int64_t num(struct obj *d, const char *k) { int i = at(d, k); return i < 0 ? -1 : d->value[i]->number; }
static OSStatus phone(AirPlayReceiverSessionRef s, CFDictionaryRef r, void (*done)(OSStatus, CFDictionaryRef, void *), void *context)
{
    struct obj *d = O(r), *type = d->value[at(d, "type")], *p = d->value[at(d, "params")];
    struct sent_one *x = &sent[sent_count++ & 63];
    int i;
    (void)s;
    for (i = 0; type->text[i] && i < 31; ++i) x->type[i] = type->text[i];
    x->type[i] = 0;
    x->has_uuid = at(p, "uuid") >= 0; x->night = (int)num(p, "nightMode"); x->mode = (int)num(p, "appearanceMode"); x->setting = (int)num(p, "appearanceSetting"); x->url = at(p, "url") >= 0;
    if (refuse) return -1;
    if (same(x->type, "forceKeyFrame") && asked_picture && !silent_phone) {
        for (i = 0; asked_picture[i] && i < 47; ++i) picture_names[names & 15][i] = asked_picture[i];
        picture_names[names++ & 15][i] = 0;
        asked_picture = NULL; ++taken_pictures;
    }
    done(0, NULL, context);
    return 0;
}

static void put(struct obj *d, const char *k, struct obj *v) { CFStringRef s = f_string(NULL, k, 0); f_set((CFMutableDictionaryRef)d, s, (CFTypeRef)v); drop(s); if (v != &yes && v != &no) drop(v); }
static void put_number(struct obj *d, const char *k, int64_t v) { struct obj *n = make(2); n->number = v; put(d, k, n); }
static struct obj *display(int type) { struct obj *d = make(3); put_number(d, "type", type); put_number(d, "features", type == 111 ? 0 : 2); return d; }
static struct obj *info(struct obj **main_display)
{
    struct obj *i = make(3), *list = make(4), *a = display(110), *b = display(111);
    f_append((CFMutableArrayRef)list, (CFTypeRef)a); f_append((CFMutableArrayRef)list, (CFTypeRef)b);
    *main_display = a; drop(b);
    put(i, "displays", list); put(i, "nightMode", &yes);
    return i;
}
static struct obj *shown(struct obj *i, int n) { return O(i->value[at(i, "displays")])->value[n]; }

static CFMutableArrayRef f_array_copy(void *a, CFIndex n, CFArrayRef from) { struct obj *o = make(4), *f = O(from); int i; (void)a; (void)n; for (i = 0; i < f->count; ++i) { o->key[i] = NULL; o->value[i] = hold(f->value[i]); } o->count = f->count; return (CFMutableArrayRef)o; }
static struct obj *in(struct obj *d, const char *k) { int i = at(d, k); return i < 0 ? NULL : d->value[i]; }

/* 0.5.1.12: the second view area in the answer to the phone and the command that chooses it (dcc_viewarea.h), with the real code of the hook. */
static void view_areas(void)
{
    struct obj *i, *a, *c, *areas, *req, *p, *adj;
    int base;
    cf_array_copy = f_array_copy;
    dcc_display_for(&disp, 1u, 0);
    disp_wide_on = dcc_display_wide(&disp, 1u, &disp_wide);
    base = live;
    i = info(&a); add_display((CFMutableDictionaryRef)i, "maps:/car/instrumentcluster/map");
    c = shown(i, 2); areas = in(c, "viewAreas");
    CHECK(disp_wide_on && areas && areas->count == 2 && num(c, "initialViewArea") == 0, "12.3 inch, two areas told: the first one is the start");
    CHECK(areas->count == 2 && num(areas->value[0], "widthPixels") == 800 && num(areas->value[1], "widthPixels") == 800 && num(areas->value[0], "heightPixels") == 480 && num(areas->value[1], "heightPixels") == 480, "both areas are the whole picture, 800 x 480");
    CHECK(areas->count == 2 && num(in(areas->value[0], "safeArea"), "originXPixels") == 127 && num(in(areas->value[0], "safeArea"), "widthPixels") == 546, "first area: the narrow sides as before");
    CHECK(areas->count == 2 && num(in(areas->value[1], "safeArea"), "originXPixels") == 64 && num(in(areas->value[1], "safeArea"), "widthPixels") == 672, "second area: the wide sides");
    CHECK(areas->count == 2 && num(in(areas->value[1], "safeArea"), "originYPixels") == 60 && num(in(areas->value[1], "safeArea"), "heightPixels") == 318 && in(areas->value[1], "drawUIOutsideSafeArea") == &yes, "second area: upper and lower edge and the flag as in the first");
    CHECK(num(c, "widthPixels") == 800 && num(c, "heightPixels") == 480 && num(c, "maxFPS") == CLUSTER_MAX_FPS, "the display itself is unchanged");
    drop(i); drop(a);
    disp_wide_on = 0;
    i = info(&a); add_display((CFMutableDictionaryRef)i, "maps:/car/instrumentcluster/map");
    areas = in(shown(i, 2), "viewAreas");
    CHECK(areas && areas->count == 1 && num(in(areas->value[0], "safeArea"), "originXPixels") == 127, "switched off: one area, as before 0.5.1.12");
    drop(i); drop(a);
    req = (struct obj *)control_request(DCC_VIEWAREA_ACTION, 1u);
    p = req ? in(req, "params") : NULL; adj = p ? in(p, "adjacentViewAreas") : NULL;
    CHECK(req && same(in(req, "type")->text, "updateViewArea") && p && same(in(p, "uuid")->text, CLUSTER_UUID) && num(p, "viewAreaIndex") == 1 && num(p, "animationDurationMillis") == 0, "the command for the wide area: type, uuid, index 1");
    CHECK(adj && adj->kind == 4 && adj->count == 1 && adj->value[0]->kind == 2 && adj->value[0]->number == 0 && p->count == 4, "it names the other area (0) and holds nothing else");
    if (req) drop(req);
    req = (struct obj *)control_request(DCC_VIEWAREA_ACTION, 0u);
    p = req ? in(req, "params") : NULL; adj = p ? in(p, "adjacentViewAreas") : NULL;
    CHECK(req && num(p, "viewAreaIndex") == 0 && adj && adj->count == 1 && adj->value[0]->number == 1, "the command for the narrow area names the other one (1)");
    if (req) drop(req);
    CHECK(live == base, "view areas: nothing left behind");
}

static void main_scaling(void);
static void sign_keeps_edge(void);
static void automatic_view(void);
static int run_all(void)
{
    struct obj *i, *a, *c, *old;
    int form, base, k, night_in, was;
    cf_string = f_string; cf_release = f_release; cf_dict_get = f_get; cf_dict_set = f_set; cf_dict_set_i64 = f_set_i64; cf_dict_remove = f_remove; cf_dict_count = (CFIndex (*)(CFDictionaryRef))f_count;
    cf_dict_pairs = f_pairs; cf_dict_new = f_dict; cf_array_count = (CFIndex (*)(CFArrayRef))f_count; cf_array_get = f_at; cf_array_append = f_append; cf_array_new = f_array; cf_retain = f_retain;
    cf_true = &true_word; cf_false = &false_word;
    send_command = (__typeof__(send_command))phone;

    for (form = -1; form < 3; ++form) {
        menu[0] = form < 0 ? 0 : 't'; menu[1] = 0;
        round_text[0] = form < 0 ? 0 : (char)('0' + form); round_text[1] = 0;
        base = live;
        i = info(&old);
        night_info((CFMutableDictionaryRef)i);
        a = shown(i, 0); c = shown(i, 1);
        night_in = at(c, "nightMode") >= 0;
        CHECK(O(i->value[at(i, "displays")])->count == 2 && num(a, "type") == 110 && num(c, "type") == 111, "two displays, the main one first");
        CHECK(at(old, "mapAppearanceMode") < 0 && num(old, "features") == 2, "the radio's own dictionary is untouched");
        if (form <= 0) CHECK(a == old && night_in && num(c, "mapAppearanceSetting") == 1 && num(c, "features") == 0 && num(i, "nightMode") == 1 && colour_form == 0, "form 0 and no test: as before");
        if (form == 1) CHECK(a != old && !night_in && num(a, "mapAppearanceMode") == 0 && num(a, "uiAppearanceSetting") == 1 && num(c, "mapAppearanceMode") == 0 && num(c, "features") == 10
                             && num(c, "primaryInputDevice") == 3 && at(c, "cornerMasks") >= 0 && at(c, "adjacentViewAreas") >= 0 && num(i, "nightMode") == 0 && colour_form == 1, "form 1");
        if (form == 2) CHECK(a == old && !night_in && at(c, "mapAppearanceMode") < 0 && at(c, "uiAppearanceMode") < 0 && num(i, "nightMode") == 0 && colour_form == 2, "form 2");
        drop(old); drop(i);
        CHECK(live == base && !misuse, "every object given back");
    }

    /* one whole round over the real controller functions */
    for (form = 0; form < 3; ++form) {
        menu[0] = 't'; round_text[0] = (char)('0' + form); round_text[1] = 0;
        colour_form = (uint32_t)form; colour.on = 0; colour_wait = 0; colour_want = colour_wanted(); names = 0; sent_count = 0; extra_busy = 0; silent_phone = form == 2; refuse = 0;
        ctl_session = (AirPlayReceiverSessionRef)&yes; base = live; was = 0;
        for (clock_now = 1000; clock_now < 90000; clock_now += 100) if (colour_turn(clock_now, !extra_busy, clock_now > 3000)) was = 1;
        CHECK(was && colour.phase == 4 && sent_count == 12 + 7 && live == base && !misuse, "a round: 12 commands and 7 key frames, nothing left over");
        CHECK(round_text[0] == '1' + form, "the next round is written down");
        CHECK(names == (silent_phone ? 0 : 7), "a picture for every step");
        if (!silent_phone) for (k = 0; k < 7; ++k) CHECK(picture_names[k][26] == '0' + form && picture_names[k][27] == '0' + k && same(picture_names[k] + 28, ".h264"), "name of the picture");
        CHECK(same(sent[0].type, "forceKeyFrame"), "step 0: only a picture");
        CHECK(same(sent[1].type, "setNightMode") && sent[1].has_uuid && sent[1].night == 0, "step 1");
        CHECK(same(sent[3].type, "mapAppearanceUpdate") && sent[3].has_uuid && sent[3].mode == 0 && sent[3].setting == 2 && same(sent[4].type, "uiAppearanceUpdate"), "step 2");
        CHECK(same(sent[6].type, "mapAppearanceUpdate") && sent[6].mode == 0 && sent[6].setting == 0, "step 3");
        CHECK(same(sent[9].type, "setNightMode") && !sent[9].has_uuid && sent[9].night == 0, "step 4: without a uuid");
        CHECK(same(sent[11].type, "showUI") && sent[11].has_uuid && sent[11].url, "step 5");
        CHECK(!sent[13].has_uuid && sent[13].night == 1 && sent[14].mode == 1 && sent[14].setting == 2 && sent[15].night == 0 && sent[16].mode == 0 && same(sent[17].type, "showUI"), "step 6");
    }
    k = sent_count;
    colour_want = 0;
    CHECK(!colour_turn(clock_now, 1, 1) && !colour.on && sent_count == k, "the menu says something else: the test is over");
    colour_want = 1; round_text[0] = '6';
    CHECK(!colour_turn(clock_now, 1, 1) && sent_count == k, "all rounds done");
    round_text[0] = '1'; colour_form = 0;
    CHECK(!colour_turn(clock_now, 1, 1) && sent_count == k, "this connection has another form: wait for the next one");
    round_text[0] = '0'; refuse = 1; base = live;
    for (; clock_now < 200000; clock_now += 100) (void)colour_turn(clock_now, !extra_busy, 1);
    CHECK(colour.phase == 4 && colour.refused == 12 && live == base, "every command refused: it ends all the same");

    refuse = 0;
    view_areas();
    main_scaling();
    sign_keeps_edge();
    automatic_view();

    out_int((unsigned)checks); out(" checks, "); out_int((unsigned)failures); out(" failed\n");
    out(failures || misuse ? "COLOUR HOST TEST FAILED\n" : "COLOUR HOST TEST PASSED\n");
    _exit(failures || misuse ? 1 : 0);
    return 0;
}

/* 0.5.2.3: display scaling of the radio's own screen, in the real hook: only the millimetres of the first display, in a copy */
static void scale_text_set(const char *t) { int k = 0; while (t[k] && k < 15) { scale_text[k] = t[k]; ++k; } scale_text[k] = 0; }
static void main_scaling(void)
{
    struct obj *old, *i, *a, *c, *list;
    cf_dict_get_i64 = f_get_i64;
    i = info(&old); put_number(old, "widthPhysical", 174); put_number(old, "heightPhysical", 104); put_number(old, "widthPixels", 800);
    list = O(i->value[at(i, "displays")]); c = shown(i, 1);
    scale_text_set(""); main_scale((CFMutableDictionaryRef)i);
    CHECK(O(i->value[at(i, "displays")]) == list && shown(i, 0) == old && num(old, "widthPhysical") == 174 && st_mainscale_percent == 100u && st_mainscale_done == 0, "scaling: no file, nothing is touched");
    scale_text_set("100\n"); main_scale((CFMutableDictionaryRef)i);
    scale_text_set("130\n"); main_scale((CFMutableDictionaryRef)i);
    CHECK(O(i->value[at(i, "displays")]) == list && shown(i, 0) == old && st_mainscale_done == 0 && st_mainscale_failed == 0, "scaling: 100 and a value that is no step touch nothing");
    scale_text_set("125\n"); main_scale((CFMutableDictionaryRef)i);
    a = shown(i, 0);
    CHECK(a != old && num(a, "widthPhysical") == 218 && num(a, "heightPhysical") == 130 && num(a, "widthPixels") == 800 && num(a, "type") == 110 && num(a, "features") == 2, "scaling 125: a copy of the first display with 218 x 130 mm, pixels and the rest as they were");
    CHECK(num(old, "widthPhysical") == 174 && num(old, "heightPhysical") == 104, "scaling: the radio's own dictionary is untouched");
    CHECK(O(i->value[at(i, "displays")])->count == 2 && shown(i, 1) == c && st_mainscale_done == 1 && st_mainscale_percent == 125u && st_mainscale_mm_w == 218u && st_mainscale_mm_h == 130u, "scaling: the other display is the same one, the counters say it");
    i = info(&old);   /* a display that names no size in millimetres */
    scale_text_set("115\n"); main_scale((CFMutableDictionaryRef)i);
    CHECK(shown(i, 0) == old && st_mainscale_failed == 1 && st_mainscale_done == 1, "scaling: no size in millimetres, nothing is touched and it is counted");
    scale_text_set("");
}

/* 0.5.2.9: a speed limit switch left "on" by an earlier version is not read: no sign is asked for and no edge of the safe area moves (0.5.2.8) */
static void sign_keeps_edge(void)
{
    struct dcc_mapmode m;
    sign_text[0] = 0; (void)display_load();
    CHECK(disp.safe_x == 127u && disp.safe_y == 60u && disp.safe_w == 546u && disp.safe_h == 318u, "sign off: safe area 127/60/546/318");
    sign_text[0] = '1'; sign_text[1] = '\n'; sign_text[2] = 0;
    read_modes(&m);
    CHECK(m.speed == 0u, "an old switch of the sign that says on is not read");
    { char url[160]; const char *want = "showSpeedLimit=no"; unsigned k = dcc_mapurl_build(&m, url, sizeof(url)), j, w; int no = 0;
      for (j = 0; j < k; ++j) { for (w = 0; want[w] && j + w < k && url[j + w] == want[w]; ++w) { } if (!want[w]) no = 1; }
      CHECK(k > 0 && no, "the URL for the phone says showSpeedLimit=no"); }
    (void)display_load();
    CHECK(disp.safe_x == 127u && disp.safe_y == 60u && disp.safe_w == 546u && disp.safe_h == 318u, "sign on: the same safe area, upper edge 60 and not 108");
    sign_text[0] = 0;
}

/* 0.5.2.10: the menu row "Map view" says automatic: the view comes from the RAM file of the HMI bundle, the cards without it */
static void automatic_view(void)
{
    struct dcc_mapmode m;
    view_text[0] = 0; auto_text[0] = 'm'; auto_text[1] = 0; read_modes(&m);
    CHECK(m.cards == 'c' && st_mode_auto == 0u, "no choice: the cards, the file of the automatic is not asked");
    view_text[0] = 'c'; view_text[1] = 0; read_modes(&m);
    CHECK(m.cards == 'c' && st_mode_auto == 0u, "choice cards: the file of the automatic does not count");
    view_text[0] = 'm'; read_modes(&m);
    CHECK(m.cards == 'm' && st_mode_auto == 0u, "choice map only");
    view_text[0] = 'a'; view_text[1] = 'u'; view_text[2] = 't'; view_text[3] = 'o'; view_text[4] = 0; read_modes(&m);
    CHECK(m.cards == 'm' && st_mode_auto == 1u, "automatic, the radio shows its arrows: the map alone");
    auto_text[0] = 'c'; read_modes(&m);
    CHECK(m.cards == 'c' && st_mode_auto == 1u, "automatic, no arrows: the cards");
    auto_text[0] = 0; read_modes(&m);
    CHECK(m.cards == 'c' && st_mode_auto == 1u, "automatic, no file of the HMI bundle: the cards");
    auto_text[0] = 'x'; read_modes(&m);
    CHECK(m.cards == 'c', "automatic, a letter that is no view: the cards");
    view_text[0] = 0; auto_text[0] = 0;
}

__attribute__((force_align_arg_pointer)) void _start(void) { _exit(run_all()); }
