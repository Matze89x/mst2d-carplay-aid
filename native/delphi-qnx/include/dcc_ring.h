#ifndef DCC_RING_H
#define DCC_RING_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Byte-Ring fuer genau EINEN Schreiber und EINEN Leser in einem gemeinsamen Speicherblock (0.6.0, Schritte S10/S11).
 * Byte ring for exactly ONE writer and ONE reader in a shared memory block (0.6.0, steps S10/S11).
 *
 * Warum: die Bytes der Funkstrecke laufen zwischen zwei Prozessen (PhoneServer-Teil und zweites mm-ipod), ein Ring je Richtung
 * (/dev/shmem/mst2_eu_wl_rx und _tx). Beide Prozesse koennen unabhaengig starten, abstuerzen und neu starten; keiner darf den anderen
 * dabei aufhalten oder mitreissen. Darum: keine Sperre, kein Zeiger im Block, nie blockieren, nie Speicher holen.
 * Why: the bytes of the wireless link run between two processes (the PhoneServer part and the second mm-ipod), one ring per direction
 * (/dev/shmem/mst2_eu_wl_rx and _tx). Both processes may start, crash and restart independently; neither may hold up or take down the
 * other. Hence: no lock, no pointer inside the block, never block, never allocate.
 *
 * Keine Ein-/Ausgabe hier: der Aufrufer legt den Block an (shm_open/mmap) und reicht Adresse und Groesse herein. So prueft der
 * Rechnertest dieselbe Logik auf einem gewoehnlichen Feld.
 * No I/O here: the caller maps the block (shm_open/mmap) and passes address and size. So the host test checks the same logic on a
 * plain array.
 *
 * Block = Kopf (DCC_RING_HEAD_BYTES, 16 Worte zu 32 Bit) + Daten (capacity Bytes, Zweierpotenz).
 * Block = head (DCC_RING_HEAD_BYTES, 16 words of 32 bits) + data (capacity bytes, a power of two).
 *   Wort / word   Besitzer / owner    Inhalt / content
 *   0  magic      init               "DCR1"
 *   1  version    init               DCC_RING_VERSION
 *   2  capacity   init               Datenbytes / data bytes
 *   3  cap_not    init               ~capacity (ein einzelnes gekipptes Wort faellt auf / a single flipped word shows)
 *   4  write      Schreiber/writer   frei laufender Zaehler, Platz = write & (capacity-1) / free-running counter
 *   5  wgen       Schreiber/writer   Generation, bei jedem Anhaengen +1, nie 0 / generation, +1 per attach, never 0
 *   6  wbase      Schreiber/writer   write-Stand, an dem diese Generation begann / write value at which this generation began
 *   7  wclosed    Schreiber/writer   0 offen, 1 geschlossen / 0 open, 1 closed
 *   8  high       Schreiber/writer   Hoechststand der Fuellung in dieser Generation / high-water mark of this generation
 *   12 read       Leser/reader       frei laufender Zaehler / free-running counter
 *   13 rgen       Leser/reader       Generation
 *   14 rclosed    Leser/reader       0 offen, 1 geschlossen
 *   9-11, 15      -                  frei, 0 / reserved, 0
 * Das "closed" der Aufgabe ist in zwei Worte geteilt, damit jedes Wort nur EINEN Schreiber hat (ohne Sperre gaebe es sonst verlorene Aenderungen).
 * The task's "closed" flag is split into two words so that every word has ONE writer only (without a lock updates would get lost otherwise).
 *
 * Vertrauen: jede Seite haelt ihre eigenen Werte (Index, Generation, geschlossen, Kapazitaet, Maske) privat in struct dcc_ring und liest sie
 * NIE aus dem Block zurueck. Alles, was aus dem Block gelesen wird, gilt als unzuverlaessig: der Platz im Datenfeld entsteht nur aus dem
 * privaten Index und der privaten Maske, die Menge wird gegen die private Kapazitaet geprueft. Ein kaputter Kopf kann darum zu keinem
 * Zugriff ausserhalb des Blocks fuehren; er wird gezaehlt (faults, fault_count) und, soweit es die eigenen Worte sind, zurueckgeschrieben.
 * Trust: each side keeps its own values (index, generation, closed, capacity, mask) privately in struct dcc_ring and NEVER reads them
 * back from the block. Everything read from the block is untrusted: the place in the data field comes from the private index and the
 * private mask only, the amount is checked against the private capacity. A damaged head can therefore never lead to an access outside
 * the block; it is counted (faults, fault_count) and, where the words are the own ones, written back.
 *
 * Neustart: wer sich anhaengt, erhoeht seine Generation. Die andere Seite sieht den Wechsel beim naechsten Aufruf:
 *   Schreiber neu  -> der Leser verwirft alles vor wbase (alte, vielleicht halbe Nachricht) und meldet den Neustart
 *   Leser neu      -> der Leser verwirft beim Anhaengen selbst alles Vorhandene; der Schreiber meldet den Neustart
 * Ebenso gemeldet wird eine Luecke im Strom nach einem beschaedigten Indexwort (siehe dcc_ring_fill).
 * Solange der Neustart nicht mit dcc_ring_take_restart() abgeholt ist, nehmen dcc_ring_write() und dcc_ring_read() nichts an und geben
 * nichts heraus (Rueckgabe 0): die Schicht darueber muss ihren Verbindungszustand erst zuruecksetzen. Auch das ERSTE Anhaengen der
 * anderen Seite wird so gemeldet.
 * Restart: whoever attaches raises its generation. The other side sees the change at its next call:
 *   writer new  -> the reader drops everything before wbase (old, maybe half a message) and reports the restart
 *   reader new  -> the reader itself drops everything present when it attaches; the writer reports the restart
 * A gap in the stream after a damaged index word is reported the same way (see dcc_ring_fill).
 * Until the restart has been taken with dcc_ring_take_restart(), dcc_ring_write() and dcc_ring_read() accept and deliver nothing
 * (return 0): the layer above has to reset its link state first. The FIRST attach of the other side is reported the same way.
 *
 * Gemeinsame Worte wie in dcc_ap.h (struct dcc_ap_run) und src/ve_feed.c: "volatile" Worte zu 32 Bit, davor/danach __sync_synchronize();
 * keine __sync_fetch_and_*-Aufrufe (die braeuchten auf manchen Zielen die Laufzeitbibliothek des Compilers, die es hier nicht gibt).
 * Shared words as in dcc_ap.h (struct dcc_ap_run) and src/ve_feed.c: "volatile" 32-bit words with __sync_synchronize() around them;
 * no __sync_fetch_and_* calls (on some targets they would need the compiler runtime library, which does not exist here).
 * ANNAHME: ein ausgerichtetes 32-Bit-Wort wird auf dem Radio (ARMv7) in einem Stueck gelesen und geschrieben.
 * ASSUMPTION: an aligned 32-bit word is read and written in one piece on the radio (ARMv7).
 * ANNAHME: beide Prozesse bilden dasselbe Objekt mit MAP_SHARED ab, und QNX 6.5 zeigt beiden dieselben Seiten ohne Verzug.
 * ASSUMPTION: both processes map the same object with MAP_SHARED, and QNX 6.5 shows both the same pages without delay.
 * ANNAHME: nur EIN Prozess ruft dcc_ring_init() (wer die Datei mit O_EXCL anlegt), und je Rolle haengt hoechstens einer am Ring.
 * Ein zweiter Schreiber oder Leser wird nicht verhindert, er faellt nur als Fehler DCC_RING_F_OWN_* auf.
 * ASSUMPTION: only ONE process calls dcc_ring_init() (the one that creates the file with O_EXCL), and at most one is attached per role.
 * A second writer or reader is not prevented; it only shows as a fault DCC_RING_F_OWN_*.
 *
 * Datenschutz: der Ring traegt Nutzbytes der Funkstrecke (iAP2). Nach aussen gibt es fuer Journal und Zaehler nur Zahlen
 * (struct dcc_ring_stats: Groessen, Zaehler, Bits). Keine Funktion hier bildet Text, und keine ausser dcc_ring_read() gibt Ringbytes
 * heraus; Adressen, Namen und Schluessel koennen ueber diese Schnittstelle also in keine Journalzeile geraten.
 * Die Ringdateien heissen mit Unterstrich (mst2_eu_wl_*), das Muster der Logger-Karte (mst2-eu-*) erfasst sie nicht.
 * Privacy: the ring carries payload bytes of the wireless link (iAP2). For journal and counters only numbers leave it
 * (struct dcc_ring_stats: sizes, counters, bits). No function here builds text, and none except dcc_ring_read() hands out ring bytes;
 * so addresses, names and keys cannot get into a journal line through this interface.
 * The ring files are named with underscores (mst2_eu_wl_*), the pattern of the logger card (mst2-eu-*) does not match them. */

