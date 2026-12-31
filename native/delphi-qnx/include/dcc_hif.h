#ifndef DCC_HIF_H
#define DCC_HIF_H

#include <stddef.h>

/* Nachrichtenrahmen zwischen dem Telefonprogramm des Radios und seinem Funkmodul (0.6.0, Schritte S04-S09, S11, S23): reine Bauer und Leser.
 * Message frames between the radio's telephone program and its radio module (0.6.0, steps S04-S09, S11, S23): pure builders and parsers.
 *
 * Warum eine eigene Datei: der Abgriff im Telefonprogramm (bt_tap.c) sieht jeden Rahmen der Werksfunktionen (Telefon, Kontakte, Musik). Ein Lesefehler
 * dort darf nie ueber den Puffer hinaus lesen, und was er liest, darf nie die Geraeteadresse eines Telefons in ein Journal tragen. Beides ist hier
 * einmal geloest und auf dem Rechner geprueft (test/hif_host.c), statt verstreut im Abgriff.
 * Why a file of its own: the tap inside the telephone program (bt_tap.c) sees every frame of the factory functions (telephone, contacts, music). A
 * parsing fault there must never read past the buffer, and what it reads must never carry a phone's device address into a journal. Both are solved
 * here once and proven on the host (test/hif_host.c) instead of being spread over the tap.
 *
 * Diese Datei sendet nichts und hat keine Ein-/Ausgabe: kein open, kein devctl, keine Datei, kein Speicher vom System, keine Uhr.
 * This file sends nothing and has no I/O at all: no open, no devctl, no file, no memory from the system, no clock.
 *
 * DATENSCHUTZ, in die Schnittstelle gebaut / PRIVACY, built into the interface:
 *   - Die Geraeteadresse (6 Bytes) in 0x0402, 0x0407, 0x0409 wird beim Lesen uebersprungen. Keine Struktur hat ein Feld dafuer, keine Funktion gibt
 *     sie zurueck. Passt die Laenge nicht GENAU zum angenommenen Aufbau, wird gar nichts kopiert (dann laege die Adresse vielleicht woanders).
 *     The device address (6 bytes) in 0x0402, 0x0407, 0x0409 is skipped while parsing. No structure has a field for it, no function returns it.
 *     If the length does not fit the assumed layout EXACTLY, nothing at all is copied (the address might then sit somewhere else).
 *   - Nutzdaten von 0x6200 / 0x6300 gibt es nur als Zeiger + Laenge zum Weiterreichen. Fuer das Journal gibt dcc_hif_data_note() nur die Laenge
 *     und "passt zum Startmuster der Verbindung ja/nein".
 *     Payload of 0x6200 / 0x6300 exists only as pointer + length for forwarding. For the journal dcc_hif_data_note() gives only the length and
 *     "matches the link-start pattern yes/no".
 *   - Die Zaehltabelle haelt nur Kennungen und Laengen.
 *     The counter table holds ids and lengths only.
 *   - struct dcc_hif_frame haelt einen Zeiger in den Puffer des Aufrufers (keine Kopie). Wer ihn in ein Journal schreibt, umgeht diese Datei;
 *     der Abgriff darf payload nur an die Leser unten und an die Byte-Bruecke geben.
 *     struct dcc_hif_frame holds a pointer into the caller's buffer (no copy). Writing it into a journal bypasses this file; the tap may hand
 *     payload only to the parsers below and to the byte bridge.
 *
 * Stand der Beweise / state of the evidence (wissen/21a-lesebericht-vorlagen.md, wissen/21a-lesebericht-firmware-bluetooth.md):
 *   - Kennungen und Aufbau der Nutzlast sind nur am Technisat-Geraet belegt (gleiche Modulfamilie), am Delphi-Radio NICHT.
 *     Ids and payload layouts are proven on the Technisat unit only (same module family), NOT on the Delphi radio.
 *   - Der Rahmenkopf am Delphi-Radio ist nur erschlossen ("id=0x%04x len=%d"). Er steht deshalb an EINER Stelle: DCC_HIF_HDR_LEN, dcc_hif_hdr_get(),
 *     dcc_hif_hdr_put().
 *     The frame header on the Delphi radio is inferred only ("id=0x%04x len=%d"). It therefore lives in ONE place: DCC_HIF_HDR_LEN,
 *     dcc_hif_hdr_get(), dcc_hif_hdr_put().
 * Jede unbewiesene Stelle traegt das Wort ANNAHME / ASSUMPTION. */

/* Kennungen / message ids. Gleiche Kennung in beiden Richtungen bei 0x0402, 0x6200, 0x6205: die Richtung kennt nur der Aufrufer (Lese- oder
 * Schreibseite des Abgriffs), deshalb gibt es je Richtung einen eigenen Leser.
 * Same id in both directions for 0x0402, 0x6200, 0x6205: only the caller knows the direction (read or write side of the tap), hence one parser
 * per direction. */
