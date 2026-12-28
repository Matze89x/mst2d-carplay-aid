#ifndef DCC_GUARD_H
#define DCC_GUARD_H

#include "dcc_qnx.h"
#include "dcc_stage.h"   /* beta.26: the line "PROTECTION TRIPPED" goes to the shared event log as well (dcc_stage_event) */

/* Self-protection of the hooks (the idea is taken from perkthefox/mst2-cluster-nav: whatever goes wrong, the mod takes itself out and the
 * unit runs stock). The marks below live in RAM (/dev/shmem), so they protect against a part that keeps dying within one boot; they do NOT
 * survive a reset of the whole unit. That is what the boot-loop breaker (dcc_boot.h, beta.14) is for: it keeps a small journal on the
 * persistence partition. The uninstall card remains the way out in every case.
 *
 *  - Kill switch: a file named mst2-eu-disable in /dev/shmem, /sdc0 or /sdc1 (the SD card) makes every part pass through. Checked at the
 *    start of a part and at every decision point (never needs a restart for the parts that look again). Since beta.25 also the file
 *    /persistence/mst2-eu-off (the working Delphi system has the same one): it survives a reset of the unit, so it is the switch for a mod that
 *    has to stay off without any card in the unit; only looked for (open + close), never created by us, and the uninstaller removes it.
 *  - Own process only (beta.14): a child process inherits LD_PRELOAD from its parent, so the library is loaded there too. Each part asks whether
 *    the program it runs in is the one it was made for (it exports a symbol that no other program of the firmware defines); in any other process
 *    it does nothing and leaves every mark alone.
 *  - Boot-loop breaker (beta.14, dcc_boot.h): a journal on /persistence counts boots that did not stay up and switches every part off
 *    before it acts when too many follow each other; the first boot after an install is a trial run. Since beta.25 a tripped breaker is ONE
 *    visible line per process, "PROTECTION TRIPPED: ...", in the guard log and the event log (the ladder of the CarPlay hooks writes the same
 *    words when it reaches level X, dcc_ap.h), and a confirmation that did not work is repeated, at most 12 times, before "boot confirm gave up".
 *  - Crash marks: each part writes "1" to /dev/shmem/mst2-eu-busy-<part> when it starts working and "0" when it ends cleanly (DT_FINI, or
 *    for mm-ipod the end of the first identification). A "1" found at the next start means the previous start died at work: that is a
 *    strike (/dev/shmem/mst2-eu-strikes-<part>, one digit). Three strikes in one boot create /dev/shmem/mst2-eu-off-<part>, and the part
 *    stays off until the next boot. */

#define DCC_GUARD_LOG "/dev/shmem/mst2-eu-rgi.log"
#define DCC_GUARD_MAX_STRIKES 3

static inline void dcc_guard_cat(char *out, size_t cap, const char *a, const char *b)
{
    size_t n = 0;
    while (a && *a && n + 1 < cap) out[n++] = *a++;
    while (b && *b && n + 1 < cap) out[n++] = *b++;
    out[n] = 0;
}

static inline int dcc_guard_exists(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    close(fd);
    return 1;
}

static inline int dcc_guard_first(const char *path)
{
    char c = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    if (read(fd, &c, 1) != 1) c = 0;
    close(fd);
    return (unsigned char)c;
}

static inline void dcc_guard_put(const char *path, const char *text)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return;
    write(fd, text, strlen(text));
    close(fd);
}

static inline void dcc_guard_note(const char *part, const char *text)
{
    char line[160];
    int fd;
    off_t end;
    size_t n = 0, i;
    const char *pieces[4] = {"guard ", part, ": ", text};
    int k;
    for (k = 0; k < 4; ++k)
        for (i = 0; pieces[k][i] && n + 2 < sizeof(line); ++i) line[n++] = pieces[k][i];
    line[n++] = '\n';
    line[n] = 0;
    if (!dcc_debug_on()) return;
    fd = open(DCC_GUARD_LOG, O_WRONLY | O_CREAT, 0666);
    if (fd < 0) return;
    end = lseek(fd, 0, SEEK_END);
    if (end > 3000) {
        close(fd);
        fd = open(DCC_GUARD_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd < 0) return;
    }
    write(fd, line, n);
    close(fd);
}

/* 1 = a kill switch file exists */
static inline int dcc_guard_killed(void)
{
    return dcc_guard_exists("/dev/shmem/mst2-eu-disable") || dcc_guard_exists("/sdc0/mst2-eu-disable") ||
           dcc_guard_exists("/sdc1/mst2-eu-disable") || dcc_guard_exists("/persistence/mst2-eu-off");
}