#define DCC_RING_MAGIC 0x31524344u      /* "DCR1" */
#define DCC_RING_VERSION 1u
#define DCC_RING_HEAD_WORDS 16u
#define DCC_RING_HEAD_BYTES 64u
#define DCC_RING_CAP_MIN 16u
#define DCC_RING_CAP_MAX 0x100000u      /* 1 MiB: mehr braucht die Strecke nie, und die Rechnung bleibt weit unter 2^31 / the link never needs more, and the arithmetic stays far below 2^31 */

enum {
    DCC_RING_W_MAGIC = 0, DCC_RING_W_VERSION = 1, DCC_RING_W_CAPACITY = 2, DCC_RING_W_CAP_NOT = 3,
    DCC_RING_W_WRITE = 4, DCC_RING_W_WGEN = 5, DCC_RING_W_WBASE = 6, DCC_RING_W_WCLOSED = 7, DCC_RING_W_HIGH = 8,
    DCC_RING_W_READ = 12, DCC_RING_W_RGEN = 13, DCC_RING_W_RCLOSED = 14
};

enum { DCC_RING_WRITER = 1, DCC_RING_READER = 2 };

/* Rueckgaben von init/attach / results of init/attach */
enum { DCC_RING_OK = 0, DCC_RING_E_ARG = -1, DCC_RING_E_MAGIC = -2, DCC_RING_E_VERSION = -3, DCC_RING_E_CAPACITY = -4 };

