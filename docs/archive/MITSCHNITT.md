# The capture of the factory stream (from beta.13)

**Archive: full text as of beta.38, kept for reference; parts describe older versions. / Archiv: Volltext Stand beta.38, zum Nachschlagen; Teile beschreiben ältere Fassungen.** Deutsch: [weiter unten](#deutsch).

> **In short:** the radio's navigation sends the map picture for the cluster as an H.264 video stream to the device
> `/dev/transport_server/spawn/isoTX`. How exactly that stream is built on **this** radio and **this** cluster (packet ids, timestamps, block size,
> PAT/PMT, SPS/PPS) is not known; our own stream has been an assumption so far. From beta.13 the video part writes the **structure** of this
> factory stream to a text file, **read-only**. **No picture data** is recorded. Whether this works in a radio is **not checked**.

## Why

With an iPhone connected the radio resets after a few minutes; CarPlay and the map in the cluster have not appeared yet
([`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md)). Before adapting our video stream further we want to see **what the factory itself writes**. A project tested with a different
cluster (`5NA 920 790 D`) gives numbers for its stream ([`QUELLEN.md`](../QUELLEN.md)); they do not automatically apply to the cluster intended here
(`5NA 920 791`). The capture is the only evidence for **this** device.

## What is recorded

The video part (`libmst2_eu_video_gate.so`, loaded into the `NavigationServer`) sees every write to `isoTX` anyway. From it one line per write is made with
size, time and a count of the packet ids (PIDs). In addition:

- the PCR values (clock marks) and, per picture, the **header** of the picture packet: stream id, PTS/DTS, the **types** of the video units (for example 9, 7, 8, 5 for AUD, SPS, PPS, IDR);
- the PAT and PMT packets (they describe the stream: which PID carries what);
- SPS and PPS (picture size and profile; configuration, not picture content);
- the first 96 bytes of the first two writes and, if the data is not a transport stream at all, the first 64 bytes of it;
- every 10 seconds a summary (writes, bytes, packets, null packets, counter errors, gaps between writes);
- the opening and closing of `isoTX` and the names of other devices under `/dev/transport_server/`.

**Not recorded** is picture data (the payload of the slices). Map content, position and destination cannot be read from the file. If the stream starts with a
video packet, the first 96 bytes hold its header and the first bytes of the picture data; that is not enough to recognise a picture.
The file is text and can be read with any editor.

## How it works and what is limited

- **Read-only:** the factory data goes on unchanged. The analysis reads a few header bytes per 188-byte packet, with no allocation, no file access, no lock that makes anything wait.
  A second simultaneous call is not recorded instead of waiting.
- **Fixed memory:** at most 520 events and 32 raw pieces; there is no wrap-around. After writing begins: 300 detail events, then silence; after a
  pause of 5 s or more and after the 60th second of one stream 100 more each. The summaries go on.
- **File:** `/dev/shmem/mst2-eu-factory-ts.log` in RAM, at most 90,000 bytes. The SD card's permanent logger copies it like the other
  `mst2-eu-*` files as `hook_mst2-eu-factory-ts.log` into the run folder. After a restart it is gone from the radio.
- **Written by the video part's thread**, not by the one that writes the factory data. The video part starts its thread only at the first open of `isoTX`
  (not when the library is loaded, see [`ARCHITECTURE.md`](../ARCHITECTURE.md)).
- **Off:** the emergency file `mst2-eu-disable` (an empty file in the main folder of an SD card) and the self-protection (three crashes in a row) switch the capture off as well.
- **The file only appears if the radio's navigation shows its map in the cluster.** Without factory navigation or without a map view in the cluster it stays absent; that is a result too.

## What the file looks like

See the German section above (the example lines are the same). The numbers are an **example** from the computer test, not measured. `t` is milliseconds since the first
event, PIDs and hex values are hexadecimal, PTS/DTS in 90 kHz, PCR in 27 MHz. `sync` is the position of the first sync byte `0x47` (`none`: none found), `cc` the number of
packet counter errors, `left` leftover bytes behind the last whole packet. `B` lines: `PAT`, `PMT`, `SPS`, `PPS`, `FIRST`, `RAW`, `PATH`. `clock=none` means the radio's clock could not be
read and all `t` are 0.

## What we do with it

From the file we read how the factory stream is built and build ours accordingly (**beta.15, implemented**: profile W, [`VIDEOPROFIL.md`](VIDEOPROFIL.md); `tools/diagnose.cjs` derives the numbers from this file): the PID of the PMT, which PID carries the clock, how far the clock leads the
picture time, how big the blocks are, how often null packets appear, which picture size SPS states. Only then is our stream more than an assumption. Even then it is open
whether the cluster accepts it.

## What we do not know

- Whether the factory stream runs through `write` or `writev` on `isoTX` at all. If it runs differently the file stays at the `O` lines and device names; then we at least know that.
- Whether the capture runs in the radio without side effects. It was checked with artificial and random data on a computer (`native/delphi-qnx/host_test.sh`), not on a radio.

---

<a id="deutsch"></a>

# Der Mitschnitt des Werksstroms (ab beta.13)

> **Kurz:** Die Navigation des Radios schickt das Kartenbild für das Kombi als H.264-Videostrom an das Gerät
> `/dev/transport_server/spawn/isoTX`. Wie genau dieser Strom bei **diesem** Radio und **diesem** Kombi aufgebaut ist (Paketnummern, Zeitstempel, Blockgröße,
> PAT/PMT, SPS/PPS), wissen wir nicht; unser eigener Strom war bisher eine Annahme. Ab beta.13 schreibt der Videoteil **nur lesend** die **Struktur** dieses
> Werksstroms in eine Textdatei. Es werden **keine Bilddaten** aufgezeichnet. Ob das im Radio funktioniert, ist **nicht geprüft**.

## Warum

Das Radio setzt sich mit angeschlossenem iPhone nach einigen Minuten zurück; CarPlay und die Karte im Kombi sind bisher nicht erschienen
([`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md)). Bevor wir den Videostrom weiter anpassen, wollen wir sehen, **was das Werk selbst schreibt**. Ein bei einem
anderen Kombi (`5NA 920 790 D`) erprobtes Projekt nennt Zahlen für dessen Strom ([`QUELLEN.md`](../QUELLEN.md)); sie gelten nicht automatisch für das hier vorgesehene
Kombi (`5NA 920 791`). Der Mitschnitt ist der einzige Beleg für **dieses** Gerät.

## Was aufgezeichnet wird

Der Videoteil (`libmst2_eu_video_gate.so`, geladen in die `NavigationServer`) sieht ohnehin jeden Schreibvorgang auf `isoTX`. Daraus entsteht pro Schreibvorgang
eine Zeile mit Größe, Zeitpunkt und einer Zählung der Paket-Nummern (PID). Zusätzlich:

- die PCR-Werte (Takt-Marken) und, je Bild, der **Kopf** des Bildpakets: Stream-Id, PTS/DTS, die **Typen** der Videoeinheiten (zum Beispiel 9, 7, 8, 5 für AUD, SPS, PPS, IDR);
- die Pakete PAT und PMT (sie beschreiben den Strom: welche PID welcher Inhalt ist);
- SPS und PPS (die Bildgröße und das Profil; Konfiguration, kein Bildinhalt);
- die ersten 96 Bytes der ersten zwei Schreibvorgänge und, falls die Daten gar kein Transportstrom sind, die ersten 64 Bytes davon;
- alle 10 Sekunden eine Zusammenfassung (Schreibvorgänge, Bytes, Pakete, Leerpakete, Zählerfehler, Abstände zwischen den Schreibvorgängen);
- das Öffnen und Schließen von `isoTX` und die Namen weiterer Geräte unter `/dev/transport_server/`.

**Nicht aufgezeichnet** werden Bilddaten (die Nutzdaten der Bildscheiben). Karteninhalt, Standort und Ziel lassen sich aus der Datei nicht lesen. Wenn der Strom
mit einem Videopaket beginnt, stehen in den ersten 96 Bytes dessen Kopf und die ersten Bytes der Bilddaten; das reicht nicht, um ein Bild zu erkennen.
Die Datei ist Text und kann mit jedem Editor angesehen werden.

## Wie es arbeitet und was begrenzt ist

- **Nur lesend:** die Werksdaten gehen unverändert weiter. Die Analyse liest je 188-Byte-Paket wenige Kopfbytes, ohne Speicheranforderung, ohne Dateizugriff, ohne Sperre, die warten lässt.
  Ein zweiter gleichzeitiger Aufruf wird nicht erfasst, statt zu warten.
- **Festes Speicherfeld:** höchstens 520 Ereignisse und 32 Rohstücke; es gibt keinen Umlauf. Nach dem Schreibbeginn: 300 Einzelereignisse, dann Ruhe; nach einer
  Pause von 5 s oder mehr und nach der 60. Sekunde eines Stroms je 100 weitere. Die Zusammenfassungen laufen weiter.
- **Datei:** `/dev/shmem/mst2-eu-factory-ts.log` im Arbeitsspeicher, höchstens 90 000 Byte. Der Dauer-Logger der SD-Karte kopiert sie wie die anderen
  `mst2-eu-*`-Dateien als `hook_mst2-eu-factory-ts.log` in den Lauf-Ordner. Nach einem Neustart ist sie im Radio weg.
- **Geschrieben wird von dem Faden des Videoteils**, nicht von dem, der die Werksdaten schreibt. Der Videoteil startet seinen Faden erst beim ersten Öffnen von `isoTX`
  (nicht beim Laden der Bibliothek, siehe [`ARCHITECTURE.md`](../ARCHITECTURE.md)).
- **Aus:** die Notfalldatei `mst2-eu-disable` (leere Datei im Hauptordner einer SD-Karte) und der Selbstschutz (drei Abstürze in Folge) schalten auch den Mitschnitt ab.
- **Die Datei entsteht nur, wenn die Navigation des Radios ihre Karte im Kombi zeigt.** Ohne Werksnavigation oder ohne Kartenansicht im Kombi bleibt sie aus; auch das ist ein Ergebnis.

## So sieht die Datei aus

```
# mst2-eu factory-stream capture v1: structure only (...), no picture data. clock=ok
O t=0 slot=0 iso=1
B t=0 what=PATH slot=0 path=/dev/transport_server/spawn/isoTX
B t=812 what=PAT pid=0 n=188 hex=47400010...
W t=812 slot=0 n=6392 seg=1 pk=34 sync=0 left=0 cc=0 bad=0 nosync=0 pids=0:1,10:1,1000:1,11:21,1fff:10
C t=812 pid=1000 pcr=135000123 pk=2 disc=0
P t=812 pid=11 sid=e0 pts=900000 dts=897000 f=3 rai=0 len=0 pk=3 nal=9,7,8,5
S t=10812 dt=10000 w=250 B=1598000 pk=8500 null=2500 pes=250 pcr=250 cc=0 bad=0 len=6392-6392 gap=40-40/40 skipped=0
```

(Die Zahlen sind ein **Beispiel** aus dem Rechnertest, nicht gemessen.) `t` sind Millisekunden seit dem ersten Ereignis, PID und Hexwerte hexadezimal, PTS/DTS in
90 kHz, PCR in 27 MHz. `sync` ist die Stelle des ersten Synchronbytes `0x47` (`none`: keines gefunden), `cc` die Zahl der Fehler im Paketzähler, `left` Restbytes
hinter dem letzten ganzen Paket. `B`-Zeilen: `PAT`, `PMT`, `SPS`, `PPS`, `FIRST`, `RAW`, `PATH`. `clock=none` heißt: die Uhr des Radios war nicht lesbar, alle `t` sind 0.

## Was wir damit tun

Aus der Datei lesen wir ab, wie der Strom des Werks aufgebaut ist, und bauen unseren danach (**beta.15, umgesetzt**: Profil W, [`VIDEOPROFIL.md`](VIDEOPROFIL.md); `tools/diagnose.cjs` leitet die Zahlen aus dieser Datei ab): auf welcher PID die Tabelle PMT liegt, welche PID den Takt trägt,
wie weit der Takt dem Bildzeitpunkt vorausläuft, wie groß die Blöcke sind, wie oft Leerpakete stehen, welche Bildgröße SPS nennt. Erst danach ist unser Strom
mehr als eine Annahme. Auch dann ist offen, ob das Kombi ihn annimmt.

## Was wir nicht wissen

- Ob der Werksstrom überhaupt über `write` oder `writev` auf `isoTX` läuft. Läuft er anders, bleibt die Datei bei den `O`-Zeilen und Gerätenamen; dann wissen wir wenigstens das.
- Ob der Mitschnitt im Radio ohne Nebenwirkung läuft. Er wurde mit künstlichen und zufälligen Daten auf einem Rechner geprüft (`native/delphi-qnx/host_test.sh`), nicht auf einem Radio.
