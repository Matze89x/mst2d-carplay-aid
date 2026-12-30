# Architecture

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

The beta adds two independent CarPlay paths to the stock software of the target (`MST2_EU_VW_P0879D`).

## Route guidance

```text
sender (start request 0x5200, in the CarPlay process) -> iPhone
iPhone RGI messages (0x5201, 0x5202, 0x5204)
  -> stock mm-ipod transport (log /dev/shmem/iap2.log)
  -> bounded RGI decoder and session cache (relay in mm-ipod, with hold times)
  -> shared state file (/dev/shmem/mst2-eu-rgi.state)
  -> late-load HMI bundle (ArrowChain -> Snapshot/Maneuver -> Publisher on the ASL thread)
  -> stock ASLNavBAPAPI and ClusterServices APIs
  -> Virtual Cockpit guidance
```

The iAP2 preload registers only message group `0x52` after confirming the exact
tables of the target are unchanged. Unknown messages remain stock-owned. Malformed input
does not change the state, without replacing the stock dispatcher. **Silence of the iPhone only hides** (after 45 s; the route and its
cache stay and return with the next message), it never deletes; deleting happens on a new session, after 30 s of state 0
or on a recognisably new route. From beta.25 the arrow part of the HMI bundle has a catch of its own (five errors in 60 s switch off only it),
a switch in `/dev/shmem/mst2-eu-feat-arrows`, and writes only numbers into two traces. The picture path and the boot protection are not touched by it.
Details, times, counters and the drive test: [`PFEILE.md`](PFEILE.md); switches: [`SCHALTER.md`](SCHALTER.md).

## Secondary map video

```text
iPhone AirPlay stream 111
  -> target-locked libAirPlay hooks
  -> continuous AES-CTR and Screen packet parser
  -> AVCC-to-Annex-B conversion and IDR gate
  -> latest-frame shared-memory slot
  -> NavigationServer MPEG-TS worker
  -> /dev/transport_server/spawn/isoTX
  -> MOST GfxStreamSink
  -> Virtual Cockpit map
```