/* Fehlerbits (bleiben stehen, bis neu angehaengt wird) / fault bits (they stay until the next attach) */
#define DCC_RING_F_MAGIC 0x001u         /* Kopf: Kennung / head: magic */
#define DCC_RING_F_VERSION 0x002u
#define DCC_RING_F_CAPACITY 0x004u      /* capacity oder cap_not anders als beim Anhaengen / differs from attach time */
#define DCC_RING_F_OWN_INDEX 0x008u     /* das eigene Indexwort wurde von fremder Hand geaendert / the own index word was changed by someone else */
#define DCC_RING_F_OWN_GEN 0x010u
#define DCC_RING_F_OWN_CLOSED 0x020u
#define DCC_RING_F_HIGH 0x040u
#define DCC_RING_F_BASE 0x080u
#define DCC_RING_F_PEER_INDEX 0x100u    /* der Index der anderen Seite ergibt eine unmoegliche Fuellung / the other side's index gives an impossible fill */
#define DCC_RING_F_PEER_CLOSED 0x200u   /* weder 0 noch 1 / neither 0 nor 1 */

/* dcc_ring_closed() */
#define DCC_RING_CLOSED_OWN 1u
#define DCC_RING_CLOSED_PEER 2u

/* Privat je Prozess, liegt NICHT im Block / private per process, NOT inside the block */
struct dcc_ring {
    volatile uint32_t *head;
    uint8_t *data;
    uint32_t capacity, mask;
    uint32_t role;          /* 0 = nicht angehaengt / not attached */
    uint32_t index;         /* eigener Zaehler: write (Schreiber) oder read (Leser) / own counter */
    uint32_t gen;           /* eigene Generation / own generation */
    uint32_t base;          /* nur Schreiber / writer only */
    uint32_t high;          /* nur Schreiber / writer only */
    uint32_t closed;        /* eigene Seite geschlossen / own side closed */
    uint32_t peer_gen;      /* zuletzt gesehene Generation der anderen Seite / last seen generation of the other side */
    uint32_t restart;       /* 1 = Neustart der anderen Seite noch nicht abgeholt / restart of the other side not taken yet */
    uint32_t restarts;      /* wie oft / how often */
    uint32_t unsettled;     /* nur Leser: Generationswechsel gesehen, wbase noch nicht sicher gelesen / reader only: generation change seen, wbase not read safely yet */
    uint32_t faults;        /* DCC_RING_F_* */
    uint32_t fault_count;
};

/* Nur Zahlen: das ist alles, was ein Journal oder ein Zaehler vom Ring erfahren kann.
 * Numbers only: this is all a journal or a counter can learn about the ring. */
struct dcc_ring_stats {
    uint32_t capacity, used, high, own_gen, peer_gen, restarts, faults, fault_count, closed;
};