#define DCC_HIF_ID_DISCONNECT  0x0309u   /* an das Modul: nur die serielle Funktion trennen / to the module: disconnect the serial function only */
#define DCC_HIF_ID_START       0x0401u   /* vom Modul: Startmeldung / from the module: start message */
#define DCC_HIF_ID_AUTH        0x0402u   /* vom Modul: Freigabe-Anfrage; an das Modul: Antwort / from: authorisation request; to: reply */
#define DCC_HIF_ID_CONNECT     0x0407u   /* vom Modul: verbunden / from the module: connected */
#define DCC_HIF_ID_DISC_IND    0x0409u   /* vom Modul: getrennt (0x0408 ist KEINE Trennung) / from the module: disconnected (0x0408 is NOT one) */
#define DCC_HIF_ID_DATA_SEND   0x6200u   /* an das Modul: Daten; vom Modul: Bestaetigung nur im Fehlerfall / to: data; from: confirm on error only */
#define DCC_HIF_ID_SERVICE_ID  0x6205u   /* an das Modul: Dienstkennung setzen; vom Modul: Bestaetigung / to: set service identifier; from: confirm */
#define DCC_HIF_ID_DATA        0x6300u   /* vom Modul: Daten / from the module: data */
#define DCC_HIF_ID_FLOW        0x6302u   /* vom Modul: Flusskontrolle; an das Modul: Antwort darauf / from: flow control; to: answer to it */

/* Ergebnisse: > 0 gut (Leser 1, Bauer = Bytes des ganzen Rahmens), 0 nur bei dcc_hif_next = Puffer zu Ende, < 0 Fehler. Bei jedem Fehler ist nichts
 * kopiert und nichts geschrieben.
 * Results: > 0 good (parsers 1, builders = bytes of the whole frame), 0 only from dcc_hif_next = end of buffer, < 0 error. On every error nothing
 * was copied and nothing was written. */
#define DCC_HIF_OK         1
#define DCC_HIF_END        0
#define DCC_HIF_E_SHORT   (-1)   /* abgeschnitten: Kopf, Nutzlast oder ein inneres Laengenfeld reicht ueber das Vorhandene / truncated */
#define DCC_HIF_E_BIG     (-2)   /* Laengenfeld ueber der Grenze / length field above the limit */
#define DCC_HIF_E_ARG     (-3)   /* Aufruffehler (NULL, Wert ausserhalb) / caller fault (NULL, value out of range) */
#define DCC_HIF_E_ID      (-4)   /* dieser Leser ist nicht fuer diese Kennung / this parser is not for this id */
#define DCC_HIF_E_LAYOUT  (-5)   /* Laenge passt nicht zum Aufbau (zu lang, Reste, unbekannter Typ) / length does not fit the layout */
#define DCC_HIF_E_ROOM    (-6)   /* Puffer des Aufrufers zu klein / caller buffer too small */

/* ANNAHME: kein Rahmen der Werksfunktionen hat mehr als 4096 Bytes Nutzlast. Ein groesseres Laengenfeld gilt als kaputt (E_BIG), damit ein
 * verrutschter Kopf nicht als 60-KiB-Rahmen durchgeht. Der Abgriff reicht den Rahmen trotzdem unveraendert weiter; nur wir lesen ihn nicht.
 * ASSUMPTION: no frame of the factory functions carries more than 4096 payload bytes. A larger length field counts as broken (E_BIG), so a
 * misaligned header does not pass as a 60 KiB frame. The tap still forwards the frame unchanged; only we do not parse it. */
#define DCC_HIF_MAX_PAYLOAD 4096u

/* Stueckgroessen: am Technisat-Geraet belegt (667 senden, 200 empfangen), am Delphi-Radio ANNAHME. Beim Senden erzwungen (das bestimmen wir),
 * beim Empfangen nur Auskunft: ein groesseres Stueck vom Modul ist kein Grund, die Sitzung zu verwerfen.
 * Chunk sizes: proven on the Technisat unit (667 send, 200 receive), ASSUMPTION on the Delphi radio. Enforced when sending (that is our choice),
 * information only when receiving: a larger chunk from the module is no reason to drop the session. */
#define DCC_HIF_TX_CHUNK 667u
#define DCC_HIF_RX_CHUNK 200u

#define DCC_HIF_FUNCTION_SERIAL 1u    /* Funktionsbit 0 = serieller Dienst / function bit 0 = serial service */
#define DCC_HIF_ADDR_LEN 6u           /* nur zum Ueberspringen / for skipping only */

/* ---- der Rahmenkopf: die EINE Stelle / the frame header: the ONE place ------------------------------------------------------------------------
 * ANNAHME (am Delphi-Radio unbewiesen): Kopf = 4 Bytes, [Kennung u16, niederwertiges Byte zuerst][Laenge der Nutzlast u16, niederwertiges Byte
 * zuerst]. Beleg nur: Technisat empfaengt die Kennung als u16 little-endian; das Telefonprogramm schreibt "id=0x%04x len=%d". Die Byte-Reihenfolge
 * der Laenge und die Kopfgroesse sind geraten. Stimmt es nicht, zeigt das Journal S03/S04 MISMATCH; geaendert wird nur hier.
 * ASSUMPTION (unproven on the Delphi radio): header = 4 bytes, [id u16, low byte first][payload length u16, low byte first]. Evidence only:
 * Technisat receives the id as u16 little-endian; the telephone program prints "id=0x%04x len=%d". The byte order of the length and the header
 * size are guessed. If wrong, the journal shows S03/S04 MISMATCH; the change is made here only. */
#define DCC_HIF_HDR_LEN 4u
static inline void dcc_hif_hdr_get(const unsigned char *header,unsigned *id,unsigned *length){
    *id=(unsigned)header[0]|((unsigned)header[1]<<8);
    *length=(unsigned)header[2]|((unsigned)header[3]<<8);
}
static inline void dcc_hif_hdr_put(unsigned char *header,unsigned id,unsigned length){
    header[0]=(unsigned char)(id&0xFFu);header[1]=(unsigned char)((id>>8)&0xFFu);
    header[2]=(unsigned char)(length&0xFFu);header[3]=(unsigned char)((length>>8)&0xFFu);
}