#include "dcc_boot.h"

/* The symbol that identifies the program a part belongs to. Each one is defined by that program and by no shared library; checked against
 * every executable and library of the firmware of the target. Programs of the same family (for example the other apps) may share one,
 * but only the four programs below ever get one of our libraries preloaded. */
static inline int dcc_guard_same(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static inline const char *dcc_guard_own_symbol(const char *part)
{
    if (dcc_guard_same(part, "gate")) return "_ZTV24EV_GetNavSWVersionNumber";   /* NavigationServer */
    if (dcc_guard_same(part, "airplay")) return "_Z22Callback_SessionFailedP28AirPlayReceiverServerPrivateiPv";   /* CarPlay */
    if (dcc_guard_same(part, "launch")) return "_ZN19PersistenceSqFacade10mpInstanceE";   /* MediaHandler (shared by the app family) */
    if (dcc_guard_same(part, "ipod")) return "ipod_main";   /* mm-ipod */
    return NULL;
}

/* 1 = this process is the one the part was made for, or it cannot be told (then the part behaves as before beta.14). */
static inline int dcc_guard_own_process(const char *part)
{
    const char *symbol = dcc_guard_own_symbol(part);
    void *self;
    if (!symbol) return 1;
    if (dcc_guard_exists("/sdc0/mst2-eu-any-process") || dcc_guard_exists("/sdc1/mst2-eu-any-process")) return 1;   /* SD escape hatch */
    self = dlopen(NULL, RTLD_LAZY);
    if (!self || !dlsym(self, "open")) return 1;   /* the lookup through this handle does not work: no verdict */
    return dlsym(self, symbol) != NULL;
}

/* Start of a part. Returns 1 when the part may act, 0 when it must pass everything through. */
static inline int dcc_guard_start(const char *part)
{
    char busy[96], strikes[96], off[96];
    int count;
    if (!dcc_guard_own_process(part)) {
        dcc_guard_note(part, "not the program this part is made for (child process): pass-through");
        return 0;
    }
    if (dcc_guard_killed()) {
        if (dcc_boot_kill_is_ours()) {   /* beta.25: the breaker made this file: say PROTECTION TRIPPED once for this process, and the part's own note says why it is off */
            dcc_boot_tripped_seen();
            dcc_guard_note(part, "boot-loop breaker: part off for this boot");
        } else dcc_guard_note(part, "kill switch file present, part off");
        return 0;
    }
    dcc_guard_cat(off, sizeof(off), "/dev/shmem/mst2-eu-off-", part);
    if (dcc_guard_exists(off)) return 0;
    if (!dcc_boot_allowed()) {
        dcc_guard_note(part, "boot-loop breaker: part off for this boot");
        return 0;
    }
    dcc_guard_cat(busy, sizeof(busy), "/dev/shmem/mst2-eu-busy-", part);
    if (dcc_guard_first(busy) == '1') {
        char digit[2];
        dcc_guard_cat(strikes, sizeof(strikes), "/dev/shmem/mst2-eu-strikes-", part);
        count = dcc_guard_first(strikes);
        count = (count >= '0' && count <= '9') ? count - '0' : 0;
        count++;
        if (count > 9) count = 9;
        digit[0] = (char)('0' + count);
        digit[1] = 0;
        dcc_guard_put(strikes, digit);
        if (count >= DCC_GUARD_MAX_STRIKES) {
            dcc_guard_put(off, "3 starts in a row did not end cleanly\n");
            dcc_guard_put(busy, "0");
            dcc_guard_note(part, "3 starts in a row did not end cleanly, part off until the next boot");
            return 0;
        }
        dcc_guard_note(part, "the previous start did not end cleanly (strike)");
    }
    dcc_guard_put(busy, "1");
    return 1;
}

/* Clean end of the risky work of a part: the strikes in a row start from zero again. */
static inline void dcc_guard_end(const char *part)
{
    char busy[96], strikes[96];
    dcc_guard_cat(busy, sizeof(busy), "/dev/shmem/mst2-eu-busy-", part);
    dcc_guard_put(busy, "0");
    dcc_guard_cat(strikes, sizeof(strikes), "/dev/shmem/mst2-eu-strikes-", part);
    if (dcc_guard_exists(strikes)) dcc_guard_put(strikes, "0");
}

#endif