static inline void dcc_ring_fault(struct dcc_ring *r, uint32_t bit)
{
    r->faults |= bit;
    if (r->fault_count != 0xFFFFFFFFu) ++r->fault_count;
}

static inline int dcc_ring_capacity_ok(uint32_t capacity)
{
    return capacity >= DCC_RING_CAP_MIN && capacity <= DCC_RING_CAP_MAX && (capacity & (capacity - 1u)) == 0u;
}

/* Blockgroesse fuer eine Kapazitaet; 0 = Kapazitaet nicht erlaubt / block size for a capacity; 0 = capacity not allowed */
static inline uint32_t dcc_ring_block_bytes(uint32_t capacity)
{
    return dcc_ring_capacity_ok(capacity) ? DCC_RING_HEAD_BYTES + capacity : 0u;
}

static inline uint32_t dcc_ring_next_gen(uint32_t gen)
{
    return gen + 1u ? gen + 1u : 1u;   /* 0 heisst "nie angehaengt" / 0 means "never attached" */
}

/* Legt einen leeren Ring in den Block. Die Kennung kommt zuletzt, damit ein gleichzeitiges Anhaengen keinen halben Kopf annimmt; das
 * Datenfeld wird geleert, damit keine Nutzbytes einer frueheren Sitzung im RAM liegen bleiben.
 * Puts an empty ring into the block. The magic goes in last so that an attach at the same moment does not accept half a head; the data
 * field is cleared so that no payload bytes of an earlier session stay in RAM. */
static inline int dcc_ring_init(void *mem, size_t bytes, uint32_t capacity)
{
    volatile uint32_t *h = (volatile uint32_t *)mem;
    uint32_t i;
    if (!mem || ((uintptr_t)mem & 3u) || !dcc_ring_capacity_ok(capacity)) return DCC_RING_E_ARG;   /* das Radio stuerzt bei unausgerichteten Zugriffen ab / the radio faults on unaligned access */
    if (bytes < (size_t)DCC_RING_HEAD_BYTES + capacity) return DCC_RING_E_ARG;
    h[DCC_RING_W_MAGIC] = 0u;
    __sync_synchronize();
    for (i = 1u; i < DCC_RING_HEAD_WORDS; ++i) h[i] = 0u;
    h[DCC_RING_W_VERSION] = DCC_RING_VERSION;
    h[DCC_RING_W_CAPACITY] = capacity;
    h[DCC_RING_W_CAP_NOT] = ~capacity;
    memset((uint8_t *)mem + DCC_RING_HEAD_BYTES, 0, capacity);
    __sync_synchronize();
    h[DCC_RING_W_MAGIC] = DCC_RING_MAGIC;
    __sync_synchronize();
    return DCC_RING_OK;
}

/* Haengt eine Seite an einen vorhandenen Ring. capacity = 0 nimmt, was der Kopf sagt; sonst muss der Kopf genau diese Kapazitaet nennen.
 * Die Kapazitaet wird hier EINMAL geprueft (Zweierpotenz, passt in den Block) und danach nur noch privat benutzt.
 * Attaches one side to an existing ring. capacity = 0 takes what the head says; otherwise the head must name exactly this capacity.
 * The capacity is checked ONCE here (power of two, fits the block) and used from the private copy only afterwards. */