/* Zahlen IN der Nutzlast stehen hoeherwertig zuerst (am Technisat-Geraet belegt: Laenge u16 und Funktion u32 "big-endian"); ANNAHME am Delphi-Radio.
 * Numbers INSIDE the payload are high byte first (proven on the Technisat unit: u16 length and u32 function "big-endian"); ASSUMPTION on Delphi. */
static inline unsigned dcc_hif_be16(const unsigned char *p){return ((unsigned)p[0]<<8)|(unsigned)p[1];}
static inline unsigned dcc_hif_be32(const unsigned char *p){return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|(unsigned)p[3];}
static inline void dcc_hif_put16(unsigned char *p,unsigned v){p[0]=(unsigned char)((v>>8)&0xFFu);p[1]=(unsigned char)(v&0xFFu);}
static inline void dcc_hif_put32(unsigned char *p,unsigned v){p[0]=(unsigned char)((v>>24)&0xFFu);p[1]=(unsigned char)((v>>16)&0xFFu);p[2]=(unsigned char)((v>>8)&0xFFu);p[3]=(unsigned char)(v&0xFFu);}

/* ---- Puffer in Rahmen teilen / split a buffer into frames ------------------------------------------------------------------------------------- */

struct dcc_hif_frame{
    unsigned short id;
    unsigned short length;            /* Bytes der Nutzlast / payload bytes */
    const unsigned char *payload;     /* zeigt in den Puffer des Aufrufers; nur fuer die Leser unten / into the caller's buffer; for the parsers below only */
};

/* Naechster Rahmen ab *position. 1 = Rahmen gefuellt und *position dahinter; 0 = Puffer genau zu Ende; < 0 = Fehler, *position und *frame bleiben.
 * Gelesen wird nie hinter buffer[size-1]: erst der Kopf, wenn er ganz da ist, die Nutzlast gar nicht (nur ihr Platz wird geprueft).
 * Next frame from *position. 1 = frame filled and *position behind it; 0 = buffer ends exactly; < 0 = error, *position and *frame untouched.
 * Nothing behind buffer[size-1] is ever read: the header only when it is there completely, the payload not at all (only its room is checked). */
static inline int dcc_hif_next(const unsigned char *buffer,size_t size,size_t *position,struct dcc_hif_frame *frame){
    size_t at,left;unsigned id,length;
    if(!buffer||!position||!frame)return DCC_HIF_E_ARG;
    at=*position;
    if(at>size)return DCC_HIF_E_ARG;
    left=size-at;
    if(left==0)return DCC_HIF_END;
    if(left<DCC_HIF_HDR_LEN)return DCC_HIF_E_SHORT;
    dcc_hif_hdr_get(buffer+at,&id,&length);
    if(length>DCC_HIF_MAX_PAYLOAD)return DCC_HIF_E_BIG;   /* vor der Platzpruefung: ein unsinniges Laengenfeld soll als solches gemeldet werden / before the room check */
    if((size_t)length>left-DCC_HIF_HDR_LEN)return DCC_HIF_E_SHORT;
    frame->id=(unsigned short)id;frame->length=(unsigned short)length;frame->payload=buffer+at+DCC_HIF_HDR_LEN;
    *position=at+DCC_HIF_HDR_LEN+(size_t)length;
    return DCC_HIF_OK;
}

/* Genau EIN Rahmen fuellt den Puffer. ANNAHME des Bauplans: ein devctl-Schreiben oder -Lesen ist eine Nachricht; Reste dahinter heissen, dass die
 * Annahme oder der Kopf falsch ist (E_LAYOUT, im Journal MISMATCH). Ein leerer Puffer ist hier ein Fehler (E_SHORT).
 * Exactly ONE frame fills the buffer. ASSUMPTION of the build plan: one devctl write or read is one message; bytes left behind it mean that the
 * assumption or the header is wrong (E_LAYOUT, MISMATCH in the journal). An empty buffer is an error here (E_SHORT). */
static inline int dcc_hif_one(const unsigned char *buffer,size_t size,struct dcc_hif_frame *frame){
    size_t position=0;struct dcc_hif_frame found;int result;
    if(!frame)return DCC_HIF_E_ARG;
    result=dcc_hif_next(buffer,size,&position,&found);
    if(result==DCC_HIF_END)return DCC_HIF_E_SHORT;
    if(result<0)return result;
    if(position!=size)return DCC_HIF_E_LAYOUT;
    *frame=found;
    return DCC_HIF_OK;
}

/* gemeinsame Pruefung der Leser: Kennung und GENAUE Laenge. Zu kurz = abgeschnitten, zu lang = anderer Aufbau als angenommen.
 * shared check of the parsers: id and EXACT length. Too short = truncated, too long = another layout than assumed. */
static inline int dcc_hif_fixed(const struct dcc_hif_frame *frame,const void *out,unsigned id,unsigned need){
    if(!frame||!out)return DCC_HIF_E_ARG;
    if(frame->id!=id)return DCC_HIF_E_ID;
    if(frame->length<need)return DCC_HIF_E_SHORT;
    if(frame->length>need)return DCC_HIF_E_LAYOUT;
    if(need&&!frame->payload)return DCC_HIF_E_ARG;
    return DCC_HIF_OK;
}

