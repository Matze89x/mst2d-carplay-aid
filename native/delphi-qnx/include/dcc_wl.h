#ifndef DCC_WL_H
#define DCC_WL_H

#include "dcc_qnx.h"

/* Schrittprotokoll und Leiter der Funkkette (0.6.0 "Wireless Alpha"), reine Logik, kein Zugriff auf Geraete.
 * Step journal and ladder of the wireless chain (0.6.0 "Wireless Alpha"), pure logic, nothing here talks to hardware.
 *
 * Warum: die Kette hat 23 Schritte in vier Prozessen, und fast jeder ruht auf einer Annahme. Bleibt sie im Auto stehen, muss EINE Zeile sagen, an
 * welchem Schritt und mit welchem Ergebnis, auch nach Zuendung aus. Und ein Schritt, der dreimal scheitert, darf nicht ewig neu versucht werden.
 * Why: the chain has 23 steps in four processes, and nearly every one rests on an assumption. When it stops in the car, ONE line must say at which
 * step and with which result, even after ignition off. And a step that fails three times must not be tried again for ever.
 *
 * Zeile / line:   "W1 <boot> <try> <seq> <ms> <Sxx> <CODE> <reason> n=<count> a=<hex> b=<hex>\n"
 *   boot   Zaehler der Starts (0..9999)            / count of starts
 *   try    Zaehler der Verbindungsversuche (0..9999) / count of connection attempts
 *   seq    laufende Nummer der Zeile (0..999999)   / running number of the line
 *   ms     monotone Uhr des Radios                 / the radio's monotonic clock
 *   Jeder Schritt schreibt BEGIN, bevor er handelt, und genau eine Ergebniszeile danach: ein Absturz hinterlaesst ein BEGIN ohne Ergebnis.
 *   Each step writes BEGIN before it acts and exactly one result line after: a crash leaves a BEGIN without a result.
 *
 * Datenschutz ist Teil der Form: eine Zeile entsteht NUR aus struct dcc_wl_line, also aus Aufzaehlungen und drei Zahlen. Es gibt keinen Parameter
 * fuer Text oder Bytefolgen: Geraeteadresse, Netzname, Schluessel und Telefonname haben keinen Weg in die Datei. In n, a, b gehoeren nur Zaehler,
 * Statuswerte, Befehlsnummern, errno und Millisekunden, NIE Teile einer Adresse (drei Zahlen kann die Form nicht pruefen, das ist Regel des Aufrufers).
 * Privacy is part of the form: a line is made ONLY from struct dcc_wl_line, that is from enums and three numbers. There is no parameter for text or
 * byte strings: device address, network name, key and phone name have no way into the file. n, a, b take counts, status values, command ids, errno
 * and milliseconds only, NEVER parts of an address (the form cannot check three numbers; that is the caller's rule).
 *
 * Dateien / files (alle nur mit der Debug-Markerdatei / all only with the debug marker file, ausser der Leiter / except the ladder):
 *   /dev/shmem/mst2-eu-wl-journal.txt     RAM, haengt an, haelt bei 32 KiB an (die fruehen Zeilen zaehlen) / append, stops at 32 KiB
 *   /persistence/mst2-eu-wl.log, .log.1   dieselben Zeilen, je 16 KiB, ueberlebt Zuendung aus / same lines, 16 KiB each, survives ignition off
 *   /persistence/mst2-eu-wl.dat           die Leiter, 24 Bytes, funktional / the ladder, 24 bytes, functional
 *
 * Nach dem Bauplan geaendert (Eigner): es gibt KEINEN Menueschalter. Die Funkteile kommen nur aufs Radio, wenn auf der Installationskarte die Datei
 * mst2-eu-wireless liegt; das Tor heisst darum "marker" (installiert), nicht "menu".
 * Changed after the build plan (owner): there is NO menu switch. The wireless parts are installed only when a file named mst2-eu-wireless lies on the
 * install card; the gate is therefore called "marker" (installed), not "menu". */

/* ---- Schritte / steps ---- */

enum dcc_wl_step {
    DCC_WL_S_NONE = 0,   /* noch kein Schritt / no step yet (only inside the ladder record) */
    DCC_WL_S01 = 1,      /* Stufe 0, Messung: Tore / stage 0, measurement: gates */
    DCC_WL_S02, DCC_WL_S03, DCC_WL_S04,
    DCC_WL_S05,          /* Stufe 1, serieller Kanal / stage 1, serial channel */
    DCC_WL_S06, DCC_WL_S07, DCC_WL_S08, DCC_WL_S09,
    DCC_WL_S10,          /* Stufe 2, Anmeldung / stage 2, sign-in */
    DCC_WL_S11, DCC_WL_S12, DCC_WL_S13,
    DCC_WL_S14,          /* Stufe 3, WLAN-Uebergabe / stage 3, Wi-Fi hand-over */
    DCC_WL_S15, DCC_WL_S16, DCC_WL_S17,
    DCC_WL_S18,          /* Stufe 4, CarPlay ueber WLAN / stage 4, CarPlay over Wi-Fi */
    DCC_WL_S19, DCC_WL_S20, DCC_WL_S21, DCC_WL_S22,
    DCC_WL_S23           /* Rueckweg / way back */
};
#define DCC_WL_STEP_MAX 23u
#define DCC_WL_STEP_BACK 23u    /* der Rueckweg steht ausserhalb der Leiter / the way back stands outside the ladder */
#define DCC_WL_LEVEL_MAX 22u    /* hoechste Sprosse, die die Leiter zaehlt / highest rung the ladder counts */

/* "S01".."S23"; NULL ausserhalb / NULL outside 1..23 */
static inline const char *dcc_wl_step_name(unsigned step)
{
    static const char names[DCC_WL_STEP_MAX + 1u][4] = {
        "S00", "S01", "S02", "S03", "S04", "S05", "S06", "S07", "S08", "S09", "S10", "S11",
        "S12", "S13", "S14", "S15", "S16", "S17", "S18", "S19", "S20", "S21", "S22", "S23" };
    return step >= 1u && step <= DCC_WL_STEP_MAX ? names[step] : NULL;
}

/* Stufe 0..4 des Bauplans, -1 = kein Schritt / stage 0..4 of the build plan, -1 = no step */
static inline int dcc_wl_step_stage(unsigned step)
{
    if (step < 1u || step > DCC_WL_STEP_MAX) return -1;
    return step <= 4u ? 0 : step <= 9u ? 1 : step <= 13u ? 2 : step <= 17u ? 3 : 4;
}