static inline int dcc_ring_attach(struct dcc_ring *r, void *mem, size_t bytes, uint32_t role, uint32_t capacity)
{
    volatile uint32_t *h = (volatile uint32_t *)mem;
    uint32_t cap;
    if (!r) return DCC_RING_E_ARG;
    memset(r, 0, sizeof(*r));
    if (!mem || ((uintptr_t)mem & 3u) || bytes < DCC_RING_HEAD_BYTES || (role != DCC_RING_WRITER && role != DCC_RING_READER)) return DCC_RING_E_ARG;
    __sync_synchronize();
    if (h[DCC_RING_W_MAGIC] != DCC_RING_MAGIC) return DCC_RING_E_MAGIC;
    if (h[DCC_RING_W_VERSION] != DCC_RING_VERSION) return DCC_RING_E_VERSION;
    cap = h[DCC_RING_W_CAPACITY];
    if (!dcc_ring_capacity_ok(cap) || h[DCC_RING_W_CAP_NOT] != ~cap || (capacity && capacity != cap)) return DCC_RING_E_CAPACITY;
    if (bytes < (size_t)DCC_RING_HEAD_BYTES + cap) return DCC_RING_E_CAPACITY;
    r->head = h;
    r->data = (uint8_t *)mem + DCC_RING_HEAD_BYTES;
    r->capacity = cap;
    r->mask = cap - 1u;
    if (role == DCC_RING_WRITER) {
        /* Die Generation des Lesers ZUERST merken: haengt er sich gleich danach an, faellt es beim naechsten Aufruf auf.
         * Note the reader's generation FIRST: if it attaches right afterwards, the next call notices. */
        r->peer_gen = h[DCC_RING_W_RGEN];
        /* Der Zaehler laeuft weiter (jeder Wert ist ein gueltiger Platz), nie zurueck: der Leser koennte gerade lesen.
         * The counter goes on (any value is a valid place), never back: the reader may be reading right now. */
        r->index = h[DCC_RING_W_WRITE];
        r->base = r->index;
        r->gen = dcc_ring_next_gen(h[DCC_RING_W_WGEN]);
        h[DCC_RING_W_WBASE] = r->base;
        h[DCC_RING_W_WCLOSED] = 0u;
        h[DCC_RING_W_HIGH] = 0u;
        __sync_synchronize();
        h[DCC_RING_W_WGEN] = r->gen;   /* zuletzt: wer die neue Generation sieht, findet wbase schon vor / last: whoever sees the new generation finds wbase in place */
    } else {
        r->peer_gen = h[DCC_RING_W_WGEN];   /* zuerst, aus demselben Grund / first, for the same reason */
        /* Alles Vorhandene gehoerte einem frueheren Leser, vielleicht mitten in einer Nachricht: weg damit (read = write ist immer "leer").
         * Everything present belonged to an earlier reader, maybe in the middle of a message: drop it (read = write is always "empty"). */
        r->index = h[DCC_RING_W_WRITE];
        r->gen = dcc_ring_next_gen(h[DCC_RING_W_RGEN]);
        h[DCC_RING_W_READ] = r->index;
        h[DCC_RING_W_RCLOSED] = 0u;
        __sync_synchronize();
        h[DCC_RING_W_RGEN] = r->gen;
    }
    __sync_synchronize();
    r->role = role;
    return DCC_RING_OK;
}

/* Leser: der Schreiber ist neu. Alles vor wbase verwerfen. wgen wird davor und danach gelesen, damit wbase sicher zu dieser Generation
 * (oder einer neueren) gehoert; 0 = der Schreiber haengt sich gerade an, beim naechsten Aufruf noch einmal.
 * Reader: the writer is new. Drop everything before wbase. wgen is read before and after so that wbase surely belongs to this generation
 * (or a newer one); 0 = the writer is attaching right now, try again at the next call. */
static inline int dcc_ring_drop_stale(struct dcc_ring *r, uint32_t seen)
{
    volatile uint32_t *h = r->head;
    uint32_t base, write, used;
    int32_t ahead;
    base = h[DCC_RING_W_WBASE];
    __sync_synchronize();
    if (h[DCC_RING_W_WGEN] != seen) return 0;
    write = h[DCC_RING_W_WRITE];
    used = write - r->index;
    ahead = (int32_t)(base - r->index);
    if (used > r->capacity) { dcc_ring_fault(r, DCC_RING_F_PEER_INDEX); r->index = write; }   /* unbrauchbar: leer anfangen / unusable: start empty */
    else if (ahead > 0) {
        if ((uint32_t)ahead <= used) r->index = base;
        else { dcc_ring_fault(r, DCC_RING_F_BASE); r->index = write; }
    }   /* ahead <= 0: schon hinter wbase, nichts Altes mehr da / already past wbase, nothing old left */
    h[DCC_RING_W_READ] = r->index;
    __sync_synchronize();
    r->peer_gen = seen;
    r->restart = 1u;
    ++r->restarts;
    return 1;
}

/* Vor jedem Zugriff: Kopf gegen die privaten Werte pruefen, eigene Worte zurueckschreiben, Neustart der anderen Seite bemerken.
 * 0 = der Ring ist so nicht benutzbar (nicht angehaengt, oder Kennung/Version/Kapazitaet beschaedigt).
 * Before every access: check the head against the private values, write back the own words, notice a restart of the other side.
 * 0 = the ring cannot be used like this (not attached, or magic/version/capacity damaged). */