The receiver advertises a 1010×376 auxiliary display (244×91 mm, taken over from the original; the target's cluster is an AID 1 with 12.3 inch and 1440×540 pixels – fit not verified in a vehicle, see README). The transport candidate
uses H.264 PID `0x11`, PMT PID `0x1000`, source-derived PTS, PCR, and 64-packet
writes (**profile U**, until beta.14). **Since beta.15** the default is **profile W**: a paced stream with a constant rate (a block of 34 packets every 13 ms, own clock PID `0x1000`, PMT PID `0x10`, video PID `0x11`, PAT/PMT in the first block, PTS/DTS from the arrival; `native/video/src/dcc_tsf.c`) that the worker thread of the video part (`src/video_gate.c`) writes by the radio clock; the numbers can be changed with `mst2-eu-ts.conf` ([`VIDEOPROFIL.md`](VIDEOPROFIL.md)). Stock NavigationServer output is suppressed only after the first full
custom block succeeds. A stop, error, missing IDR, or stale stream immediately
returns ownership to the factory path.

**Since beta.13** the same video part records the structure of the factory stream (read-only, even while it does not suppress the factory data;
`src/factory_capture.c`, file `/dev/shmem/mst2-eu-factory-ts.log`); our PID choice, clock and block size are adapted to that capture (beta.15; `tools/diagnose.cjs` derives the numbers from it).
See [`MITSCHNITT.md`](MITSCHNITT.md). **Since beta.15** every part counts its steps (`include/dcc_stage.h`, Java: `Stage.java`; [`DIAGNOSE.md`](DIAGNOSE.md)).

### Phone picture through the factory encoder (from beta.28)

Instead of passing the phone's stream through, the video part (`NavigationServer`) decodes the phone picture with an H.264 decoder on the CPU (`feed/`, FFmpeg, decoder only, not in the repository), crops it centred to 800×480 and writes it as NV12 into the **factory encoder's input buffer** (hook on `VE_Encode`, checked against its first eight instruction words; `src/ve_feed.c`). Encoder, timing and transport stream stay the factory's. Without a fresh phone picture (older than 2 s), with an unsuitable buffer or without the hook, the factory map is left untouched. A phase sequencer by phone connections (`dcc_phase.h`) switches between the factory encoder and the earlier carrier way for comparison. Measured: buffer 576,000 bytes, row length 800.

## Target locking

The package builder verifies the stock firmware and every modified component
against the target description in `targets/` (for example `MST2_EU_VW_P0879D.json`). Runtime hooks also verify library
addresses and instruction prologues before changing process memory. A mismatch
is a hard stop.

## Self-protection

Since beta.11 the parts write crash marks and honour the kill switch (`dcc_guard.h`). **Since beta.14** there are also (`dcc_boot.h`, Java: `Guard.java`): the check whether the process is the part's own (first), and a journal on
`/persistence` that counts boots without confirmation and switches every part off after too many. Order in every part: own process → kill switch → off mark → boot decision → crash marks. The decision is made by the first
part to start in a boot (lock file in RAM); the others read it. Details and limits: [`SCHUTZ.md`](SCHUTZ.md).

**Since beta.18** the CarPlay hooks get a **ladder of levels** (`dcc_ap.h`): factory CarPlay always works first. Every connection of the phone is an attempt; level 0 only watches, higher levels change the answers (schema A, sender, map options) and are switched on for the **next** connection only after a good one (at least 15 s); two failed attempts take the level back (0 → off). The journal (`/persistence/mst2-eu-ap.dat`) and the log (`/persistence/mst2-eu-ap.log`) live in permanent storage; without a usable journal the hooks are not installed at all. Details: [`SCHUTZ.md`](SCHUTZ.md).

## Modified runtime files

The installer backs up and replaces:

- `/extbin/apps/cfg/iap2.cfg`
- `/extbin/apps/hmi/HMI/runHMI.sh` (prepared at build time; since beta.12 CRC-neutral: same length and CRC32 as the original)
- `/extbin/apps/hmi/HMI/config/bundles.properties`
- `/etc/procman_core.cfg` (prepared; since beta.12 also with the length and CRC32 of the original)

Payloads are installed under `/extbin/apps/mst2-eu-carplay-maps`. Since beta.14 there is also the journal `/persistence/mst2-eu-boot.dat` (15 bytes; the installer removes an old one, the uninstaller removes the current one), since beta.18 the level journal `/persistence/mst2-eu-ap.dat` (19 bytes, likewise) and the log `/persistence/mst2-eu-ap.log` (the uninstaller removes it). The
uninstaller restores the four originals and removes the payload.

---

<a id="deutsch"></a>

# Architektur

Die Beta ergänzt die Originalsoftware des Ziels (`MST2_EU_VW_P0879D`) um zwei unabhängige CarPlay-Wege.

## Routenführung

```text
Sender (Startanfrage 0x5200, im CarPlay-Prozess) -> iPhone
iPhone-RGI-Nachrichten (0x5201, 0x5202, 0x5204)
  -> originaler mm-ipod-Transport (Protokoll /dev/shmem/iap2.log)
  -> begrenzter RGI-Dekoder mit Sitzungsspeicher (Relais in mm-ipod, mit Haltezeiten)
  -> gemeinsame Zustandsdatei (/dev/shmem/mst2-eu-rgi.state)
  -> spät geladenes HMI-Bündel (ArrowChain -> Snapshot/Maneuver -> Publisher im ASL-Thread)
  -> originale ASLNavBAPAPI- und ClusterServices-Schnittstellen
  -> Führung im Virtual Cockpit
```

Die iAP2-Vorladebibliothek meldet nur die Nachrichtengruppe `0x52` an, nachdem sie bestätigt hat, dass die exakten
Tabellen des Ziels unverändert sind. Unbekannte Nachrichten bleiben beim Original. Fehlerhafte Eingaben ändern den
Zustand nicht, ohne den originalen Verteiler zu ersetzen. **Stille des iPhones versteckt nur** (nach 45 s; die Route und ihr
Zwischenspeicher bleiben und kommen mit der nächsten Meldung wieder), sie löscht nie; gelöscht wird bei einer neuen Sitzung, nach 30 s Zustand 0
oder bei einer erkennbar neuen Route. Ab beta.25 hat der Pfeilteil des HMI-Bündels einen eigenen Fang (fünf Fehler in 60 s schalten nur ihn ab),
einen Schalter in `/dev/shmem/mst2-eu-feat-arrows` und schreibt nur Zahlen in zwei Spuren. Der Bildweg und der Boot-Schutz sind davon nicht berührt.
Einzelheiten, Zeiten, Zähler und der Fahrtest: [`PFEILE.md`](PFEILE.md); Schalter: [`SCHALTER.md`](SCHALTER.md).

## Zweite Kartenansicht als Video

```text
iPhone-AirPlay-Stream 111
  -> auf das Ziel fest abgestimmte libAirPlay-Hooks
  -> fortlaufendes AES-CTR und Screen-Paket-Parser
  -> AVCC-zu-Annex-B-Umwandlung und IDR-Sperre
  -> Speicherplatz für das neueste Bild im gemeinsamen Speicher
  -> MPEG-TS-Arbeiter im NavigationServer
  -> /dev/transport_server/spawn/isoTX
  -> MOST GfxStreamSink
  -> Karte im Virtual Cockpit
```

Der Empfänger meldet ein Zusatzdisplay mit 1010×376 Pixeln (244×91 mm, aus dem Original übernommen; das Kombi des Ziels ist ein AID 1 mit 12,3 Zoll und 1440×540 Pixeln – Passung am Fahrzeug nicht geprüft, siehe README). Der Transport nutzt H.264 mit PID `0x11`, PMT-PID `0x1000`,
aus der Quelle abgeleitete PTS, PCR und Schreibvorgänge zu je 64 Paketen (**Profil U**, bis beta.14). **Seit beta.15** ist die Voreinstellung das **Profil W**: ein getakteter Strom mit konstanter Rate (Block zu 34 Paketen alle 13 ms, eigene Takt-PID `0x1000`, PMT-PID `0x10`, Video-PID `0x11`, PAT/PMT im ersten Block, PTS/DTS aus der Ankunft; `native/video/src/dcc_tsf.c`), das der Arbeitsfaden im Videoteil (`src/video_gate.c`) nach der Uhr des Radios schreibt; die Zahlen lassen sich mit `mst2-eu-ts.conf` ändern ([`VIDEOPROFIL.md`](VIDEOPROFIL.md)). Die Ausgabe des originalen NavigationServers
wird erst unterdrückt, wenn der erste vollständige eigene Block gelungen ist. Bei Stopp, Fehler, fehlendem IDR oder
veraltetem Strom geht die Zuständigkeit sofort an den Werkspfad zurück.

**Seit beta.13** schreibt derselbe Videoteil (nur lesend, auch wenn er die Werksdaten nicht unterdrückt) die Struktur des Werksstroms mit
(`src/factory_capture.c`, Datei `/dev/shmem/mst2-eu-factory-ts.log`); die eigene PID-Wahl, der Takt und die Blockgröße werden an diesen Mitschnitt angepasst (beta.15; `tools/diagnose.cjs` leitet die Zahlen daraus ab).
Siehe [`MITSCHNITT.md`](MITSCHNITT.md). **Seit beta.15** zählt jeder Teil seine Schritte (`include/dcc_stage.h`, Java: `Stage.java`; [`DIAGNOSE.md`](DIAGNOSE.md)).

### Telefonbild über den Werks-Encoder (ab beta.28)

Statt den Strom des Telefons durchzureichen, entpackt der Videoteil (`NavigationServer`) das Telefonbild mit einem H.264-Decoder auf der CPU (`feed/`, FFmpeg, nur Decoder, nicht im Repository), schneidet es mittig auf 800×480 zu und schreibt es als NV12 in den **Eingabepuffer des Werks-Encoders** (Einsprung in `VE_Encode`, geprüft an den ersten acht Befehlswörtern; `src/ve_feed.c`). Encoder, Takt und Transportstrom bleiben die des Werks. Ist kein frisches Telefonbild da (älter als 2 s), der Puffer unpassend oder der Einsprung nicht gesetzt, bleibt die Werkskarte unberührt. Eine Phasensteuerung nach Telefon-Anschlüssen (`dcc_phase.h`) wechselt zum Vergleich zwischen Werks-Encoder und bisherigem Träger-Weg. Gemessen: Puffer 576 000 Byte, Zeilenlänge 800.

## Zielsperre

Der Paketbauer prüft die Originalfirmware und jede geänderte Komponente gegen die Zielbeschreibung in `targets/`
(zum Beispiel `MST2_EU_VW_P0879D.json`). Zur Laufzeit prüfen die Hooks Bibliotheksadressen und Funktionsanfänge, bevor
sie Prozessspeicher ändern. Eine Abweichung ist ein harter Stopp. Der Installer prüft die Dateien auf dem Gerät anhand
der Werte aus `stage.conf`, die aus derselben Zielbeschreibung erzeugt wird.

## Selbstschutz

Seit beta.11 schreiben die Teile Absturzmarken und beachten den Kill-Switch (`dcc_guard.h`). **Seit beta.14** kommen dazu (`dcc_boot.h`, Java: `Guard.java`): die Prüfung, ob der Prozess der eigene ist
(zuerst), und ein Journal auf `/persistence`, das Starts ohne Bestätigung zählt und nach zu vielen alle Teile abschaltet. Reihenfolge in jedem Teil: eigener Prozess → Kill-Switch → Aus-Marke → Boot-Entscheidung →
Absturzmarken. Die Entscheidung trifft der erste Teil im Start (Sperrdatei im RAM); die anderen lesen sie. Ausführlich mit Grenzen: [`SCHUTZ.md`](SCHUTZ.md).

**Seit beta.18** kommt für die CarPlay-Haken eine **Stufenleiter** dazu (`dcc_ap.h`): das Werks-CarPlay geht immer zuerst. Jede Verbindung des Telefons ist ein Versuch; Stufe 0 beobachtet nur, höhere Stufen ändern die Antworten (Schema A, Sender, Karten-Optionen) und werden erst nach einer guten Verbindung (mindestens 15 s) für die **nächste** zugeschaltet; zwei Fehlversuche nehmen die Stufe zurück (0 → aus). Journal (`/persistence/mst2-eu-ap.dat`) und Protokoll (`/persistence/mst2-eu-ap.log`) liegen im dauerhaften Speicher; ohne brauchbares Journal werden die Haken gar nicht eingebaut. Ausführlich: [`SCHUTZ.md`](SCHUTZ.md).

## Geänderte Dateien

Der Installer sichert und ersetzt:

- `/extbin/apps/cfg/iap2.cfg`
- `/extbin/apps/hmi/HMI/runHMI.sh` (nur eine Zeile im Boot-Klassenpfad; vorgefertigt und seit beta.12 CRC-neutral, d. h. gleiche Länge und CRC32 wie das Original; eine bekannte Community-Variante bleibt erhalten)
- `/extbin/apps/hmi/HMI/config/bundles.properties`
- `/etc/procman_core.cfg` (vorgefertigt, seit beta.12 ebenfalls mit Länge und CRC32 des Originals)

Die Nutzlast liegt unter `/extbin/apps/mst2-eu-carplay-maps`. Seit beta.14 kommt das Journal `/persistence/mst2-eu-boot.dat` hinzu (15 Byte; ein altes Journal entfernt der Installer, das aktuelle der Deinstaller), seit beta.18 das Stufen-Journal `/persistence/mst2-eu-ap.dat` (19 Byte, ebenso) und das Protokoll `/persistence/mst2-eu-ap.log` (der Deinstaller entfernt es). Der Deinstaller stellt die vier Originale wieder her
und entfernt die Nutzlast.