/* ---- Ergebniscodes / result codes ---- */

enum dcc_wl_code {
    DCC_WL_BEGIN = 0,         /* Schritt betreten / step entered */
    DCC_WL_OK,                /* erledigt / done */
    DCC_WL_SKIP,              /* Tor zu / gate off */
    DCC_WL_TMO,               /* erwartetes Ereignis kam nicht; a = erwartete Nummer, b = ms / awaited event did not come */
    DCC_WL_REFUSED,           /* die Gegenseite sagte nein; a = Status / the other side said no */
    DCC_WL_NOTSENT_PERSIST,   /* Befehl zurueckgehalten, waere dauerhaft / command withheld, would be persistent */
    DCC_WL_MISMATCH,          /* Hash, Versatz oder Aufbau passt nicht / hash, offset or layout check failed */
    DCC_WL_NOFACT,            /* Werksvoraussetzung fehlt / factory precondition missing */
    DCC_WL_ERR,               /* Aufruf scheiterte; a = errno / call failed */
    DCC_WL_ABORT,             /* Kabelsitzung, Notschalter oder Strichgrenze / cable session, kill switch or strike limit */
    DCC_WL_DOWN,              /* Kanal nach Erfolg verloren / channel lost after success */
    DCC_WL_CODE_COUNT
};

/* NULL ausserhalb der Liste / NULL outside the list */
static inline const char *dcc_wl_code_name(unsigned code)
{
    static const char *const names[DCC_WL_CODE_COUNT] = {
        "BEGIN", "OK", "SKIP", "TMO", "REFUSED", "NOTSENT_PERSIST", "MISMATCH", "NOFACT", "ERR", "ABORT", "DOWN" };
    return code < DCC_WL_CODE_COUNT ? names[code] : NULL;
}

/* ---- Gruende: FESTE Wortliste, freier Text ist unmoeglich / reasons: FIXED word list, free text is impossible ----
 * Nur Kleinbuchstaben und Ziffern, hoechstens DCC_WL_WORD_MAX Zeichen. Neue Woerter kommen HIER dazu (Aufzaehlung und Tabelle, gleiche Reihenfolge),
 * nirgends sonst. / Lower-case letters and digits only, at most DCC_WL_WORD_MAX characters. New words are added HERE (enum and table, same order). */

#define DCC_WL_WORD_MAX 12u

enum dcc_wl_reason {
    DCC_WL_R_NONE = 0,     /* kein Grund noetig / no reason needed */
    /* Tore von S01 / gates of S01 */
    DCC_WL_R_MARKER,       /* nicht installiert: keine Datei mst2-eu-wireless auf der Installationskarte / not installed */
    DCC_WL_R_KILLSWITCH,   /* Notschalter / kill switch (dcc_guard_killed) */
    DCC_WL_R_BREAKER,      /* Boot-Schutz hat ausgeloest / boot breaker */
    DCC_WL_R_PROCESS,      /* nicht der erwartete Prozess / not the expected process */
    DCC_WL_R_HASH,         /* PhoneServer ist nicht die gepruefte Datei / PhoneServer is not the checked file */
    DCC_WL_R_CABLE,        /* Kabelsitzung aktiv / cable session active */
    DCC_WL_R_PARTOFF,      /* Aus-Datei dieses Teils / per-part off file */
    DCC_WL_R_STRIKES,      /* Leiter gesperrt / ladder barred (dcc_wl_decide) */
    DCC_WL_R_JOURNAL,      /* Leiter weder lesbar noch schreibbar / ladder can be neither read nor written */
    DCC_WL_R_CRASH,        /* BEGIN ohne Ergebnis gefunden / a BEGIN without a result was found */
    /* Sendesperre / send barrier */
    DCC_WL_R_PERSIST,      /* Befehl dauerhaft, nicht bewiesen / command persistent, unproven */
    DCC_WL_R_UNKNOWN,      /* Befehl steht in keiner Tabelle / command is in no table */
    /* Stufe 0 / stage 0 */
    DCC_WL_R_REVISION, DCC_WL_R_CODING, DCC_WL_R_ROLE, DCC_WL_R_OPEN, DCC_WL_R_DEVCTL, DCC_WL_R_FRAME, DCC_WL_R_INIT,
    /* allgemein / general */
    DCC_WL_R_EVENT,        /* erwartetes Ereignis / awaited event */
    DCC_WL_R_STATUS, DCC_WL_R_LAYOUT, DCC_WL_R_OFFSET, DCC_WL_R_LENGTH, DCC_WL_R_LOST,
    /* Stufe 1 / stage 1 */
    DCC_WL_R_INSTANCE, DCC_WL_R_CONFIRM, DCC_WL_R_ACCEPT, DCC_WL_R_CONNECT, DCC_WL_R_DETECT,
    /* Stufe 2 / stage 2 */
    DCC_WL_R_SPAWN, DCC_WL_R_PLUGIN,
    DCC_WL_R_VERSION,      /* Lader: "Version mismatch" / loader text */
    DCC_WL_R_INTERFACE,    /* Lader: "Missing interface" / loader text */
    DCC_WL_R_RING, DCC_WL_R_PUMP, DCC_WL_R_FLOW, DCC_WL_R_LINK, DCC_WL_R_AUTH, DCC_WL_R_I2C, DCC_WL_R_IDENT, DCC_WL_R_REJECTED,
    /* Stufe 3 / stage 3 */
    DCC_WL_R_HOTSPOT,      /* Hotspot aus / hotspot off */
    DCC_WL_R_PROFILE,      /* das Buendel kann das WLAN-Profil nicht lesen / the bundle cannot read the WLAN profile */
    DCC_WL_R_NOWIFI,       /* Treiber: "Doesn't support WIFI" / driver text */
    DCC_WL_R_NOSSID,       /* Treiber: "no SSID in config file" / driver text */
    DCC_WL_R_CONFIG, DCC_WL_R_STATION, DCC_WL_R_LEASE,
    /* Stufe 4 / stage 4 */
    DCC_WL_R_SETENV,       /* kein setenv gesehen / no setenv seen */
    DCC_WL_R_ABSENT,       /* CarPlay-Prozess fehlt / CarPlay process absent */
    DCC_WL_R_RESPONDER, DCC_WL_R_SERVICE, DCC_WL_R_RESOLVE, DCC_WL_R_REQUEST, DCC_WL_R_ANSWER, DCC_WL_R_SESSION, DCC_WL_R_UNSTABLE,
    DCC_WL_R_STREAM, DCC_WL_R_COMPONENT, DCC_WL_R_SEND,
    DCC_WL_R_RELAY,        /* die zweite Instanz schreibt ihr Log anders / the second instance logs in another form */
    DCC_WL_R_RESTORE,
    DCC_WL_R_COUNT
};