static inline int dcc_ring_sync(struct dcc_ring *r)
{
    volatile uint32_t *h;
    uint32_t seen;
    if (!r || !r->head || (r->role != DCC_RING_WRITER && r->role != DCC_RING_READER)) return 0;
    h = r->head;
    __sync_synchronize();
    if (h[DCC_RING_W_MAGIC] != DCC_RING_MAGIC) { dcc_ring_fault(r, DCC_RING_F_MAGIC); return 0; }
    if (h[DCC_RING_W_VERSION] != DCC_RING_VERSION) { dcc_ring_fault(r, DCC_RING_F_VERSION); return 0; }
    if (h[DCC_RING_W_CAPACITY] != r->capacity || h[DCC_RING_W_CAP_NOT] != ~r->capacity) { dcc_ring_fault(r, DCC_RING_F_CAPACITY); return 0; }
    if (r->role == DCC_RING_WRITER) {
        if (h[DCC_RING_W_WRITE] != r->index) { dcc_ring_fault(r, DCC_RING_F_OWN_INDEX); h[DCC_RING_W_WRITE] = r->index; }
        if (h[DCC_RING_W_WBASE] != r->base) { dcc_ring_fault(r, DCC_RING_F_BASE); h[DCC_RING_W_WBASE] = r->base; }
        if (h[DCC_RING_W_WCLOSED] != r->closed) { dcc_ring_fault(r, DCC_RING_F_OWN_CLOSED); h[DCC_RING_W_WCLOSED] = r->closed; }
        if (h[DCC_RING_W_HIGH] != r->high) { dcc_ring_fault(r, DCC_RING_F_HIGH); h[DCC_RING_W_HIGH] = r->high; }
        if (h[DCC_RING_W_WGEN] != r->gen) { dcc_ring_fault(r, DCC_RING_F_OWN_GEN); __sync_synchronize(); h[DCC_RING_W_WGEN] = r->gen; }
        __sync_synchronize();
        seen = h[DCC_RING_W_RGEN];
        if (seen != r->peer_gen) { r->peer_gen = seen; r->restart = 1u; ++r->restarts; }
    } else {
        if (h[DCC_RING_W_READ] != r->index) { dcc_ring_fault(r, DCC_RING_F_OWN_INDEX); h[DCC_RING_W_READ] = r->index; }
        if (h[DCC_RING_W_RCLOSED] != r->closed) { dcc_ring_fault(r, DCC_RING_F_OWN_CLOSED); h[DCC_RING_W_RCLOSED] = r->closed; }
        if (h[DCC_RING_W_RGEN] != r->gen) { dcc_ring_fault(r, DCC_RING_F_OWN_GEN); h[DCC_RING_W_RGEN] = r->gen; }
        __sync_synchronize();
        seen = h[DCC_RING_W_WGEN];
        r->unsettled = seen != r->peer_gen && !dcc_ring_drop_stale(r, seen);
    }
    return 1;
}

/* 1 = die andere Seite hat geschlossen; ein Wert ausser 0/1 ist ein Fehler und gilt als offen.
 * 1 = the other side has closed; a value other than 0/1 is a fault and counts as open. */
static inline uint32_t dcc_ring_peer_closed(struct dcc_ring *r)
{
    uint32_t value = r->head[r->role == DCC_RING_WRITER ? DCC_RING_W_RCLOSED : DCC_RING_W_WCLOSED];
    if (value > 1u) { dcc_ring_fault(r, DCC_RING_F_PEER_CLOSED); return 0u; }
    return value;
}

/* Fuellung aus dem privaten Index und dem (unzuverlaessigen) Index der anderen Seite; 0 und *ok = 0, wenn sie unmoeglich ist.
 * Unmoeglich heisst: ein Indexwort war beschaedigt, und der Schreiber kann dadurch schon Ungelesenes ueberschrieben haben. Der Leser
 * faengt dann leer an (read = write, das darf nur er) und meldet es wie einen Neustart: der Strom hat eine Luecke. Ohne das bliebe der
 * Ring fuer immer stehen. Der Schreiber aendert nichts und wartet auf den Leser.
 * Fill from the private index and the (untrusted) index of the other side; 0 and *ok = 0 when it is impossible.
 * Impossible means: an index word was damaged, and the writer may already have overwritten unread bytes because of it. The reader then
 * starts empty (read = write, only the reader may do that) and reports it like a restart: the stream has a gap. Without this the ring
 * would stand still for ever. The writer changes nothing and waits for the reader. */