/* ---- eingehend / incoming ------------------------------------------------------------------------------------------------------------------- */

/* 0x0401 Startmeldung. Belegt ist nur der Treibertext "BT_APPL_APP_INIT_IND, version=%04x". ANNAHME: die Version sind die ersten zwei Bytes,
 * hoeherwertig zuerst. Weil der Aufbau unbewiesen ist, ist dieser eine Leser nachsichtig: jede Laenge gilt, ohne zwei Bytes gibt es keine Version.
 * (Die Messstufe S04 soll an einer unbekannten Startmeldung nicht scheitern.)
 * 0x0401 start message. Only the driver text "BT_APPL_APP_INIT_IND, version=%04x" is proven. ASSUMPTION: the version is the first two bytes, high
 * byte first. Because the layout is unproven this one parser is lenient: any length is accepted, without two bytes there is no version.
 * (The measuring stage S04 must not fail on an unknown start message.) */
struct dcc_hif_start{unsigned char has_version;unsigned short version;unsigned short length;};
static inline int dcc_hif_parse_start(const struct dcc_hif_frame *frame,struct dcc_hif_start *out){
    if(!frame||!out)return DCC_HIF_E_ARG;
    if(frame->id!=DCC_HIF_ID_START)return DCC_HIF_E_ID;
    if(frame->length&&!frame->payload)return DCC_HIF_E_ARG;
    out->length=frame->length;out->has_version=0;out->version=0;
    if(frame->length>=2){out->has_version=1;out->version=(unsigned short)dcc_hif_be16(frame->payload);}
    return DCC_HIF_OK;
}

/* 0x0402 vom Modul, Freigabe-Anfrage: [Adresse 6][Dienstmaske u32], genau 10 Bytes (Technisat). Die Adresse wird uebersprungen.
 * ANNAHME: die Adresse steht in den Bytes 0-5. Der Bauplan nennt fuer alle drei Kennungen "Bytes 1-6"; fuer 0x0402 nennt der Lesebericht kein
 * Statusbyte davor. Stuende sie in 1-6, waere der Rahmen 11 Bytes lang und dieser Leser kopiert nichts (E_LAYOUT).
 * 0x0402 from the module, authorisation request: [address 6][service mask u32], exactly 10 bytes (Technisat). The address is skipped.
 * ASSUMPTION: the address is in bytes 0-5. The build plan says "bytes 1-6" for all three ids; for 0x0402 the report names no status byte in
 * front. If it were in 1-6 the frame would be 11 bytes long and this parser copies nothing (E_LAYOUT). */
#define DCC_HIF_AUTH_REQ_LEN 10u
#define DCC_HIF_AUTH_REQ_MASK_AT 6u
struct dcc_hif_auth_req{unsigned service_mask;unsigned char serial;};   /* serial = Bit 0 der Maske / bit 0 of the mask */
static inline int dcc_hif_parse_auth_req(const struct dcc_hif_frame *frame,struct dcc_hif_auth_req *out){
    int result=dcc_hif_fixed(frame,out,DCC_HIF_ID_AUTH,DCC_HIF_AUTH_REQ_LEN);
    if(result<0)return result;
    out->service_mask=dcc_hif_be32(frame->payload+DCC_HIF_AUTH_REQ_MASK_AT);
    out->serial=(unsigned char)(out->service_mask&DCC_HIF_FUNCTION_SERIAL);
    return DCC_HIF_OK;
}

/* 0x0402 an das Modul, die Antwort des Telefonprogramms: [Adresse 6][Funktion u32][Annahme u8], genau 11 Bytes (Technisat). Wir beobachten nur
 * (S07): Funktion und Annahme-Byte, die Adresse wird uebersprungen. Einen Bauer dafuer gibt es absichtlich NICHT: die Freigabe bleibt Werkssache.
 * 0x0402 to the module, the telephone program's reply: [address 6][function u32][accept u8], exactly 11 bytes (Technisat). We only observe (S07):
 * function and accept byte, the address is skipped. There is deliberately NO builder for it: authorising stays a factory matter. */
#define DCC_HIF_AUTH_RSP_LEN 11u
struct dcc_hif_auth_rsp{unsigned function;unsigned char accept;};
static inline int dcc_hif_parse_auth_rsp(const struct dcc_hif_frame *frame,struct dcc_hif_auth_rsp *out){
    int result=dcc_hif_fixed(frame,out,DCC_HIF_ID_AUTH,DCC_HIF_AUTH_RSP_LEN);
    if(result<0)return result;
    out->function=dcc_hif_be32(frame->payload+DCC_HIF_ADDR_LEN);
    out->accept=frame->payload[DCC_HIF_ADDR_LEN+4u];
    return DCC_HIF_OK;
}

/* 0x0407 verbunden: [Status][Adresse 6][Funktion u32][Instanz], genau 12 Bytes; Status 0x00 oder 0x80 = Erfolg (Technisat). Bytes 1-6 werden
 * uebersprungen.
 * 0x0407 connected: [status][address 6][function u32][instance], exactly 12 bytes; status 0x00 or 0x80 = success (Technisat). Bytes 1-6 are skipped. */