/* NULL ausserhalb der Liste / NULL outside the list */
static inline const char *dcc_wl_reason_name(unsigned reason)
{
    static const char *const words[DCC_WL_R_COUNT] = {
        "none",
        "marker", "killswitch", "breaker", "process", "hash", "cable", "partoff", "strikes", "journal", "crash",
        "persist", "unknown",
        "revision", "coding", "role", "open", "devctl", "frame", "init",
        "event", "status", "layout", "offset", "length", "lost",
        "instance", "confirm", "accept", "connect", "detect",
        "spawn", "plugin", "version", "interface", "ring", "pump", "flow", "link", "auth", "i2c", "ident", "rejected",
        "hotspot", "profile", "nowifi", "nossid", "config", "station", "lease",
        "setenv", "absent", "responder", "service", "resolve", "request", "answer", "session", "unstable",
        "stream", "component", "send", "relay", "restore" };
    return reason < DCC_WL_R_COUNT ? words[reason] : NULL;
}

/* 1 = die length Zeichen bei text sind genau das Wort / the length characters at text are exactly the word */
static inline int dcc_wl_word_is(const char *text, unsigned length, const char *word)
{
    unsigned i;
    if (!word) return 0;
    for (i = 0; i < length; ++i) if (!word[i] || word[i] != text[i]) return 0;
    return word[length] == 0;
}

/* Rueckwege der Namenstabellen: Nummer oder -1 / the name tables backwards: number or -1 */
static inline int dcc_wl_step_find(const char *text, unsigned length)
{
    unsigned i;
    for (i = 1; i <= DCC_WL_STEP_MAX; ++i) if (dcc_wl_word_is(text, length, dcc_wl_step_name(i))) return (int)i;
    return -1;
}

static inline int dcc_wl_code_find(const char *text, unsigned length)
{
    unsigned i;
    for (i = 0; i < DCC_WL_CODE_COUNT; ++i) if (dcc_wl_word_is(text, length, dcc_wl_code_name(i))) return (int)i;
    return -1;
}

static inline int dcc_wl_reason_find(const char *text, unsigned length)
{
    unsigned i;
    for (i = 0; i < DCC_WL_R_COUNT; ++i) if (dcc_wl_word_is(text, length, dcc_wl_reason_name(i))) return (int)i;
    return -1;
}

/* ---- die Zeile / the line ---- */

#define DCC_WL_LINE_MAX 104u       /* Puffer fuer die laengste Zeile samt Zeilenende und 0 / buffer for the longest line with line end and 0 */
#define DCC_WL_BOOT_MAX 9999u
#define DCC_WL_TRY_MAX 9999u
#define DCC_WL_SEQ_MAX 999999u
#define DCC_WL_COUNT_MAX 99999999u

struct dcc_wl_line {
    uint32_t boot;      /* 0..DCC_WL_BOOT_MAX, darueber begrenzt / limited above */
    uint32_t attempt;   /* <try>, 0..DCC_WL_TRY_MAX */
    uint32_t seq;       /* 0..DCC_WL_SEQ_MAX */
    uint32_t ms;
    unsigned step;      /* enum dcc_wl_step, 1..23 */
    unsigned code;      /* enum dcc_wl_code */
    unsigned reason;    /* enum dcc_wl_reason */
    uint32_t n;         /* Zaehler / count, 0..DCC_WL_COUNT_MAX */
    uint32_t a, b;      /* Zahlen, hex / numbers, hex; nie Adressteile / never parts of an address */
};

/* Die drei Helfer schreiben nie ueber cap hinaus; passt etwas nicht, geben sie cap + 1 zurueck (und alles danach auch).
 * The three helpers never write beyond cap; when something does not fit they return cap + 1 (and so does everything after). */
static inline unsigned dcc_wl_put_text(char *out, unsigned cap, unsigned at, const char *text)
{
    if (at > cap || !text) return cap + 1u;
    while (*text) {
        if (at >= cap) return cap + 1u;
        out[at++] = *text++;
    }
    return at;
}