static inline uint32_t dcc_ring_fill(struct dcc_ring *r, int *ok)
{
    uint32_t write = r->role == DCC_RING_WRITER ? r->index : r->head[DCC_RING_W_WRITE];
    uint32_t used = write - (r->role == DCC_RING_WRITER ? r->head[DCC_RING_W_READ] : r->index);
    if (used > r->capacity) {
        dcc_ring_fault(r, DCC_RING_F_PEER_INDEX);
        if (r->role == DCC_RING_READER) {
            r->index = write;
            r->head[DCC_RING_W_READ] = write;
            __sync_synchronize();
            r->restart = 1u;
            ++r->restarts;
        }
        *ok = 0;
        return 0u;
    }
    *ok = 1;
    return used;
}

/* Bytes im Ring. Fuer den Leser: was dcc_ring_read() jetzt hergaebe (0, solange ein Neustart nicht abgeholt oder die eigene Seite zu ist).
 * Bytes in the ring. For the reader: what dcc_ring_read() would deliver now (0 while a restart is not taken or the own side is closed). */
static inline uint32_t dcc_ring_used(struct dcc_ring *r)
{
    int ok;
    uint32_t used;
    if (!dcc_ring_sync(r)) return 0u;
    used = dcc_ring_fill(r, &ok);
    if (r->role == DCC_RING_READER && (r->restart || r->unsettled || r->closed)) return 0u;
    return used;
}

/* Freier Platz. Fuer den Schreiber: was dcc_ring_write() jetzt naehme (0 bei Neustart, geschlossen, Fehler).
 * Free space. For the writer: what dcc_ring_write() would accept now (0 on restart, closed, fault). */
static inline uint32_t dcc_ring_free(struct dcc_ring *r)
{
    int ok;
    uint32_t used;
    if (!dcc_ring_sync(r)) return 0u;
    used = dcc_ring_fill(r, &ok);
    if (!ok) return 0u;
    if (r->role == DCC_RING_WRITER && (r->restart || r->closed || dcc_ring_peer_closed(r))) return 0u;
    return r->capacity - used;
}

/* Schreibt, was passt, und sagt wie viel; wartet nie. 0 auch bei: nicht Schreiber, geschlossen (eine der Seiten), Neustart nicht abgeholt, Fehler.
 * Writes what fits and says how much; never waits. 0 also on: not the writer, closed (either side), restart not taken, fault. */
static inline uint32_t dcc_ring_write(struct dcc_ring *r, const void *bytes, uint32_t count)
{
    const uint8_t *source = (const uint8_t *)bytes;
    uint32_t used, room, place, first;
    int ok;
    if (!dcc_ring_sync(r) || r->role != DCC_RING_WRITER || r->restart || r->closed || !source || !count) return 0u;
    if (dcc_ring_peer_closed(r)) return 0u;
    used = dcc_ring_fill(r, &ok);
    if (!ok) return 0u;
    room = r->capacity - used;
    if (count > room) count = room;
    if (!count) return 0u;
    place = r->index & r->mask;
    first = r->capacity - place;
    if (first > count) first = count;
    memcpy(r->data + place, source, first);
    if (count > first) memcpy(r->data, source + first, count - first);
    __sync_synchronize();          /* erst die Bytes, dann der Index: der Leser sieht nie Platz ohne Inhalt / bytes first, then the index: the reader never sees room without content */
    r->index += count;
    r->head[DCC_RING_W_WRITE] = r->index;
    if (used + count > r->high) { r->high = used + count; r->head[DCC_RING_W_HIGH] = r->high; }
    __sync_synchronize();
    return count;
}

/* Liest, was da ist (hoechstens count), und sagt wie viel. Ein geschlossener Schreiber: der Rest wird noch geliefert.
 * Reads what is there (at most count) and says how much. A closed writer: the rest is still delivered. */