#define DCC_HIF_CONNECT_LEN 12u
struct dcc_hif_connect{unsigned function;unsigned char status;unsigned char instance;unsigned char ok;unsigned char serial;};
static inline int dcc_hif_parse_connect(const struct dcc_hif_frame *frame,struct dcc_hif_connect *out){
    int result=dcc_hif_fixed(frame,out,DCC_HIF_ID_CONNECT,DCC_HIF_CONNECT_LEN);
    if(result<0)return result;
    out->status=frame->payload[0];
    out->function=dcc_hif_be32(frame->payload+1u+DCC_HIF_ADDR_LEN);
    out->instance=frame->payload[1u+DCC_HIF_ADDR_LEN+4u];
    out->ok=(unsigned char)(out->status==0x00u||out->status==0x80u);
    out->serial=(unsigned char)(out->function==DCC_HIF_FUNCTION_SERIAL);
    return DCC_HIF_OK;
}

/* 0x0409 getrennt: [Status][Adresse 6][Grund][Funktion u32][Instanz], genau 13 Bytes (Technisat). Bytes 1-6 werden uebersprungen.
 * 0x0409 disconnected: [status][address 6][reason][function u32][instance], exactly 13 bytes (Technisat). Bytes 1-6 are skipped. */
#define DCC_HIF_DISC_IND_LEN 13u
struct dcc_hif_disc_ind{unsigned function;unsigned char status;unsigned char reason;unsigned char instance;unsigned char serial;};
static inline int dcc_hif_parse_disc_ind(const struct dcc_hif_frame *frame,struct dcc_hif_disc_ind *out){
    int result=dcc_hif_fixed(frame,out,DCC_HIF_ID_DISC_IND,DCC_HIF_DISC_IND_LEN);
    if(result<0)return result;
    out->status=frame->payload[0];
    out->reason=frame->payload[1u+DCC_HIF_ADDR_LEN];
    out->function=dcc_hif_be32(frame->payload+2u+DCC_HIF_ADDR_LEN);
    out->instance=frame->payload[2u+DCC_HIF_ADDR_LEN+4u];
    out->serial=(unsigned char)(out->function==DCC_HIF_FUNCTION_SERIAL);
    return DCC_HIF_OK;
}

/* 0x6300 Daten vom Modul [Marke][Laenge u16][Daten] und 0x6200 Daten an das Modul [Instanz][Laenge u16][Daten]: gleicher Aufbau, ein Leser.
 * Das innere Laengenfeld muss die Nutzlast GENAU fuellen. ANNAHME: das erste Byte von 0x6300 ("Marke") ist die Instanz; belegt ist das nicht.
 * Die Daten selbst gibt es nur als Zeiger + Laenge fuer die Byte-Bruecke.
 * 0x6300 data from the module [marker][length u16][data] and 0x6200 data to the module [instance][length u16][data]: same layout, one parser.
 * The inner length field must fill the payload EXACTLY. ASSUMPTION: the first byte of 0x6300 ("marker") is the instance; that is not proven.
 * The data itself exists only as pointer + length for the byte bridge. */
#define DCC_HIF_DATA_HEAD 3u
struct dcc_hif_data{const unsigned char *data;unsigned short length;unsigned short id;unsigned char first;};
static inline int dcc_hif_parse_data(const struct dcc_hif_frame *frame,struct dcc_hif_data *out){
    unsigned inner;
    if(!frame||!out)return DCC_HIF_E_ARG;
    if(frame->id!=DCC_HIF_ID_DATA&&frame->id!=DCC_HIF_ID_DATA_SEND)return DCC_HIF_E_ID;
    if(frame->length<DCC_HIF_DATA_HEAD)return DCC_HIF_E_SHORT;
    if(!frame->payload)return DCC_HIF_E_ARG;
    inner=dcc_hif_be16(frame->payload+1);
    if(inner>frame->length-DCC_HIF_DATA_HEAD)return DCC_HIF_E_SHORT;   /* das Feld verspricht mehr, als da ist / the field promises more than is there */
    if(inner<frame->length-DCC_HIF_DATA_HEAD)return DCC_HIF_E_LAYOUT;
    out->id=frame->id;out->first=frame->payload[0];out->length=(unsigned short)inner;out->data=frame->payload+DCC_HIF_DATA_HEAD;
    return DCC_HIF_OK;
}

/* Fuer das Journal (S09): NUR Laenge und "beginnt mit dem Startmuster ja/nein". Kein Byte der Daten verlaesst diese Funktion.
 * ANNAHME: das Startmuster der Verbindung (iAP2-Erkennung) ist FF 55 02 00 EE 10. Es steht in keiner Projektdatei (Bauplan S09: Allgemeinwissen).
 * For the journal (S09): ONLY the length and "begins with the link-start pattern yes/no". No data byte leaves this function.
 * ASSUMPTION: the link-start pattern (iAP2 detect) is FF 55 02 00 EE 10. It is in no project file (build plan S09: general knowledge). */
#define DCC_HIF_LINK_START_LEN 6u
static inline int dcc_hif_link_start(const unsigned char *data,size_t length){
    static const unsigned char pattern[DCC_HIF_LINK_START_LEN]={0xFF,0x55,0x02,0x00,0xEE,0x10};
    unsigned i;
    if(!data||length<DCC_HIF_LINK_START_LEN)return 0;
    for(i=0;i<DCC_HIF_LINK_START_LEN;i++)if(data[i]!=pattern[i])return 0;
    return 1;
}
static inline void dcc_hif_data_note(const struct dcc_hif_data *data,unsigned *length,unsigned *link_start){
    if(length)*length=data?data->length:0u;
    if(link_start)*link_start=data?(unsigned)dcc_hif_link_start(data->data,data->length):0u;
}