static inline unsigned dcc_wl_put_dec(char *out, unsigned cap, unsigned at, uint32_t v)
{
    char tmp[10];
    unsigned n = 0;
    if (at > cap) return cap + 1u;
    do { tmp[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    if (at + n > cap) return cap + 1u;
    while (n) out[at++] = tmp[--n];
    return at;
}

static inline unsigned dcc_wl_put_hex(char *out, unsigned cap, unsigned at, uint32_t v)
{
    static const char hex[] = "0123456789abcdef";
    char tmp[8];
    unsigned n = 0;
    if (at > cap) return cap + 1u;
    do { tmp[n++] = hex[v & 15u]; v >>= 4; } while (v);
    if (at + n > cap) return cap + 1u;
    while (n) out[at++] = tmp[--n];
    return at;
}

/* Schreibt eine Zeile (mit '\n' und 0) nach out, kein I/O. Gibt die Laenge ohne die 0 zurueck. 0 = nichts geschrieben: Schritt, Code oder Grund
 * stehen in keiner Tabelle, oder der Puffer ist zu klein (eine halbe Zeile waere schlimmer als keine). Zu grosse Zaehler werden begrenzt.
 * Writes one line (with '\n' and 0) into out, no I/O. Returns the length without the 0. 0 = nothing written: step, code or reason are in no table,
 * or the buffer is too small (half a line would be worse than none). Counters that are too big are limited. */
static inline unsigned dcc_wl_line_format(char *out, unsigned cap, const struct dcc_wl_line *l)
{
    char t[DCC_WL_LINE_MAX];
    const unsigned room = DCC_WL_LINE_MAX - 1u;   /* Platz fuer die 0 bleibt / room for the 0 is kept */
    const char *step, *code, *reason;
    unsigned n = 0, i;
    if (!out || !cap) return 0;
    out[0] = 0;
    if (!l) return 0;
    step = dcc_wl_step_name(l->step);
    code = dcc_wl_code_name(l->code);
    reason = dcc_wl_reason_name(l->reason);
    if (!step || !code || !reason) return 0;
    n = dcc_wl_put_text(t, room, n, "W1 ");
    n = dcc_wl_put_dec(t, room, n, l->boot > DCC_WL_BOOT_MAX ? DCC_WL_BOOT_MAX : l->boot);
    n = dcc_wl_put_text(t, room, n, " ");
    n = dcc_wl_put_dec(t, room, n, l->attempt > DCC_WL_TRY_MAX ? DCC_WL_TRY_MAX : l->attempt);
    n = dcc_wl_put_text(t, room, n, " ");
    n = dcc_wl_put_dec(t, room, n, l->seq > DCC_WL_SEQ_MAX ? DCC_WL_SEQ_MAX : l->seq);
    n = dcc_wl_put_text(t, room, n, " ");
    n = dcc_wl_put_dec(t, room, n, l->ms);
    n = dcc_wl_put_text(t, room, n, " ");
    n = dcc_wl_put_text(t, room, n, step);
    n = dcc_wl_put_text(t, room, n, " ");
    n = dcc_wl_put_text(t, room, n, code);
    n = dcc_wl_put_text(t, room, n, " ");
    n = dcc_wl_put_text(t, room, n, reason);
    n = dcc_wl_put_text(t, room, n, " n=");
    n = dcc_wl_put_dec(t, room, n, l->n > DCC_WL_COUNT_MAX ? DCC_WL_COUNT_MAX : l->n);
    n = dcc_wl_put_text(t, room, n, " a=");
    n = dcc_wl_put_hex(t, room, n, l->a);
    n = dcc_wl_put_text(t, room, n, " b=");
    n = dcc_wl_put_hex(t, room, n, l->b);
    n = dcc_wl_put_text(t, room, n, "\n");
    if (n > room || n + 1u > cap) return 0;
    for (i = 0; i < n; ++i) out[i] = t[i];
    out[n] = 0;
    return n;
}

/* Lesehelfer des Zerlegers: 1 = gelesen, *at steht dahinter / reading helpers of the parser: 1 = read, *at stands behind it */
static inline int dcc_wl_get_lit(const char *text, unsigned length, unsigned *at, const char *lit)
{
    unsigned i = *at;
    while (*lit) {
        if (i >= length || text[i] != *lit) return 0;
        ++i; ++lit;
    }
    *at = i;
    return 1;
}

static inline int dcc_wl_get_dec(const char *text, unsigned length, unsigned *at, uint32_t *value)
{
    uint32_t v = 0;
    unsigned i = *at;
    while (i < length && text[i] >= '0' && text[i] <= '9') {
        uint32_t d = (uint32_t)(text[i] - '0');
        if (v > 429496729u || (v == 429496729u && d > 5u)) return 0;   /* mehr als 32 Bit / more than 32 bits */
        v = v * 10u + d;
        ++i;
    }
    if (i == *at) return 0;
    *at = i; *value = v;
    return 1;
}

static inline int dcc_wl_get_hex(const char *text, unsigned length, unsigned *at, uint32_t *value)
{
    uint32_t v = 0;
    unsigned i = *at;
    while (i < length) {
        char c = text[i];
        uint32_t d;
        if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (uint32_t)(c - 'a') + 10u;
        else break;
        if (i - *at >= 8u) return 0;
        v = (v << 4) | d;
        ++i;
    }
    if (i == *at) return 0;
    *at = i; *value = v;
    return 1;
}

/* Laenge des Wortes ab at, bis Leerzeichen, Zeilenende oder Ende / length of the word from at, up to a blank, the line end or the end */
static inline unsigned dcc_wl_word_length(const char *text, unsigned length, unsigned at)
{
    unsigned i = at;
    while (i < length && text[i] != ' ' && text[i] != '\n') ++i;
    return i - at;
}

/* Liest genau die Zeile, die dcc_wl_line_format schreibt (mit '\n'): 1 = gueltig. Die Zeile wird neu gebildet und Byte fuer Byte verglichen, wie in
 * dcc_ap_parse: es gibt nur EINE Schreibweise, alles andere (fuehrende Nullen, Grossbuchstaben in hex, fremde Woerter, Anhang) faellt durch.
 * Reads exactly the line dcc_wl_line_format writes (with '\n'): 1 = valid. The line is built again and compared byte by byte, as dcc_ap_parse does:
 * there is ONE spelling only, everything else (leading zeros, upper-case hex, foreign words, a tail) is refused. */
static inline int dcc_wl_line_parse(const char *text, unsigned length, struct dcc_wl_line *l)
{
    char again[DCC_WL_LINE_MAX];
    struct dcc_wl_line t;
    unsigned at = 0, w, i;
    int id;
    if (!text || !l || length < 2u || length >= DCC_WL_LINE_MAX) return 0;
    if (!dcc_wl_get_lit(text, length, &at, "W1 ")) return 0;
    if (!dcc_wl_get_dec(text, length, &at, &t.boot) || !dcc_wl_get_lit(text, length, &at, " ")) return 0;
    if (!dcc_wl_get_dec(text, length, &at, &t.attempt) || !dcc_wl_get_lit(text, length, &at, " ")) return 0;
    if (!dcc_wl_get_dec(text, length, &at, &t.seq) || !dcc_wl_get_lit(text, length, &at, " ")) return 0;
    if (!dcc_wl_get_dec(text, length, &at, &t.ms) || !dcc_wl_get_lit(text, length, &at, " ")) return 0;
    w = dcc_wl_word_length(text, length, at);
    if ((id = dcc_wl_step_find(text + at, w)) < 0) return 0;
    t.step = (unsigned)id; at += w;
    if (!dcc_wl_get_lit(text, length, &at, " ")) return 0;
    w = dcc_wl_word_length(text, length, at);
    if ((id = dcc_wl_code_find(text + at, w)) < 0) return 0;
    t.code = (unsigned)id; at += w;
    if (!dcc_wl_get_lit(text, length, &at, " ")) return 0;
    w = dcc_wl_word_length(text, length, at);
    if ((id = dcc_wl_reason_find(text + at, w)) < 0) return 0;
    t.reason = (unsigned)id; at += w;
    if (!dcc_wl_get_lit(text, length, &at, " n=") || !dcc_wl_get_dec(text, length, &at, &t.n)) return 0;
    if (!dcc_wl_get_lit(text, length, &at, " a=") || !dcc_wl_get_hex(text, length, &at, &t.a)) return 0;
    if (!dcc_wl_get_lit(text, length, &at, " b=") || !dcc_wl_get_hex(text, length, &at, &t.b)) return 0;
    if (!dcc_wl_get_lit(text, length, &at, "\n") || at != length) return 0;
    if (dcc_wl_line_format(again, sizeof(again), &t) != length) return 0;
    for (i = 0; i < length; ++i) if (again[i] != text[i]) return 0;
    *l = t;
    return 1;
}

/* ---- Anhaengen an eine Datei / appending to a file ---- */

#ifndef DCC_WL_JOURNAL_RAM
#define DCC_WL_JOURNAL_RAM "/dev/shmem/mst2-eu-wl-journal.txt"
#endif
#ifndef DCC_WL_LOG
#define DCC_WL_LOG "/persistence/mst2-eu-wl.log"
#endif
#define DCC_WL_JOURNAL_RAM_LIMIT 32768u
#define DCC_WL_LOG_LIMIT 16384u
#define DCC_WL_PATH_MAX 128u

#define DCC_WL_FULL_STOP 0     /* voll = nichts mehr schreiben (RAM: die fruehen Zeilen zaehlen) / full = write no more (RAM: the early lines count) */
#define DCC_WL_FULL_ROTATE 1   /* voll = nach <Pfad>.1 schieben und neu beginnen / full = move to <path>.1 and start again */

/* Haengt die Zeile an path an. debug_on = 0: es geschieht NICHTS, keine Datei wird geoeffnet, gelesen oder angelegt. Der Aufrufer entscheidet das
 * aus der Markerdatei (dcc_debug_on()); hier steht bewusst kein eigener Blick danach, damit dieser Kopf ohne Dateizugriff pruefbar bleibt.
 * Die Datei wird nie groesser als limit. sync = 1: fsync vor der Rueckkehr (nur fuer /persistence sinnvoll).
 * Rueckgabe: 1 = geschrieben, 0 = nichts geschrieben (debug aus oder Datei voll), -1 = Fehler (Zeile ungueltig, Pfad zu lang, open/write scheiterte).
 * Appends the line to path. debug_on = 0: NOTHING happens, no file is opened, read or created. The caller decides that from the marker file
 * (dcc_debug_on()); on purpose this header does not look for it itself, so it stays testable without file access.
 * The file never grows beyond limit. sync = 1: fsync before returning (useful for /persistence only).
 * Returns 1 = written, 0 = nothing written (debug off or file full), -1 = error (invalid line, path too long, open/write failed). */
static inline int dcc_wl_append(int debug_on, const char *path, unsigned limit, int when_full, int sync, const struct dcc_wl_line *l)
{
    char line[DCC_WL_LINE_MAX], old[DCC_WL_PATH_MAX];
    unsigned n, p = 0;
    off_t end;
    int fd, ok;
    if (!debug_on) return 0;
    if (!path || !path[0]) return -1;
    n = dcc_wl_line_format(line, sizeof(line), l);
    if (!n) return -1;
    if (n > limit) return 0;
    while (path[p]) { if (p + 3u >= sizeof(old)) return -1; old[p] = path[p]; ++p; }   /* Platz fuer ".1" und 0 / room for ".1" and 0 */
    old[p] = '.'; old[p + 1u] = '1'; old[p + 2u] = 0;
    fd = open(path, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return -1;
    end = lseek(fd, 0, SEEK_END);
    if (end < 0) { close(fd); return -1; }
    if ((unsigned long)end + n > limit) {
        close(fd);
        if (when_full != DCC_WL_FULL_ROTATE) return 0;
        if (rename(path, old) != 0) {   /* kein Umbenennen: lieber neu beginnen als wachsen / no rename: start again rather than grow */
            fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) return -1;
            close(fd);
        }
        fd = open(path, O_WRONLY | O_CREAT, 0644);
        if (fd < 0) return -1;
        end = lseek(fd, 0, SEEK_END);
        if (end < 0 || (unsigned long)end + n > limit) { close(fd); return end < 0 ? -1 : 0; }
    }
    ok = write(fd, line, n) == (ssize_t)n;
    if (ok && sync) (void)fsync(fd);
    close(fd);
    return ok ? 1 : -1;
}

/* Die Zeile in beide Dateien des Bauplans: RAM (haelt bei 32 KiB an) und /persistence (wechselt bei 16 KiB nach .1, mit fsync).
 * Bit 0 = RAM geschrieben, Bit 1 = /persistence geschrieben; debug_on = 0 gibt 0 und fasst nichts an.
 * The line into both files of the build plan: RAM (stops at 32 KiB) and /persistence (rotates at 16 KiB to .1, with fsync).
 * Bit 0 = RAM written, bit 1 = /persistence written; debug_on = 0 returns 0 and touches nothing. */
static inline unsigned dcc_wl_journal(int debug_on, const struct dcc_wl_line *l)
{
    unsigned done = 0;
    if (!debug_on) return 0;
    if (dcc_wl_append(1, DCC_WL_JOURNAL_RAM, DCC_WL_JOURNAL_RAM_LIMIT, DCC_WL_FULL_STOP, 0, l) == 1) done |= 1u;
    if (dcc_wl_append(1, DCC_WL_LOG, DCC_WL_LOG_LIMIT, DCC_WL_FULL_ROTATE, 1, l) == 1) done |= 2u;
    return done;
}

/* ---- die Leiter / the ladder ----
 *
 * Satz (24 Bytes ASCII, gebaut wie der in dcc_ap.h): "W1 L05 K01 S07 C03 3F2A\n" = Kennung, Stand, Striche, letzter Schritt, letzter Code, Pruefwert.
 * Record (24 bytes of ASCII, built like the one in dcc_ap.h): tag, level, strikes, last step, last code, 16-bit check value.
 *   level    hoechster Schritt, der OK endete und seither nicht scheiterte (0..22) / highest step that ended OK and has not failed since
 *   strikes  Fehlschlaege in Folge am Schritt level + 1 (0..3) / failures in a row at step level + 1
 *   last     Schritt des letzten Ereignisses (0 = noch keins) / step of the last event (0 = none yet)
 *   code     Code des letzten Ereignisses; BEGIN beim Start eines Prozesses heisst: der Schritt endete nie / code of the last event; BEGIN found at
 *            the start of a process means: the step never ended
 *
 * Regel: DCC_WL_STRIKES_MAX Striche am selben Schritt sperren ihn. Die Kette bleibt dann UNTER ihm (Schritte bis level), bis der Satz geloescht wird
 * (Neuinstallation). Nichts hier hebt die Sperre von selbst. Scheitert unter einer Sperre ein tieferer Schritt, rutscht die Sperre dorthin.
 * Rule: DCC_WL_STRIKES_MAX strikes at the same step bar it. The chain then stays BELOW it (steps up to level) until the record is cleared (renewed
 * install). Nothing here lifts the bar by itself. When a lower step fails under a bar, the bar moves down to it.
 *
 * Warum der gesperrte Schritt nicht eigens im Satz steht: der Bauplan gibt genau vier Felder vor. Ein Fehlschlag am Schritt Y setzt level auf Y - 1,
 * also ist der Schritt der Striche immer level + 1, auch wenn "last" inzwischen ein anderer ist (jeder neue Versuch beginnt wieder bei S01).
 * Why the barred step is not a field of its own: the build plan gives exactly four fields. A failure at step Y sets level to Y - 1, so the step the
 * strikes belong to is always level + 1, even when "last" is another one by then (every new attempt starts at S01 again).
 *
 * ANNAHME: als Strich zaehlen TMO, REFUSED, MISMATCH, ERR und ein BEGIN ohne Ergebnis (Absturz). KEIN Strich: SKIP, NOFACT, NOTSENT_PERSIST, ABORT
 * (Tor oder Voraussetzung, kein Fehler des Schritts) und DOWN (Kanal NACH Erfolg verloren: das Telefon geht weg, das ist Alltag).
 * ASSUMPTION: TMO, REFUSED, MISMATCH, ERR and a BEGIN without a result (crash) count as a strike. NO strike: SKIP, NOFACT, NOTSENT_PERSIST, ABORT
 * (a gate or a precondition, not a fault of the step) and DOWN (channel lost AFTER success: the phone walks away, that is daily life).
 * Folge fuer den Aufrufer: ein Schritt, der nur auf das Telefon wartet, darf sein BEGIN erst schreiben, wenn das Ereignis da ist, sonst sperrt ein
 * fehlendes Telefon die Kette. / Consequence for the caller: a step that only waits for the phone writes its BEGIN when the event is there,
 * otherwise an absent phone bars the chain.
 *
 * ANNAHME: der Rueckweg S23 steht ausserhalb der Leiter. Er ist immer erlaubt und bekommt nie einen Strich: ein geaendertes Modul stehen zu lassen
 * waere schlimmer als ein scheiternder Rueckweg. Stuerzt S23 selbst ab, greifen die Absturzmarken von dcc_guard.h fuer den ganzen Teil.
 * ASSUMPTION: the way back S23 stands outside the ladder. It is always allowed and never gets a strike: leaving a changed module behind would be
 * worse than a failing way back. When S23 itself crashes, the crash marks of dcc_guard.h act for the whole part. */

#ifndef DCC_WL_LADDER
#define DCC_WL_LADDER "/persistence/mst2-eu-wl.dat"
#endif
#define DCC_WL_RECORD 24u
#define DCC_WL_STRIKES_MAX 3u

struct dcc_wl_rec {
    unsigned level;     /* 0..DCC_WL_LEVEL_MAX */
    unsigned strikes;   /* 0..DCC_WL_STRIKES_MAX */
    unsigned last;      /* 0..DCC_WL_STEP_MAX */
    unsigned code;      /* enum dcc_wl_code */
};

struct dcc_wl_event {
    unsigned step;      /* enum dcc_wl_step */
    unsigned code;      /* enum dcc_wl_code; dcc_wl_decide sieht nur den Schritt an / dcc_wl_decide looks at the step only */
};

static inline unsigned dcc_wl_check(const char *text, unsigned length)
{
    unsigned h = 0x57C3u, i;   /* anderer Startwert als dcc_boot_check() und dcc_ap_check(): die drei Dateien sind nicht verwechselbar / another start value */
    for (i = 0; i < length; ++i) h = (h * 31u + (unsigned char)text[i]) & 0xFFFFu;
    return h;
}

/* Von unten, ohne Striche: Neuinstallation und jeder beschaedigte Satz / from the bottom, no strikes: fresh install and every damaged record */
static inline void dcc_wl_rec_fresh(struct dcc_wl_rec *r)
{
    r->level = 0; r->strikes = 0; r->last = DCC_WL_S_NONE; r->code = DCC_WL_BEGIN;
}

/* 1 = die vier Werte koennen aus dieser Leiter stammen / 1 = the four values can come from this ladder */
static inline int dcc_wl_rec_sane(const struct dcc_wl_rec *r)
{
    if (!r) return 0;
    if (r->level > DCC_WL_LEVEL_MAX || r->strikes > DCC_WL_STRIKES_MAX || r->last > DCC_WL_STEP_MAX || r->code >= DCC_WL_CODE_COUNT) return 0;
    if (r->last == DCC_WL_S_NONE && r->code != DCC_WL_BEGIN) return 0;
    if (r->strikes && r->level + 1u > DCC_WL_LEVEL_MAX) return 0;   /* Striche gehoeren zu level + 1, und das ist nie S23 / strikes belong to level + 1, never S23 */
    return 1;
}

/* out braucht DCC_WL_RECORD + 1 Bytes; gibt DCC_WL_RECORD zurueck. Zu grosse Werte werden begrenzt, nicht umgebrochen.
 * out must hold DCC_WL_RECORD + 1 bytes; returns DCC_WL_RECORD. Values above the field are limited, not wrapped. */
static inline unsigned dcc_wl_rec_encode(char *out, const struct dcc_wl_rec *r)
{
    static const char hex[] = "0123456789ABCDEF";
    unsigned level = r->level > 99u ? 99u : r->level, strikes = r->strikes > 99u ? 99u : r->strikes;
    unsigned last = r->last > 99u ? 99u : r->last, code = r->code > 99u ? 99u : r->code, h;
    out[0] = 'W'; out[1] = '1'; out[2] = ' ';
    out[3] = 'L'; out[4] = (char)('0' + level / 10u); out[5] = (char)('0' + level % 10u); out[6] = ' ';
    out[7] = 'K'; out[8] = (char)('0' + strikes / 10u); out[9] = (char)('0' + strikes % 10u); out[10] = ' ';
    out[11] = 'S'; out[12] = (char)('0' + last / 10u); out[13] = (char)('0' + last % 10u); out[14] = ' ';
    out[15] = 'C'; out[16] = (char)('0' + code / 10u); out[17] = (char)('0' + code % 10u); out[18] = ' ';
    h = dcc_wl_check(out, 19u);
    out[19] = hex[(h >> 12) & 15u]; out[20] = hex[(h >> 8) & 15u]; out[21] = hex[(h >> 4) & 15u]; out[22] = hex[h & 15u];
    out[23] = '\n'; out[24] = 0;
    return DCC_WL_RECORD;
}

/* 1 = gueltiger Satz. 0 = beschaedigt: *r steht dann auf "von unten, keine Striche", nie auf halb gelesenen Werten.
 * 1 = valid record. 0 = damaged: *r is then "from the bottom, no strikes", never half-read values. */
static inline int dcc_wl_rec_decode(const char *text, unsigned length, struct dcc_wl_rec *r)
{
    char again[DCC_WL_RECORD + 1u];
    struct dcc_wl_rec t;
    unsigned i;
    dcc_wl_rec_fresh(r);
    if (!text || length != DCC_WL_RECORD) return 0;
    if (text[0] != 'W' || text[1] != '1' || text[2] != ' ' || text[3] != 'L' || text[6] != ' ' || text[7] != 'K' || text[10] != ' ' ||
        text[11] != 'S' || text[14] != ' ' || text[15] != 'C' || text[18] != ' ' || text[23] != '\n') return 0;
    for (i = 4; i < 18u; i += 4u) if (text[i] < '0' || text[i] > '9' || text[i + 1u] < '0' || text[i + 1u] > '9') return 0;
    t.level = (unsigned)(text[4] - '0') * 10u + (unsigned)(text[5] - '0');
    t.strikes = (unsigned)(text[8] - '0') * 10u + (unsigned)(text[9] - '0');
    t.last = (unsigned)(text[12] - '0') * 10u + (unsigned)(text[13] - '0');
    t.code = (unsigned)(text[16] - '0') * 10u + (unsigned)(text[17] - '0');
    if (!dcc_wl_rec_sane(&t)) return 0;
    dcc_wl_rec_encode(again, &t);
    for (i = 0; i < DCC_WL_RECORD; ++i) if (again[i] != text[i]) return 0;
    *r = t;
    return 1;
}

/* 1 = dieser Code ist ein Strich (siehe ANNAHME oben) / 1 = this code is a strike (see ASSUMPTION above) */
static inline int dcc_wl_code_is_strike(unsigned code)
{
    return code == DCC_WL_TMO || code == DCC_WL_REFUSED || code == DCC_WL_MISMATCH || code == DCC_WL_ERR;
}

/* 0 = keine Sperre, sonst der gesperrte Schritt / 0 = no bar, else the barred step */
static inline unsigned dcc_wl_barred_step(const struct dcc_wl_rec *r)
{
    if (!dcc_wl_rec_sane(r)) return 0;
    return r->strikes >= DCC_WL_STRIKES_MAX ? r->level + 1u : 0u;
}

/* Darf die Kette den Schritt e->step versuchen? 1 = ja, 0 = nein (der Aufrufer schreibt "Sxx ABORT strikes"). Reine Funktion.
 * Ein beschaedigter Satz (NULL oder unmoegliche Werte) gilt als "von unten, keine Striche". Der Rueckweg S23 ist immer erlaubt.
 * May the chain try step e->step? 1 = yes, 0 = no (the caller writes "Sxx ABORT strikes"). Pure function.
 * A damaged record (NULL or impossible values) counts as "from the bottom, no strikes". The way back S23 is always allowed. */
static inline int dcc_wl_decide(const struct dcc_wl_rec *r, const struct dcc_wl_event *e)
{
    unsigned barred;
    if (!e || e->step < 1u || e->step > DCC_WL_STEP_MAX) return 0;
    if (e->step == DCC_WL_STEP_BACK) return 1;
    barred = dcc_wl_barred_step(r);
    return !barred || e->step < barred;
}

#define DCC_WL_F_STRIKE 1u    /* das Ereignis war ein Strich / the event was a strike */
#define DCC_WL_F_BARRED 2u    /* es hat eine Sperre gesetzt oder nach unten geschoben / it set a bar or moved one down */
#define DCC_WL_F_CLEARED 4u   /* es hat offene Striche geloescht / it cleared pending strikes */
#define DCC_WL_F_UP 8u        /* der Stand stieg / the level rose */

/* Ein Fehlschlag am Schritt step (1..22) / one failure at step (1..22) */
static inline unsigned dcc_wl_rec_strike(struct dcc_wl_rec *r, unsigned step)
{
    unsigned flags = DCC_WL_F_STRIKE;
    if (r->strikes >= DCC_WL_STRIKES_MAX) {             /* gesperrt: die Sperre geht hoechstens nach unten / barred: the bar can only move down */
        if (step <= r->level) { r->level = step - 1u; flags |= DCC_WL_F_BARRED; }
        return flags;
    }
    if (r->strikes && step == r->level + 1u) ++r->strikes;
    else { r->strikes = 1; r->level = step - 1u; }      /* ein anderer Schritt: die Zaehlung beginnt dort neu / another step: the count starts there */
    if (r->strikes >= DCC_WL_STRIKES_MAX) flags |= DCC_WL_F_BARRED;
    return flags;
}

/* Traegt ein Ereignis in den Satz ein (BEGIN vor dem Handeln, genau ein Ergebnis danach). Gibt DCC_WL_F_* zurueck. Reine Funktion; ein beschaedigter
 * Satz wird erst auf "von unten" gesetzt. Ein Ereignis mit unbekanntem Schritt oder Code aendert nichts.
 * Enters an event into the record (BEGIN before acting, exactly one result after). Returns DCC_WL_F_*. Pure function; a damaged record is first set
 * to "from the bottom". An event with an unknown step or code changes nothing. */
static inline unsigned dcc_wl_rec_apply(struct dcc_wl_rec *r, const struct dcc_wl_event *e)
{
    unsigned flags = 0;
    if (!r || !e || e->step < 1u || e->step > DCC_WL_STEP_MAX || e->code >= DCC_WL_CODE_COUNT) return 0;
    if (!dcc_wl_rec_sane(r)) dcc_wl_rec_fresh(r);
    r->last = e->step; r->code = e->code;
    if (e->step == DCC_WL_STEP_BACK) return 0;          /* ausserhalb der Leiter / outside the ladder */
    if (e->code == DCC_WL_OK) {
        if (r->strikes >= DCC_WL_STRIKES_MAX) return 0; /* gesperrt: nichts steigt / barred: nothing rises */
        if (e->step > r->level) {
            if (r->strikes) { r->strikes = 0; flags |= DCC_WL_F_CLEARED; }   /* der Schritt der Striche (level + 1) oder einer darueber ging gut / it went well */
            r->level = e->step; flags |= DCC_WL_F_UP;
        }
        return flags;
    }
    if (dcc_wl_code_is_strike(e->code)) return dcc_wl_rec_strike(r, e->step);
    return 0;
}

/* Einmal beim Start eines Prozesses, nach dem Lesen: steht im Satz ein BEGIN ohne Ergebnis, endete der Schritt nie (Absturz, Reset): ein Strich.
 * Der Code wird dabei ABORT, damit derselbe Absturz beim naechsten Start nicht noch einmal zaehlt. Bit 0 = offener Schritt gefunden und gezaehlt,
 * Bit 1 = der Schritt ist jetzt gesperrt. Ein offenes S23 zaehlt nicht (ausserhalb der Leiter), sein Code wird trotzdem ABORT.
 * Once at the start of a process, after reading: a BEGIN without a result in the record means the step never ended (crash, reset): one strike.
 * The code becomes ABORT, so the same crash does not count again at the next start. Bit 0 = an open step was found and counted, bit 1 = the step is
 * barred now. An open S23 does not count (outside the ladder); its code becomes ABORT all the same. */
static inline unsigned dcc_wl_rec_start(struct dcc_wl_rec *r)
{
    unsigned bits = 0;
    if (!r) return 0;
    if (!dcc_wl_rec_sane(r)) { dcc_wl_rec_fresh(r); return 0; }
    if (r->last == DCC_WL_S_NONE || r->code != DCC_WL_BEGIN) return 0;
    r->code = DCC_WL_ABORT;
    if (r->last == DCC_WL_STEP_BACK) return 0;
    (void)dcc_wl_rec_strike(r, r->last);
    bits |= 1u;
    if (r->strikes >= DCC_WL_STRIKES_MAX) bits |= 2u;
    return bits;
}

/* ---- Dauerhaftigkeit der Modulbefehle / persistence of the module commands ----
 *
 * Eignerregel: nichts wird ans Modul gesendet, das dort eine Einstellung dauerhaft aendern KOENNTE, solange das Gegenteil nicht bewiesen ist.
 * Owner rule: nothing is sent to the module that COULD change a setting there for good, as long as the opposite is not proven.
 * Beobachten (send = 0) sendet nichts und ist darum immer fluechtig. / Observing (send = 0) sends nothing and is therefore always volatile. */

enum dcc_wl_persist {
    DCC_WL_VOLATILE = 0,          /* aendert nichts ueber einen Neustart des Moduls hinaus / changes nothing beyond a restart of the module */
    DCC_WL_PERSISTENT_UNPROVEN,   /* koennte dauerhaft sein, nicht bewiesen / could be persistent, not proven */
    DCC_WL_UNKNOWN                /* steht in keiner Tabelle / in no table */
};

#define DCC_WL_CMD_SERVICE_ID 0x6205u   /* Dienstkennung setzen / set the service identifier (S05, S06, S23) */
#define DCC_WL_CMD_DATA_SEND 0x6200u    /* Datenbytes auf dem seriellen Kanal / data bytes on the serial channel (S11) */
#define DCC_WL_CMD_DISCONNECT 0x0309u   /* Verbindung der Funktion 1 beenden / end the link of function 1 (S23) */

static inline int dcc_wl_persist_class(unsigned id, int send)
{
    if (!send) return DCC_WL_VOLATILE;
    switch (id) {
    /* Kein Rueckleseweg bekannt; dass PhoneServer seine Dienstmasken bei jedem Start sendet, ist nur ein Hinweis auf ein fluechtiges Modul.
     * No readback is known; that PhoneServer sends its service masks at every start is only a hint at a volatile module. */
    case DCC_WL_CMD_SERVICE_ID: return DCC_WL_PERSISTENT_UNPROVEN;
    /* ANNAHME: Nutzdaten eines offenen Kanals, das Modul speichert davon nichts. / ASSUMPTION: payload of an open channel, the module stores none of it. */
    case DCC_WL_CMD_DATA_SEND: return DCC_WL_VOLATILE;
    /* ANNAHME: beendet nur eine laufende Verbindung, aendert keine Einstellung. / ASSUMPTION: only ends a running link, changes no setting. */
    case DCC_WL_CMD_DISCONNECT: return DCC_WL_VOLATILE;
    default: return DCC_WL_UNKNOWN;
    }
}

/* Die Frage des Senders vor JEDEM eigenen Befehl: 1 = darf gesendet werden. 0 = zurueckhalten; *code und *reason sind dann, was er ins Protokoll
 * schreibt (NOTSENT_PERSIST mit "persist" oder "unknown"). Bei 1 bleiben sie unberuehrt.
 * The sender's question before EVERY command of its own: 1 = may be sent. 0 = withhold; *code and *reason are then what it writes into the journal
 * (NOTSENT_PERSIST with "persist" or "unknown"). With 1 they are left alone. */
static inline int dcc_wl_send_allowed(unsigned id, unsigned *code, unsigned *reason)
{
    int cls = dcc_wl_persist_class(id, 1);
    if (cls == DCC_WL_VOLATILE) return 1;
    if (code) *code = DCC_WL_NOTSENT_PERSIST;
    if (reason) *reason = cls == DCC_WL_PERSISTENT_UNPROVEN ? DCC_WL_R_PERSIST : DCC_WL_R_UNKNOWN;
    return 0;
}

#endif
