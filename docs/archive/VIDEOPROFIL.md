# The video profile for the cluster (from beta.15)

**Archive: full text as of beta.38, kept for reference; parts describe older versions. / Archiv: Volltext Stand beta.38, zum Nachschlagen; Teile beschreiben ältere Fassungen.** Deutsch: [weiter unten](#deutsch).

> **In short:** until beta.14 the video part wrote each frame as soon as it came from the iPhone, in blocks of 64 packets, with the clock inside the video stream. That is **not** the shape that runs in a car in a related radio project
> (another cluster, `5NA 920 790 D`; [`QUELLEN.md`](../QUELLEN.md)). From beta.15 there are two profiles: **W** (default, factory-like, paced) and **U** (the earlier one). Whether the project owner's cluster (`5NA 920 791 B`) accepts the stream of W
> is **open**; the diagnosis ([`DIAGNOSE.md`](DIAGNOSE.md)) and the settings file below exist for that. Checked on a computer only.

> **Picture errors, frame rate, losses on longer drives (from beta.17):** what the iPhone's stream brings, how much fits into the channel to the cluster (capacity of this profile: `(packets per block − 1) · 184 · 1000 / block duration in ms` bytes per second, i.e. 345.6 KB/s at 26 packets every 13 ms and 456.1 KB/s at 34 packets every 13 ms) and how losses are handled: [`BILDQUALITAET.md`](BILDQUALITAET.md).

## Profile W (default)

The shape as described for this radio family (**our own capture of the factory stream** from test D is the evidence for the cluster intended here):

| Property | Value | Note |
|---|---|---|
| PAT / PMT | PAT on PID 0, PMT on PID `0x10` | PAT and PMT are in the **first** block of every session (`psi_repeat=0`) |
| Clock (PCR) | own PID `0x1000`, clock packets only | the clock does **not** ride in the video stream |
| Video | H.264 (type `0x1b`) on PID `0x11` | PES with PTS **and** DTS (equal), no AUD; SPS/PPS in front of every key frame |
| Rate | **constant**: every 13 ms a block of 34 packets (188 bytes each) | the rest of a block is null packets (PID `0x1fff`); every block starts with a clock packet |
| Time stamps | lead 320 ms: presentation time = clock + 320 ms | taken from the **arrival** of the frame, **not** from the iPhone's clock |
| Descriptor | AVC descriptor in the PMT from the SPS of the stream (profile, level) | only when an SPS was there before the first block |

The video part inside the `NavigationServer` does the pacing: a worker thread writes what is due (`write` to `isoTX`; the factory's own writes are swallowed meanwhile). A new frame is only put into the queue.

**Safeguards in profile W:** if the queue overflows (access units too large) it is emptied and the part waits for the next key frame; with no frame for 2 seconds the part hands the map back to the factory; with no
readable clock the part works in profile U (pacing needs a clock); every stop has a **counted reason** (`stop_*` in `hook_mst2-eu-stage-gate.txt`).

## Profile U (the earlier one, beta.5 to beta.14)

Every frame goes out at once in blocks of 64 packets, the clock rides in the video stream. It stays as a fallback (settings file: `profile=u`) so that a difference between beta.14 and beta.15 can be **separated**.

## The settings file `mst2-eu-ts.conf`

If a file `mst2-eu-ts.conf` is in the folder `mst2d-carplay-aid/` of the SD card (`/sdc1/…` or `/sdc0/…`), the video part reads it **at the start of every session**. Without a file the numbers above apply.

```
# example
profile=w
pmt_pid=0x10          # PID as a hex number, with or without 0x
pcr_pid=0x1000
video_pid=0x11
block_packets=34      # packets per block (4 to 64)
block_ms=13           # milliseconds per block
lead_ms=320           # lead of the time stamps
pes_dts=1             # 1: PTS and DTS, 0: PTS only
key_rai=0             # 1: random access indicator on the first packet of a key frame
psi_repeat=0          # 0: PAT/PMT only in the first block; N: every N blocks
pmt_descriptors=1     # 1: AVC descriptor in the PMT
# pat_hex=...  pmt_hex=...   376 hex characters each = one complete 188-byte packet, BOTH or none (factory PAT/PMT byte for byte)
```

- Keys: `profile` (`w`/`u`), `pat_pid`, `pmt_pid`, `pcr_pid`, `video_pid`, `block_packets`, `block_ms`, `psi_repeat`, `lead_ms`, `pes_dts`, `key_rai`, `pmt_descriptors`, `pat_hex`, `pmt_hex`. Unknown keys are counted and ignored.
- **An error in any line refuses the whole file** (nothing is half applied): the default applies, the log says `settings file mst2-eu-ts.conf REFUSED`, the counters `conf_state` ≥ 100 and `conf_error_line`.
- The counters/events show **what** was applied: `conf_state=1`, `conf_keys`, and with the first W stream the PIDs, block size, block rate and lead used.

**Ready file from the capture:** `node tools/diagnose.cjs <folder> --write-conf mst2-eu-ts.conf` (with `--tables` also the factory's PAT and PMT byte for byte). Put it on the card, restart.

## The two files in the tester package (from beta.17)

The numbers inside the program (34 packets every 13 ms, lead 320 ms) come from the comparison with a related project. **The tester's capture** (test D, beta.15) shows something else for **that** radio. So two files are provided, **both checked on a computer only** (the parser of the radio, `conf_file_check`, accepts them):

| File | Place in the package | Numbers | Origin |
|---|---|---|---|
| **Standard** `mst2-eu-ts.conf` | `CARD1_INSTALL/mst2d-carplay-aid/` (already on card 1) | 26 packets every 13 ms, lead 0, PTS = DTS, PAT/PMT only in the first block, PAT/PMT **byte for byte from the factory** | factory-like: mean rate of the factory ≈ 1984 packets/s = 26 packets every 13 ms [measured in the tester's capture (beta.15); raw data and evaluation stay private] |
| **Alternative** `mst2-eu-ts.conf` | `OPTIONAL_ALT_TS_CONF/` (**not** on the card; only when told to) | 34 packets every 13 ms, lead **840 ms**, PTS = DTS, PAT/PMT every 3 blocks (≈ per frame at 25 frames/s), PAT/PMT as above | the stream that runs in a car in a related project (Android Auto, **another** cluster `5NA 920 790 D`): blocks of 34 packets, a clock packet at the start of every block, PAT/PMT in the first block of each access unit; its sender keeps the time stamps 840 ms ahead of the sending clock (budget 13 ms per block + 40 ms decode + 200 ms stalls = 812 ms, rounded up on the 40 ms grid) |

- **Measured (recomputed on a computer):** the PAT and PMT **sections** from the tester's capture are **byte for byte equal** to the "production" tables of that project (PAT CRC `2d50981b`, PMT CRC `fee61f98`); only the wrapping into the 188-byte packet differs (there the PAT carries an adaptation field as padding, the factory puts the padding behind the payload). That backs the PIDs, tables and the descriptors `0x2a`/`0x28` of both files.
- **Not measured:** which of the two pacings the cluster `5NA 920 791 B` accepts. The factory itself sends ≈ 3 Mbit/s (≈ 1984 packets/s) on average with about 10.5 clock marks per second, **not** every 13 ms; both files put a clock packet every 13 ms (allowed, but different from the factory).
- **When the alternative?** Only when the diagnosis shows the stream **arrived** (`iso_opens` > 0, `sessions` > 0, frames and key frames > 0, no `stop_*`) but the cluster still shows the factory map. Then put the file from `OPTIONAL_ALT_TS_CONF/` in place of the standard file on card 1 and do a **new run**; the counters show in `conf_state` which numbers applied. Putting the standard file back is a copy as well.
- **Make it yourself:** `node tools/diagnose.cjs <folder with the capture> --write-conf mst2-eu-ts.conf --variant tetesh` (PIDs and tables from the capture, pacing as in the table). Without `--variant` the tool derives only PIDs, descriptor and tables from **this** capture: the factory writes every packet in **two pieces** (4 bytes header, 184 bytes payload), so block size, block time and PAT repetition are **not** derivable and are left out (since beta.17) instead of invented (before, "0 packets, 1 ms" came out, which the parser would have refused).

## Order for the car (suggestion)

1. First tests A and D of the instructions (no iPhone): they stay unchanged and deliver the capture and `iso_opens`.
2. On a computer: run `diagnose.cjs` on the folder with the capture; if the derivation differs from the default, hand out the generated `mst2-eu-ts.conf` with it.
3. Then tests B/C/E (with the iPhone). On failure `diagnose.cjs` first, then (only if the stream arrived and the radio restarts) `profile=u` for comparison.

## What we do **not** know

- Whether the cluster `5NA 920 791 B` accepts the stream of W. The numbers come from another cluster; our capture (test D) is the only check for this one.
- Whether `delay(2)` in the thread keeps the 13 ms rate (in the computer test with a faked clock: 11 to 15 ms apart, 13 on average).
- Whether the iPhone sends key frames **without being asked**. beta.15/16 requested **none**. From beta.17 a small controller exists (`altctl.c`: `showUI` with the map address, then `forceKeyFrame`, with retries and an upper limit); **unchecked in a radio** whether the iPhone answers. Frames are dropped until the first key frame (`frames_dropped_before_key`, `access_units_waiting_for_key`).
- Whether the radio starts the video part at all: it only starts when the radio opens `isoTX` (presumably only with the factory navigation running and the map view in the cluster).
- Whether a stream the cluster does not accept resets the radio. In beta.6 the radio reset; whether the video stream is the cause is open.

## Checked (on a computer)

`native/video/tests/tsf_test.c` (306 checks: block layout, PCR step, PTS/DTS, SPS/PPS, overflow, error cases; ASAN/UBSAN; against real H.264 with `ffprobe`/`ffmpeg`), `tsconf_test.c` (parser of the settings file),
`native/delphi-qnx/test/gate_host.c` (the video part itself with a faked file system, `isoTX`, clock and shared slot: sessions, pacing, stops, write failures, overflow, settings file, kill switch, no clock).
**Not** in a radio.

---

<a id="deutsch"></a>

# Das Videoprofil für das Kombi (ab beta.15)

> **Kurz:** Bis beta.14 schrieb der Videoteil ein Bild, sobald es vom iPhone kam, in Blöcken zu 64 Paketen, mit der Uhr im Videostrom. Das ist **nicht** die Form, die bei einem verwandten Radio-Projekt in einem Auto läuft
> (anderes Kombi, `5NA 920 790 D`; [`QUELLEN.md`](../QUELLEN.md)). Ab beta.15 gibt es zwei Profile: **W** (Voreinstellung, werksnah, getaktet) und **U** (das frühere). Ob das Kombi des Projekteigners (`5NA 920 791 B`) den Strom von W annimmt,
> ist **offen**; dafür gibt es die Diagnose ([`DIAGNOSE.md`](DIAGNOSE.md)) und die Einstellungsdatei unten. Nur am Rechner geprüft.

> **Bildfehler, Bildrate, Verluste bei längerer Fahrt (ab beta.17):** was der Strom des iPhones mitbringt, wie viel in den Kanal zum Kombi passt (Kapazität dieses Profils: `(Pakete je Block − 1) · 184 · 1000 / Blockdauer in ms` Byte je Sekunde, also 345,6 KB/s bei 26 Paketen je 13 ms und 456,1 KB/s bei 34 Paketen je 13 ms) und wie Verluste behandelt werden: [`BILDQUALITAET.md`](BILDQUALITAET.md).

## Profil W (Voreinstellung)

Der Aufbau, wie er für diese Radio-Familie beschrieben ist (**unser eigener Mitschnitt des Werksstroms** aus Test D ist der Beleg für das hier vorgesehene Kombi):

| Eigenschaft | Wert | Hinweis |
|---|---|---|
| PAT / PMT | PAT auf PID 0, PMT auf PID `0x10` | PAT und PMT stehen im **ersten** Block jeder Sitzung (`psi_repeat=0`) |
| Takt (PCR) | eigene PID `0x1000`, nur Taktpakete | die Uhr läuft **nicht** im Videostrom |
| Video | H.264 (Typ `0x1b`) auf PID `0x11` | PES mit PTS **und** DTS (gleich), ohne AUD; SPS/PPS vor jedem Schlüsselbild |
| Rate | **konstant**: alle 13 ms ein Block zu 34 Paketen (je 188 Byte) | der Rest eines Blocks sind Leerpakete (PID `0x1fff`); jeder Block beginnt mit einem Taktpaket |
| Zeitstempel | Vorlauf 320 ms: Anzeigezeit = Takt + 320 ms | gemessen an der **Ankunft** des Bildes, **nicht** an der Uhr des iPhones |
| Beschreibung | AVC-Beschreibung in der PMT aus dem SPS des Stroms (Profil, Level) | steht nur, wenn ein SPS vor dem ersten Block da war |

Das Takten macht der Videoteil im `NavigationServer`: ein Arbeitsfaden schreibt, was fällig ist (`write` auf `isoTX`, die Werksdaten werden währenddessen verschluckt). Ein neues Bild wird nur in die Warteschlange gestellt.

**Schutzmaßnahmen im Profil W:** läuft die Warteschlange über (zu große Bildeinheiten), wird sie geleert und auf das nächste Schlüsselbild gewartet; kommt 2 Sekunden kein Bild, gibt der Teil die Karte an das Werk zurück; hat das Radio keine
lesbare Uhr, arbeitet der Teil im Profil U (Takten braucht eine Uhr); jeder Abbruch hat einen **gezählten Grund** (`stop_*` in `hook_mst2-eu-stage-gate.txt`).

## Profil U (das frühere, beta.5 bis beta.14)

Jedes Bild geht sofort in Blöcken zu 64 Paketen hinaus, die Uhr läuft im Videostrom. Es bleibt als Rückfall (Einstellungsdatei: `profile=u`), damit sich ein Unterschied zwischen beta.14 und beta.15 **trennen** lässt.

## Die Einstellungsdatei `mst2-eu-ts.conf`

Liegt eine Datei `mst2-eu-ts.conf` im Ordner `mst2d-carplay-aid/` der SD-Karte (`/sdc1/…` oder `/sdc0/…`), liest der Videoteil sie **am Beginn jeder Sitzung**. Ohne Datei gelten die Zahlen oben.

```
# Beispiel
profile=w
pmt_pid=0x10          # PID als Hexzahl, mit oder ohne 0x
pcr_pid=0x1000
video_pid=0x11
block_packets=34      # Pakete je Block (4 bis 64)
block_ms=13           # Millisekunden je Block
lead_ms=320           # Vorlauf der Zeitstempel
pes_dts=1             # 1: PTS und DTS, 0: nur PTS
key_rai=0             # 1: Zugriffsmarke im ersten Paket eines Schlüsselbilds
psi_repeat=0          # 0: PAT/PMT nur im ersten Block; N: alle N Blöcke
pmt_descriptors=1     # 1: AVC-Beschreibung in der PMT
# pat_hex=...  pmt_hex=...   je 376 Hexzeichen = ein vollständiges 188-Byte-Paket, BEIDE oder keines (Werks-PAT/PMT 1:1)
```

- Schlüssel: `profile` (`w`/`u`), `pat_pid`, `pmt_pid`, `pcr_pid`, `video_pid`, `block_packets`, `block_ms`, `psi_repeat`, `lead_ms`, `pes_dts`, `key_rai`, `pmt_descriptors`, `pat_hex`, `pmt_hex`. Unbekannte Schlüssel werden gezählt und ignoriert.
- **Ein Fehler in einer Zeile lehnt die ganze Datei ab** (nichts wird halb übernommen): die Voreinstellung gilt, im Protokoll steht `settings file mst2-eu-ts.conf REFUSED`, in den Zählern `conf_state` ≥ 100 und `conf_error_line`.
- Die Zähler/Ereignisse zeigen, **was** angewendet wurde: `conf_state=1`, `conf_keys`, und beim ersten W-Strom die benutzten PIDs, Blockgröße, Blocktakt und Vorlauf.

**Fertige Datei aus dem Mitschnitt:** `node tools/diagnose.cjs <ordner> --write-conf mst2-eu-ts.conf` (mit `--tables` zusätzlich PAT und PMT des Werks byteweise). Danach auf die Karte legen, neu starten.

## Die beiden Dateien im Tester-Paket (ab beta.17)

Die Zahlen im Programm (34 Pakete je 13 ms, Vorlauf 320 ms) stammen aus dem Vergleich mit einem verwandten Projekt. Der **Mitschnitt des Testers** (Test D, beta.15) zeigt für **dieses** Radio etwas anderes. Deshalb liegen zwei Dateien bereit, **beide nur am Rechner geprüft** (der Parser des Radios, `conf_file_check`, nimmt sie an):

| Datei | Ort im Paket | Zahlen | Herkunft |
|---|---|---|---|
| **Standard** `mst2-eu-ts.conf` | `CARD1_INSTALL/mst2d-carplay-aid/` (liegt schon auf Karte 1) | 26 Pakete je 13 ms, Vorlauf 0, PTS = DTS, PAT/PMT nur im ersten Block, PAT/PMT **byteweise vom Werk** | werksnah: mittlere Rate des Werks ≈ 1984 Pakete/s = 26 Pakete je 13 ms [gemessen am Mitschnitt des Testers (beta.15); Rohdaten und Auswertung bleiben privat] |
| **Alternative** `mst2-eu-ts.conf` | `OPTIONAL_ALT_TS_CONF/` (**nicht** auf der Karte; nur auf Anweisung) | 34 Pakete je 13 ms, Vorlauf **840 ms**, PTS = DTS, PAT/PMT alle 3 Blöcke (≈ je Bild bei 25 Bildern/s), PAT/PMT wie oben | der Strom, der bei einem verwandten Projekt (Android Auto, **anderes** Kombi `5NA 920 790 D`) im Auto laufen soll: Blöcke zu 34 Paketen, ein Taktpaket am Anfang jedes Blocks, PAT/PMT im ersten Block jeder Bildeinheit; sein Sender hält die Zeitstempel 840 ms vor der Sendeuhr (Budget 13 ms je Block + 40 ms Decodierung + 200 ms Stau = 812 ms, auf das 40-ms-Raster aufgerundet) |

- **Gemessen (am Rechner nachgerechnet):** die PAT- und die PMT-**Abschnitte** aus dem Mitschnitt des Testers sind **byteweise gleich** den „production"-Tabellen dieses Projekts (PAT-CRC `2d50981b`, PMT-CRC `fee61f98`); nur die Verpackung in das 188-Byte-Paket weicht ab (dort trägt die PAT ein Anpassungsfeld als Füllung, beim Werk steht die Füllung hinter den Nutzdaten). Das stützt PIDs, Tabellen und Beschreibungen `0x2a`/`0x28` von beiden Dateien.
- **Nicht gemessen:** welche der beiden Pacings das Kombi `5NA 920 791 B` annimmt. Das Werk selbst schickt im Mittel ≈ 3 Mbit/s (≈ 1984 Pakete/s) mit etwa 10,5 Taktmarken je Sekunde, **nicht** alle 13 ms; beide Dateien setzen alle 13 ms ein Taktpaket (zulässig, aber anders als das Werk).
- **Wann die Alternative?** Nur wenn die Diagnose zeigt, dass der Strom **ankam** (`iso_opens` > 0, `sessions` > 0, Bilder und Schlüsselbilder > 0, kein `stop_*`), das Kombi aber unverändert die Werkskarte zeigt. Dann die Datei aus `OPTIONAL_ALT_TS_CONF/` anstelle der Standarddatei auf Karte 1 legen und einen **neuen Lauf** machen; die Zähler zeigen bei `conf_state`, welche Zahlen galten. Das Zurückspielen der Standarddatei ist ebenso ein Kopiervorgang.
- **Selber erzeugen:** `node tools/diagnose.cjs <Ordner mit dem Mitschnitt> --write-conf mst2-eu-ts.conf --variant tetesh` (PIDs und Tabellen aus dem Mitschnitt, Takt wie in der Tabelle). Ohne `--variant` leitet das Werkzeug aus **diesem** Mitschnitt nur PIDs, Beschreibung und Tabellen ab: das Werk schreibt jedes Paket in **zwei Teilen** (4 Byte Kopf, 184 Byte Nutzlast), Blockgröße, Blockzeit und PAT-Wiederholung sind daraus **nicht** ableitbar und werden (seit beta.17) weggelassen statt erfunden (vorher entstanden „0 Pakete, 1 ms", die der Parser abgelehnt hätte).

## Reihenfolge fürs Auto (Vorschlag)

1. Erst die Tests A und D der Anleitung (ohne iPhone): sie bleiben unverändert und liefern den Mitschnitt und `iso_opens`.
2. Am Rechner: `diagnose.cjs` auf den Ordner mit dem Mitschnitt anwenden; weicht die Ableitung von der Voreinstellung ab, die erzeugte `mst2-eu-ts.conf` mitgeben.
3. Dann die Tests B/C/E (mit iPhone). Bei Misserfolg zuerst `diagnose.cjs`, dann (nur wenn der Strom ankam und das Radio sich neu startet) `profile=u` zum Vergleich.

## Was wir **nicht** wissen

- Ob das Kombi `5NA 920 791 B` den Strom von W annimmt. Die Zahlen stammen von einem anderen Kombi; unser Mitschnitt (Test D) ist die einzige Prüfung für dieses.
- Ob `delay(2)` im Faden den Takt von 13 ms hält (im Rechnertest mit einer nachgebauten Uhr: 11 bis 15 ms Abstand, im Mittel 13).
- Ob das iPhone **ohne Anforderung** Schlüsselbilder schickt. beta.15/16 forderten **keines** an. Ab beta.17 gibt es eine kleine Steuerung (`altctl.c`: `showUI` mit der Karten-Adresse, danach `forceKeyFrame`, mit Wiederholung und Obergrenze); **im Radio ungeprüft**, ob das iPhone darauf antwortet. Bis zum ersten Schlüsselbild werden Bilder verworfen (`frames_dropped_before_key`, `access_units_waiting_for_key`).
- Ob das Radio den Videoteil überhaupt startet: er beginnt erst, wenn das Radio `isoTX` öffnet (vermutlich nur mit laufender Werksnavigation und Kartenansicht im Kombi).
- Ob ein Strom, den das Kombi nicht annimmt, das Radio zurücksetzt. In beta.6 setzte sich das Radio zurück; ob der Videostrom die Ursache ist, ist offen.

## Geprüft (am Rechner)

`native/video/tests/tsf_test.c` (306 Prüfungen: Aufbau der Blöcke, PCR-Schritt, PTS/DTS, SPS/PPS, Überlauf, Fehlerfälle; ASAN/UBSAN; mit `ffprobe`/`ffmpeg` gegen echten H.264-Strom), `tsconf_test.c` (Parser der Einstellungsdatei),
`native/delphi-qnx/test/gate_host.c` (der Videoteil selbst mit nachgebautem Dateisystem, `isoTX`, Uhr und gemeinsamem Speicher: Sitzungen, Takt, Abbrüche, Schreibfehler, Überlauf, Einstellungsdatei, Notfalldatei, ohne Uhr).
**Nicht** im Radio.