/* 0x6302 Flusskontrolle [Instanz][Wert], genau 2 Bytes; Wert ungleich 0 = anhalten (Technisat).
 * 0x6302 flow control [instance][value], exactly 2 bytes; value non-zero = pause (Technisat). */
#define DCC_HIF_FLOW_LEN 2u
struct dcc_hif_flow{unsigned char instance;unsigned char value;unsigned char pause;};
static inline int dcc_hif_parse_flow(const struct dcc_hif_frame *frame,struct dcc_hif_flow *out){
    int result=dcc_hif_fixed(frame,out,DCC_HIF_ID_FLOW,DCC_HIF_FLOW_LEN);
    if(result<0)return result;
    out->instance=frame->payload[0];out->value=frame->payload[1];out->pause=(unsigned char)(out->value!=0);
    return DCC_HIF_OK;
}

/* Bestaetigung vom Modul zu 0x6205 und (nur im Fehlerfall) zu 0x6200: [Instanz][Status], genau 2 Bytes (Technisat).
 * Confirm from the module for 0x6205 and (on error only) for 0x6200: [instance][status], exactly 2 bytes (Technisat). */
#define DCC_HIF_CONFIRM_LEN 2u
#define DCC_HIF_STATUS_OK        0u
#define DCC_HIF_STATUS_LENGTH    2u   /* falsche Laenge / bad length */
#define DCC_HIF_STATUS_TYPE      3u   /* falscher Typ / bad type */
#define DCC_HIF_STATUS_BUSY      7u   /* belegt oder verbunden: spaeter noch einmal / busy or connected: try again later */
struct dcc_hif_confirm{unsigned short id;unsigned char instance;unsigned char status;};
static inline int dcc_hif_parse_confirm(const struct dcc_hif_frame *frame,struct dcc_hif_confirm *out){
    int result;
    if(!frame||!out)return DCC_HIF_E_ARG;
    if(frame->id!=DCC_HIF_ID_SERVICE_ID&&frame->id!=DCC_HIF_ID_DATA_SEND)return DCC_HIF_E_ID;
    result=dcc_hif_fixed(frame,out,frame->id,DCC_HIF_CONFIRM_LEN);
    if(result<0)return result;
    out->id=frame->id;out->instance=frame->payload[0];out->status=frame->payload[1];
    return DCC_HIF_OK;
}

/* ---- ausgehend: Bauer in den Puffer des Aufrufers / outgoing: builders into the caller's buffer ---------------------------------------------- */

/* Kopf schreiben, wenn der ganze Rahmen Platz hat; sonst nichts anfassen. Gibt den Platz der Nutzlast oder NULL.
 * Write the header if the whole frame fits; otherwise touch nothing. Returns the place of the payload or NULL. */
static inline unsigned char *dcc_hif_open(unsigned char *out,size_t room,unsigned id,unsigned length,int *result){
    if(!out){*result=DCC_HIF_E_ARG;return NULL;}
    if(length>DCC_HIF_MAX_PAYLOAD){*result=DCC_HIF_E_BIG;return NULL;}
    if(room<(size_t)DCC_HIF_HDR_LEN+(size_t)length){*result=DCC_HIF_E_ROOM;return NULL;}
    dcc_hif_hdr_put(out,id,length);
    *result=(int)(DCC_HIF_HDR_LEN+length);
    return out+DCC_HIF_HDR_LEN;
}

/* 0x6205 Dienstkennung setzen: [Instanz][Blocklaenge u16][Typ1][Kennung1][Typ2][Dienstkennung]; Typ 1/2/3 = 16/32/128 Bit; Block 6..34 Bytes
 * (Technisat). Die Rolle der ersten Kennung ist ungeklaert. ANNAHME: die Bytes der Kennungen stehen so auf der Leitung, wie der Aufrufer sie gibt
 * (hoeherwertig zuerst). Diese Funktion baut nur; ob gesendet werden darf (Bauplan: NOTSENT_PERSIST), entscheidet dcc_wl.h, nicht sie.
 * 0x6205 set service identifier: [instance][block length u16][type1][id1][type2][service id]; type 1/2/3 = 16/32/128 bit; block 6..34 bytes
 * (Technisat). The role of the first identifier is not established. ASSUMPTION: the identifier bytes go on the wire as the caller gives them
 * (high byte first). This function only builds; whether it may be sent (build plan: NOTSENT_PERSIST) is decided by dcc_wl.h, not here. */