static inline uint32_t dcc_ring_read(struct dcc_ring *r, void *bytes, uint32_t count)
{
    uint8_t *target = (uint8_t *)bytes;
    uint32_t used, place, first;
    int ok;
    if (!dcc_ring_sync(r) || r->role != DCC_RING_READER || r->restart || r->unsettled || r->closed || !target || !count) return 0u;
    used = dcc_ring_fill(r, &ok);
    if (!ok) return 0u;
    /* Ist die Generation NACH dem Lesen von write noch die alte, dann stammt alles bis dorthin vom alten Schreiber. Sonst nichts liefern:
     * der naechste Aufruf verwirft und meldet zuerst.
     * If the generation is still the old one AFTER write was read, everything up to there is from the old writer. Otherwise deliver
     * nothing: the next call drops and reports first. */
    __sync_synchronize();
    if (r->head[DCC_RING_W_WGEN] != r->peer_gen) return 0u;
    if (count > used) count = used;
    if (!count) return 0u;
    place = r->index & r->mask;
    first = r->capacity - place;
    if (first > count) first = count;
    memcpy(target, r->data + place, first);
    if (count > first) memcpy(target + first, r->data, count - first);
    __sync_synchronize();          /* erst kopieren, dann freigeben: der Schreiber ueberschreibt nichts Ungelesenes / copy first, then release: the writer overwrites nothing unread */
    r->index += count;
    r->head[DCC_RING_W_READ] = r->index;
    __sync_synchronize();
    return count;
}

/* 1 = die andere Seite hat sich (neu) angehaengt, seit zuletzt gefragt wurde; die Meldung ist damit abgeholt.
 * 1 = the other side has (re)attached since the last question; the report is taken by this call. */
static inline int dcc_ring_take_restart(struct dcc_ring *r)
{
    if (!dcc_ring_sync(r) || !r->restart) return 0;
    r->restart = 0u;
    return 1;
}

/* Schliesst die eigene Seite; die andere sieht es beim naechsten Aufruf. Neu anhaengen oeffnet wieder.
 * Closes the own side; the other one sees it at its next call. Attaching again opens it. */
static inline void dcc_ring_close(struct dcc_ring *r)
{
    if (!r || !r->head || (r->role != DCC_RING_WRITER && r->role != DCC_RING_READER)) return;
    r->closed = 1u;
    r->head[r->role == DCC_RING_WRITER ? DCC_RING_W_WCLOSED : DCC_RING_W_RCLOSED] = 1u;
    __sync_synchronize();
}

/* DCC_RING_CLOSED_OWN | DCC_RING_CLOSED_PEER */
static inline uint32_t dcc_ring_closed(struct dcc_ring *r)
{
    if (!r || !r->head || (r->role != DCC_RING_WRITER && r->role != DCC_RING_READER)) return 0u;
    if (!dcc_ring_sync(r)) return r->closed ? DCC_RING_CLOSED_OWN : 0u;
    return (r->closed ? DCC_RING_CLOSED_OWN : 0u) | (dcc_ring_peer_closed(r) ? DCC_RING_CLOSED_PEER : 0u);
}

/* Hoechststand der Fuellung seit dem Anhaengen des Schreibers (fuers Journal, S11). Der Leser liest das Wort des Schreibers; mehr als die
 * Kapazitaet ist ein Fehler und wird auf die Kapazitaet begrenzt.
 * High-water mark of the fill since the writer attached (for the journal, S11). The reader reads the writer's word; more than the
 * capacity is a fault and is limited to the capacity. */
static inline uint32_t dcc_ring_high(struct dcc_ring *r)
{
    uint32_t high;
    if (!dcc_ring_sync(r)) return 0u;
    if (r->role == DCC_RING_WRITER) return r->high;
    high = r->head[DCC_RING_W_HIGH];
    if (high > r->capacity) { dcc_ring_fault(r, DCC_RING_F_HIGH); high = r->capacity; }
    return high;
}

/* DCC_RING_F_*; bleibt stehen / stays */
static inline uint32_t dcc_ring_faults(const struct dcc_ring *r)
{
    return r ? r->faults : 0u;
}

/* Alles fuers Journal in einem Zug, nur Zahlen / everything for the journal in one go, numbers only */
static inline void dcc_ring_stats(struct dcc_ring *r, struct dcc_ring_stats *out)
{
    int ok;
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!r) return;
    if (dcc_ring_sync(r)) {
        out->used = dcc_ring_fill(r, &ok);
        out->high = dcc_ring_high(r);
        out->closed = dcc_ring_closed(r);
    }
    out->capacity = r->capacity;
    out->own_gen = r->gen;
    out->peer_gen = r->peer_gen;
    out->restarts = r->restarts;
    out->faults = r->faults;
    out->fault_count = r->fault_count;
}

#endif