#define DCC_HIF_UUID_BLOCK_MIN 6u
#define DCC_HIF_UUID_BLOCK_MAX 34u
static inline unsigned dcc_hif_uuid_type(size_t bytes){return bytes==2?1u:bytes==4?2u:bytes==16?3u:0u;}
static inline unsigned dcc_hif_uuid_bytes(unsigned type){return type==1u?2u:type==2u?4u:type==3u?16u:0u;}
static inline int dcc_hif_build_service_id(unsigned char *out,size_t room,unsigned instance,const unsigned char *first,size_t first_bytes,
                                           const unsigned char *service,size_t service_bytes){
    unsigned type1=dcc_hif_uuid_type(first_bytes),type2=dcc_hif_uuid_type(service_bytes),block,i;unsigned char *p;int result;
    if(!first||!service||!type1||!type2||instance>0xFFu)return DCC_HIF_E_ARG;
    block=2u+(unsigned)first_bytes+(unsigned)service_bytes;
    p=dcc_hif_open(out,room,DCC_HIF_ID_SERVICE_ID,3u+block,&result);
    if(!p)return result;
    p[0]=(unsigned char)instance;dcc_hif_put16(p+1,block);
    p[3]=(unsigned char)type1;for(i=0;i<first_bytes;i++)p[4u+i]=first[i];
    p+=4u+first_bytes;
    p[0]=(unsigned char)type2;for(i=0;i<service_bytes;i++)p[1u+i]=service[i];
    return result;
}
/* Die Werkskennung 0x1101 in beiden Feldern: die Probe S05 (aendert nichts) und der Rueckweg S23.
 * ANNAHME: der Werkszustand ist zweimal die 16-Bit-Kennung 0x1101; belegt ist nur "zuruecksetzen auf 0x1101".
 * The factory identifier 0x1101 in both fields: the probe S05 (changes nothing) and the way back S23.
 * ASSUMPTION: the factory state is the 16-bit identifier 0x1101 twice; only "reset to 0x1101" is proven. */
static inline int dcc_hif_build_service_id_factory(unsigned char *out,size_t room,unsigned instance){
    static const unsigned char factory[2]={0x11,0x01};
    return dcc_hif_build_service_id(out,room,instance,factory,2,factory,2);
}
/* Leser dazu (Schreibseite des Abgriffs, Rundlauf im Test). Dienstkennungen sind keine Personendaten: die Zeiger duerfen bleiben.
 * Parser for it (write side of the tap, round trip in the test). Service identifiers are not personal data: the pointers may stay. */
struct dcc_hif_service_id{const unsigned char *first;const unsigned char *service;unsigned char instance;unsigned char first_bytes;unsigned char service_bytes;unsigned char factory;};
static inline int dcc_hif_parse_service_id(const struct dcc_hif_frame *frame,struct dcc_hif_service_id *out){
    unsigned block,width1,width2;const unsigned char *p;
    if(!frame||!out)return DCC_HIF_E_ARG;
    if(frame->id!=DCC_HIF_ID_SERVICE_ID)return DCC_HIF_E_ID;
    if(frame->length<3u)return DCC_HIF_E_SHORT;
    if(!frame->payload)return DCC_HIF_E_ARG;
    p=frame->payload;
    block=dcc_hif_be16(p+1);
    if(block>frame->length-3u)return DCC_HIF_E_SHORT;
    if(block<frame->length-3u||block<DCC_HIF_UUID_BLOCK_MIN||block>DCC_HIF_UUID_BLOCK_MAX)return DCC_HIF_E_LAYOUT;
    width1=dcc_hif_uuid_bytes(p[3]);
    if(!width1||2u+width1>block)return DCC_HIF_E_LAYOUT;
    width2=dcc_hif_uuid_bytes(p[4u+width1]);
    if(!width2||2u+width1+width2!=block)return DCC_HIF_E_LAYOUT;
    out->instance=p[0];out->first=p+4;out->first_bytes=(unsigned char)width1;out->service=p+5u+width1;out->service_bytes=(unsigned char)width2;
    out->factory=(unsigned char)(width1==2u&&width2==2u&&p[4]==0x11u&&p[5]==0x01u&&p[7]==0x11u&&p[8]==0x01u);
    return DCC_HIF_OK;
}

/* 0x6200 Daten senden: [Instanz][Laenge u16][Daten], 1..667 Bytes je Stueck (Technisat). Kein leeres Stueck: es haette keinen Zweck und eine
 * unbekannte Wirkung im Modul.
 * 0x6200 send data: [instance][length u16][data], 1..667 bytes per chunk (Technisat). No empty chunk: it would serve no purpose and has an
 * unknown effect in the module. */
static inline int dcc_hif_build_data_send(unsigned char *out,size_t room,unsigned instance,const unsigned char *data,size_t length){
    unsigned char *p;int result;size_t i;
    if(!data||length==0||length>DCC_HIF_TX_CHUNK||instance>0xFFu)return DCC_HIF_E_ARG;
    p=dcc_hif_open(out,room,DCC_HIF_ID_DATA_SEND,DCC_HIF_DATA_HEAD+(unsigned)length,&result);
    if(!p)return result;
    p[0]=(unsigned char)instance;dcc_hif_put16(p+1,(unsigned)length);
    for(i=0;i<length;i++)p[DCC_HIF_DATA_HEAD+i]=data[i];
    return result;
}

/* 0x6302 Antwort auf die Flusskontrolle. ANNAHME (in KEINEM Lesebericht belegt, dort gibt es 0x6302 nur als Meldung vom Modul): die Antwort hat
 * denselben Aufbau [Instanz][Wert]. Ob das Modul ueberhaupt eine Antwort erwartet, ist offen; der Abgriff darf sie erst senden, wenn das geklaert ist.
 * 0x6302 answer to the flow control. ASSUMPTION (proven in NO report; there 0x6302 exists only as an indication from the module): the answer
 * has the same layout [instance][value]. Whether the module expects an answer at all is open; the tap may send it only once that is settled. */
static inline int dcc_hif_build_flow_rsp(unsigned char *out,size_t room,unsigned instance,unsigned value){
    unsigned char *p;int result;
    if(instance>0xFFu||value>0xFFu)return DCC_HIF_E_ARG;
    p=dcc_hif_open(out,room,DCC_HIF_ID_FLOW,DCC_HIF_FLOW_LEN,&result);
    if(!p)return result;
    p[0]=(unsigned char)instance;p[1]=(unsigned char)value;
    return result;
}

/* 0x0309 trennen: [Funktion u32][Instanz], 5 Bytes (Technisat). Die Funktion ist fest 1 (seriell) und KEIN Parameter: mit dieser Datei kann
 * niemand Telefon, Musik oder Kontakte des Werks trennen.
 * 0x0309 disconnect: [function u32][instance], 5 bytes (Technisat). The function is fixed to 1 (serial) and NOT a parameter: with this file
 * nobody can disconnect the factory's telephone, music or contacts. */
#define DCC_HIF_DISCONNECT_LEN 5u
static inline int dcc_hif_build_disconnect(unsigned char *out,size_t room,unsigned instance){
    unsigned char *p;int result;
    if(instance>0xFFu)return DCC_HIF_E_ARG;
    p=dcc_hif_open(out,room,DCC_HIF_ID_DISCONNECT,DCC_HIF_DISCONNECT_LEN,&result);
    if(!p)return result;
    dcc_hif_put32(p,DCC_HIF_FUNCTION_SERIAL);p[4]=(unsigned char)instance;
    return result;
}
struct dcc_hif_disconnect{unsigned function;unsigned char instance;};
static inline int dcc_hif_parse_disconnect(const struct dcc_hif_frame *frame,struct dcc_hif_disconnect *out){
    int result=dcc_hif_fixed(frame,out,DCC_HIF_ID_DISCONNECT,DCC_HIF_DISCONNECT_LEN);
    if(result<0)return result;
    out->function=dcc_hif_be32(frame->payload);out->instance=frame->payload[4];
    return DCC_HIF_OK;
}

/* ---- Zaehltabelle fuer S04: Kennungen und Laengen, sonst nichts / counter table for S04: ids and lengths, nothing else ------------------------
 * Feste Groesse, kein Speicher vom System. Ist sie voll, zaehlt "other" weiter, damit die Summe stimmt. Zaehler bleiben am Ende stehen statt
 * umzulaufen. Je Richtung eine eigene Tabelle (das entscheidet der Aufrufer).
 * Fixed size, no memory from the system. When it is full "other" keeps counting so the total stays right. Counters stop at the top instead of
 * wrapping. One table per direction (the caller's choice). */
#define DCC_HIF_HIST_ROWS 48u
struct dcc_hif_hist_row{unsigned count;unsigned short id;unsigned short length_min;unsigned short length_max;};
struct dcc_hif_hist{struct dcc_hif_hist_row row[DCC_HIF_HIST_ROWS];unsigned used;unsigned other;unsigned total;};
static inline void dcc_hif_hist_init(struct dcc_hif_hist *hist){
    unsigned i;
    if(!hist)return;
    for(i=0;i<DCC_HIF_HIST_ROWS;i++){hist->row[i].count=0;hist->row[i].id=0;hist->row[i].length_min=0;hist->row[i].length_max=0;}
    hist->used=0;hist->other=0;hist->total=0;
}
static inline void dcc_hif_hist_up(unsigned *counter){if(*counter!=0xFFFFFFFFu)(*counter)++;}
static inline void dcc_hif_hist_add(struct dcc_hif_hist *hist,unsigned id,unsigned length){
    unsigned i;struct dcc_hif_hist_row *row;
    if(!hist)return;
    if(hist->used>DCC_HIF_HIST_ROWS)hist->used=DCC_HIF_HIST_ROWS;   /* eine beschaedigte Tabelle darf nicht hinter ihr Ende fuehren / a damaged table must not lead past its end */
    if(length>0xFFFFu)length=0xFFFFu;
    dcc_hif_hist_up(&hist->total);
    for(i=0;i<hist->used;i++)if(hist->row[i].id==(unsigned short)id)break;
    if(i==hist->used){
        if(hist->used==DCC_HIF_HIST_ROWS){dcc_hif_hist_up(&hist->other);return;}
        row=&hist->row[hist->used++];
        row->id=(unsigned short)id;row->count=0;row->length_min=(unsigned short)length;row->length_max=(unsigned short)length;
    }
    row=&hist->row[i];
    dcc_hif_hist_up(&row->count);
    if(length<row->length_min)row->length_min=(unsigned short)length;
    if(length>row->length_max)row->length_max=(unsigned short)length;
}
static inline void dcc_hif_hist_frame(struct dcc_hif_hist *hist,const struct dcc_hif_frame *frame){
    if(frame)dcc_hif_hist_add(hist,frame->id,frame->length);
}
static inline const struct dcc_hif_hist_row *dcc_hif_hist_find(const struct dcc_hif_hist *hist,unsigned id){
    unsigned i,used;
    if(!hist)return NULL;
    used=hist->used>DCC_HIF_HIST_ROWS?DCC_HIF_HIST_ROWS:hist->used;
    for(i=0;i<used;i++)if(hist->row[i].id==(unsigned short)id)return &hist->row[i];
    return NULL;
}
static inline unsigned dcc_hif_hist_count(const struct dcc_hif_hist *hist,unsigned id){
    const struct dcc_hif_hist_row *row=dcc_hif_hist_find(hist,id);
    return row?row->count:0u;
}

#endif
