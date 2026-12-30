# Picture quality: artefacts, frame rate, sync (from beta.17)

**Archive: full text as of beta.38, kept for reference; parts describe older versions. / Archiv: Volltext Stand beta.38, zum Nachschlagen; Teile beschreiben ältere Fassungen.** Deutsch: [weiter unten](#deutsch).

> **The honest answer first:** nobody can promise that "everything is transmitted and shown perfectly, 100 %" – neither can this project. The picture depends on three things we do not control (the iPhone with its iOS version, the
> decoder in the cluster, the transmission path), and a car test with the map stream is **still outstanding** (beta.15 and beta.16 did not yet bring a picture stream into the cluster at all).
> What we can do and have **built** in beta.17: (1) **notice** every loss between the parts instead of passing over it silently; (2) on a loss **hold the last good picture** instead of showing a delta frame without its
> reference, and immediately **ask for a new key frame**; (3) **measure** what the iPhone really sends and where something gets lost, so the open questions are answered with **numbers** after the next run instead of guesses.
> **All of it is checked on a computer only (unit tests, stress test, ARM build); nothing is checked in a radio or in a car.**

## 1. What users report – and what may be behind it

Reports from users of related projects (communicated by the client): "picture shows artefacts on a longer drive", "frame rate does not fit", "picture sync does not fit". For **this** project none of it is measured, because the map stream has not reached the cluster yet. The table collects **which causes are possible in our path** and which step of the diagnosis ([`DIAGNOSE.md`](DIAGNOSE.md), section "Picture quality") shows them:

| Observation | Possible cause in our path | Shows in |
|---|---|---|
| Blocks, stripes, smearing that does not recover by itself | **Picture data got lost between the CarPlay part and the video part** (shared slot overwritten before it was read); afterwards a delta frame would have been shown without its reference (**unnoticed** up to beta.16) | q6 (`slot_loss_events`, `slot_publishes_lost`) |
| same | **The queue to the cluster overflowed** (iPhone stream bigger than the channel): up to beta.16 an access unit could be cut off in the middle of a packet and the key frame was missing afterwards | q7 (`queue_overflows`), q3 (load) |
| same | The cluster does not decode the **stream of the iPhone** cleanly (another profile than the factory stream: High instead of Baseline, CABAC, B-frames, larger size) | q1, q9, q10 and **a person** (photo/video of the cluster) |
| An error stays for a long time | **Large distance between key frames**: the iPhone sends one only at the start or on request | q4 (`idr_gap_max_ms`) |
| Error arising **inside the cluster** | The radio **cannot see** it (it only knows what it writes) | a person only |
| Frame rate too low, stutter | iPhone: maps app draws 15 instead of 30 frames/s (section 4); sender policy/heat; **stream bigger than the channel** (frames wait or are dropped); **still map** (no error: the iPhone then sends few frames) | q2, q3, q5, q7 |
| Picture "lags" / not in sync | queue up to about 0.8 s (1536 packets); lead of the time stamps (`lead_ms`: 0 factory-like, 840 ms with the alternative file) and pacing (26 or 34 packets per 13 ms) | q3, q7, `clock_resyncs`; **test drive with both files** |
| Map jumps back to the factory map | 2 s without a picture (`stop_no_frames_2s`), 5 s without a key frame after a loss (`stop_no_key_frame`), the phone ends the video (`stop_phone_stopped`) | q5, q6, `stop_*` |

## 2. What is built since beta.17 (checked on a computer only)

1. **Noticing losses.** The shared slot (a mailbox for the newest picture; "slot", version 2) advances the sequence number by 2 per picture. If it jumps by more than 2 when read, pictures were overwritten before the video part read them: that is counted (`slot_loss_events`, `slot_publishes_lost`) and triggers the recovery. The verdict "read failed" is only given when the sequence number **stands still** (before, a simultaneous write could cause a false stop).
2. **No delta frame without its reference.** After a loss the next delta frame is **not passed on**; the cluster keeps the last good picture until a new key frame arrives.
3. **Asking for a new key frame – the way back.** The video part in the `NavigationServer` writes the reason (1 jump in the slot, 2 queue overflow, 4 waiting for the key frame, 8 stop without a key frame) back into the shared slot; the CarPlay part reads it and sends `forceKeyFrame` to the iPhone (the same control as `showUI`). **Rule:** one episode per loss; the first command immediately, repeats after 1, 2, 4, 8 s (cap 8 s), at most 12 tries, at least 500 ms between two episodes; the episode ends as soon as a new key frame was published. If none arrives within 5 s the radio hands the map back to the factory display (`stop_no_key_frame`) instead of holding a broken picture.
4. **Queue.** On overflow only waiting data is dropped; the access unit being sent stays **complete** (no truncated PES packet, continuity counters gapless, time stamps rewound), the key frame is re-queued if it fits, else a new one is requested.
5. **Configuration.** Empty and unchanged video configurations no longer count as a change; a picture over 244 KB (size of the shared slot: 250,000 bytes) is not cut off but dropped and a new key frame requested.
6. **Two bugs fixed that would have falsified the measurement:** reading the picture type (Exp-Golomb) returned only the suffix instead of `2^k−1+suffix` (I/P/B would have been counted swapped); a comparison function of the C library that does not exist in the CarPlay program was replaced by an own loop (otherwise the check `verify.sh` would have refused the part).
7. **Measuring.** Counters for the shape of the stream (pictures and kilobytes per second, gaps between pictures, distance between key frames), for P/B/I, largest picture, the recovery and the queue (list in [`DIAGNOSE.md`](DIAGNOSE.md)); plus the **SPS/PPS** of the iPhone stream in the event log, read by `tools/h264probe.cjs` (profile, level, size, reference frames, CAVLC/CABAC, B-frames, announced frame rate).

**Checked on a computer:** 10 unit tests of the video path (including a stress test with simultaneous writing and reading), 71 checks of the video part with an artificial stream (including a checker for the generated transport stream: continuity counters, PES lengths), 68 of the control (recovery), ARM build and `verify.sh`. **Not checked:** everything inside a radio and a car.

## 3. Individualities – what may differ from case to case

| Individuality | Why it matters | What is proven | What is open / how it is measured |
|---|---|---|---|
| **Stream of the iPhone** (profile, level, size, CABAC, B-frames) | The factory stream is **Baseline 3.1, 800×480, 1 reference frame, CAVLC, no B-frames, no timing in the SPS** (from the tester's capture, beta.15, read on a computer). We pass the iPhone stream on **unchanged** (pass-through) | the factory stream (left) | what the iPhone sends: **open** until the first run with beta.17 → q1, q9, q10 |
| **Decoder in the cluster** | Which profiles/sizes the cluster accepts is **not documented**; the factory map is always Baseline 3.1 | – | only by test drive: photo/video of the cluster (step "The cluster shows the map") |
| **Frame rate of the iPhone** | We offer `maxFPS 25` as a ceiling (up to beta.17: 30; whether 25 runs more smoothly is unchecked). Below the ceiling the iPhone decides itself (section 4) | the description we offer | the real rate: q2 |
| **Data rate against channel** | The channel to the cluster is fixed at 26 packets per 13 ms ≈ **2.8 Mbit/s of video** (factory-like, 345.6 KB/s) or 34 packets per 13 ms ≈ **3.7 Mbit/s** (alternative file, 456.1 KB/s); the factory itself sends ≈ 3 Mbit/s on average | the capacity (computed from the packet numbers) | bit rate of the iPhone: q3; overflow: q7 |
| **Loss between the parts** | see section 1 | detection and recovery are built and checked on a computer | how often it happens in the radio: q6 |
| **Answer of the iPhone to `forceKeyFrame`** | The phone (or a wireless adapter in between) may **ignore** the command; then no new key frame comes | `showUI` and `forceKeyFrame` use the same path; whether the iPhone accepts `forceKeyFrame` is **not measured** | q6 (`recover_*`, `keyframe_*`) |
| **Still map** | With a still map the iPhone may send no picture for longer than 2 s; the video part then hands the map back to the factory display (`STALE_MS 2000`) and takes it again with the next picture → possible **flip-flop** | **open** (a design question, not measured) | `au_gaps_over_1000ms`, `stop_no_frames_2s`, `window_au_min` (seconds without a picture) |
| **Long drive** | Heat at the iPhone (per Luka's analysis of the iOS binaries: frame rate limit 15 or 5 at higher heat levels, **not** re-measured on a real iPhone), queue, memory | – | measured duration q11 (under 10 min of stream: "says nothing"); drive **at least 30 min** |
| **Pacing and time stamps** | 26 or 34 packets per 13 ms, lead 0 or 840 ms, PAT/PMT only in the first block or every 3 blocks: the cluster may accept only one of them cleanly | PIDs and tables: **byte for byte equal** to those of the related project (recomputed on a computer) | which pacing looks better in the cluster: **test drive only**, see [`VIDEOPROFIL.md`](VIDEOPROFIL.md) |
| **Another iPhone / iOS version** | Sender policy and maps app change with iOS (Luka's analysis covers the iOS 26.6 and 27.0 binaries) | – | report from the tester: iPhone model, iOS version, cable or adapter (template in the instructions) |
| **Other radios, clusters, firmware** | This project is for the radio `MST2_EU_VW_P0879D` (MU 0879) and the AID `5NA 920 791 B`; the tester's cluster is a 12.3″ cluster | – | individual case; results do not carry over automatically |
| **Change of size/rotation during a run** | every new configuration starts with a new key frame (picture stalls briefly) | handling built | q10 |

## 4. Frame rate: what the iPhone decides – and the lever we have **not** built

Source: the public documentation of **another** project ([`luka-dev/mib2q-carplay-rgi`](https://github.com/luka-dev/mib2q-carplay-rgi), GPL-3.0, folder `docs/altscreen-and-video/`, for Audi MHI2Q with a Qualcomm processor, iOS 26.6/27.0; we took **nothing** over, only read facts, see [`QUELLEN.md`](../QUELLEN.md)). Much of it was measured on a **laboratory phone (vphone)**, not on a real iPhone, and not on our radio:

- The iPhone chooses the rate on a **ladder by the estimated bandwidth** (below 0.5 Mbit/s 10 frames/s, below 1 Mbit/s 20, below 4 Mbit/s 30, else 60) and clamps it to the offered `maxFPS`. With a **USB connection** with CarPlay it takes the ceiling **directly**. By default the ladder never selects 10 or 20 because the floor is 1 Mbit/s.
- Without further information the maps app draws the second display in the lab at **15 frames/s** (measured: 16–21 frames/s at the output). With the vehicle identifier **PPID** (part of the iAP2 identification, parameter 34) the phone selects the profile **`mapsRefreshRate=30`** from its vehicle profile catalogue: in the lab **29.7 frames/s** at the output (`PPID_PROFILE_COMPARISON.md`, `ALTSCREEN_FRAME_RATE.md` in Luka's project). The effect depends on the profile version installed on the phone and reverts on a connection without PPID.
- **Our radio sends – per the iAP2 log of the radio from the tester's beta.16 run (`shm_iap2.log`, the message `IdentificationInformation`) – no PPID:** it sends name, model, manufacturer, serial number, firmware, hardware version, the message lists, power source, the external accessory protocols, languages, the transport components (USB host with CarPlay, Bluetooth) and the location component, i.e. parameters 0–10, 12, 13, 16, 17, 22 and 30, **no parameter 34**. Whether the maps app of **this** phone therefore draws at 15 frames/s is **not measured**: q2 shows it with the next run (the phone usually announces **no** frame rate in the SPS; the number in q2 is the one that really arrived).
- The phone has an **outgoing queue of 67 ms** of picture duration: if reading the socket stalls briefly it drops frames even with ample bandwidth. Our receiving thread only writes into the shared slot (one picture, always the newest, without waiting for the video part) and therefore **cannot** be held up by the video part; whether other delays in the CarPlay program of the radio add to it is **not measured**.

**Levers (not built, documented only):**

| Lever | Effect (per the source) | Why not built |
|---|---|---|
| Append **PPID** to the identification (`mapsRefreshRate=30`) | maps app draws 30 instead of 15 frames/s (lab) | The identifier selects a **vehicle profile with further settings** depending on the installed profile version; whether a value that only changes the frame rate in one version does more in another, we do not know. Decision of the client; only sensible after q2 |
| Request a **regular key frame** (e.g. every 2 s, like tetesh) | limits how long an error stays | costs channel (a key frame is big); wireless adapters may ignore the command; only after q4/q6 |
| **Transcode** in the radio (plan B, section 5) | fixed size, profile, rate, key frame distance, bit rate | big effort, needs access to the decoder/encoder of the radio, more delay; only if q1/q3/q7 show that the pass-through path is not enough |
| **Read the telemetry of the phone** (opcode 5 in stream 111: submitted frames, dropped frames) | shows whether the iPhone itself drops frames | documented only (Luka); effort against benefit after the first run |
| **Repeat the last picture** with a still map | prevents the flip-flop (section 3) | first find out whether it occurs at all (`au_gaps_over_1000ms`) |

## 5. tetesh: how does that project handle fps and video?

Project [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) (documentation `docs/en`): **Android Auto** (not CarPlay) in the cluster `5NA 920 790 D` on a radio **without** factory navigation, tested in a car. **According to the project's documentation** (not verified by us):

- The project **decodes** the picture of the Android phone and **re-encodes it** with the hardware encoder of the radio: **Baseline, level 3.1, 25 frames/s, target rate about 5 Mbit/s, one key frame every 50 frames (≈ 2 s)**.
- It sends **one picture per 40 ms tick** (25 frames/s), chosen after full decoding; the time stamps are **840 ms ahead of the send clock** (budget 13 ms per block + 40 ms decoding + 200 ms backlog = 812 ms, rounded up to the 40 ms grid). Blocks of **34 packets every 13 ms**, a clock packet at the start of the block, PAT/PMT with every picture.
- That gives the project **full control**: fixed size, profile, rate, key frame distance – an error in the picture stays ≈ 2 s at most. The price: transcoding costs processing time and delay and needs access to the decoder and encoder of the radio.

**What we have of it and what not:** We **pass the iPhone stream through** (no transcoding): little load, no extra access, the factory navigation stays – but **no control** over what the iPhone sends. Only the **alternative file** `OPTIONAL_ALT_TS_CONF` (34 packets per 13 ms, lead 840 ms, PAT/PMT every 3 blocks) comes from tetesh, as a **second try** for the pacing numbers; PIDs and tables are **byte for byte equal** to those of that project (recomputed on a computer). Its remedy against errors (regular key frame) is replaced by **detect loss → hold picture → request a key frame**, which does not cover an error **inside the cluster**. **Licence:** that project is under a mixed licence with non-commercial terms, ours is MIT: **no code, no text taken** ([`QUELLEN.md`](../QUELLEN.md)). Its result applies to a **different cluster** and Android Auto; it does **not automatically** apply to the AID `5NA 920 791 B`.

## 6. Plan B: transcoding (only if the measurement asks for it)

Only if the next run shows that (a) the cluster does not show the iPhone stream cleanly (q1 differs **and** photos show errors), or (b) the channel cannot carry the stream (q3 above 100 %, q7 overflows, also with the alternative file). The direction would then be: decode the stream in the radio and re-encode it with a **fixed** size, Baseline 3.1, 25 frames/s, a bit rate below the capacity and a key frame every ≈ 2 s (as tetesh does). **Not started**; depends on whether the hardware decoder/encoder of the radio can be reached from our part (open).

## 7. What the next run of the tester settles

| Question | Answer in | Afterwards |
|---|---|---|
| Does a stream reach the cluster at all? | chain section "Map picture" (b13–b18) and the photo | If not: that first (hooks, schema, `isoTX`), not the picture quality |
| What does the iPhone send (profile/size/frame rate)? | q1, q2, q9 | With a difference from the factory and errors in the photo: consider plan B |
| Does the stream fit the channel? | q3, q7 | On overflow: try the alternative file (34/13), then plan B |
| Are pictures lost? Does the recovery help? | q6 | On "given up": the phone (or adapter) ignores `forceKeyFrame` → plan B or a regular key frame |
| How far apart are key frames? | q4 | Over 10 s: lever "regular key frame" |
| Does the still map disturb? | q5, `stop_no_frames_2s` | Lever "repeat the last picture" |
| Does it hold a longer drive? | q11 (at least 30 min of stream) | – |
| Does the picture in the cluster look clean? | **a person only:** photo/video, description ("blocks", "stripes", "freezing", "green") | – |

## 8. Limits (honest)

- The counters show what was counted **in the radio**; PASS means "nothing found", **not** "the cluster shows a flawless picture".
- Everything in this document about the behaviour of the **iPhone** (frame rate, ladder, heat, queue, `mapsRefreshRate`) comes from the **analysis of another project** (binaries, laboratory phone); on a real iPhone and on **our** radio it is **not measured**.
- The recovery is checked **on a computer** (artificial losses, stress test, counterpart as test piece); that the iPhone accepts `forceKeyFrame` and answers with a key frame is **open**.
- The SPS/PPS reader is checked on real x264 streams against `ffprobe`; **which profile the cluster accepts** is unknown.
- **100 %** cannot be promised. With beta.17 every error can be **noticed, counted and (as far as it arises with us) repaired**; what remains is measured and decided afterwards.

---

<a id="deutsch"></a>

# Bildqualität: Artefakte, Bildrate, Synchronität (ab beta.17)

> **Die ehrliche Antwort zuerst:** Dass „zu 100 % alles perfekt übermittelt und angezeigt wird", kann **niemand** zusichern – auch dieses Projekt nicht. Das Bild hängt von drei Dingen ab, die wir nicht in der Hand haben
> (dem iPhone mit seiner iOS-Version, dem Decoder im Kombi, dem Übertragungsweg), und ein Test im Auto mit dem Kartenstrom steht **noch aus** (beta.15 und beta.16 haben noch gar keinen Bildstrom bis ins Kombi gebracht).
> Was wir tun können und in beta.17 **eingebaut** haben: (1) jeden Verlust zwischen den Teilen **bemerken**, statt ihn still zu übergehen; (2) bei einem Verlust das **letzte gute Bild halten**, statt ein Zwischenbild ohne sein
> Vorbild zu zeigen, und sofort ein **neues Schlüsselbild anfordern**; (3) **messen**, was das iPhone wirklich sendet und wo etwas verloren geht, damit die offenen Fragen nach dem nächsten Lauf mit **Zahlen** beantwortet werden
> statt mit Vermutungen. **Alles davon ist nur am Rechner geprüft (Modultests, Stresstest, ARM-Bau); nichts ist im Radio oder im Auto geprüft.**

## 1. Was Anwender berichten – und was dahinterstecken kann

Berichte von Anwendern verwandter Projekte (Mitteilung des Auftraggebers): „Bild zeigt Artefakte bei längerer Fahrt", „Bildrate passt nicht", „Bildsynchronität passt nicht". Für **dieses** Projekt ist nichts davon gemessen, weil der Kartenstrom das Kombi noch nicht erreicht hat. Die folgende Tabelle sammelt, **welche Ursachen in unserem Weg möglich sind** und welcher Schritt der Diagnose ([`DIAGNOSE.md`](DIAGNOSE.md), Abschnitt „Bildqualität") sie zeigt:

| Beobachtung | Mögliche Ursache in unserem Weg | Zeigt sich in |
|---|---|---|
| Blöcke, Streifen, Verschmieren, das sich nicht von selbst erholt | **Bilddaten gingen zwischen CarPlay-Teil und Videoteil verloren** (gemeinsamer Speicher überschrieben, bevor er gelesen wurde); danach wäre ein Zwischenbild ohne sein Vorbild gezeigt worden (bis beta.16 **unbemerkt**) | q6 (`slot_loss_events`, `slot_publishes_lost`) |
| dito | **Die Warteschlange zum Kombi lief über** (iPhone-Strom größer als der Kanal): bis beta.16 konnte dabei eine Bildeinheit mitten im Paket abgeschnitten werden und das Schlüsselbild fehlte danach | q7 (`queue_overflows`), q3 (Auslastung) |
| dito | Das Kombi decodiert den **Strom des iPhones** nicht sauber (anderes Profil als der Werksstrom: High statt Baseline, CABAC, B-Bilder, größere Auflösung) | q1, q9, q10 und **ein Mensch** (Foto/Video des Kombis) |
| Ein Fehler bleibt lange stehen | **Großer Abstand zwischen Schlüsselbildern**: das iPhone sendet eines nur zu Beginn oder auf Anforderung | q4 (`idr_gap_max_ms`) |
| Fehler, der **im Kombi** entsteht | Das Radio **sieht** das nicht (es kennt nur, was es hineinschreibt) | nur ein Mensch |
| Bildrate zu niedrig, Ruckeln | iPhone: Karten-App zeichnet 15 statt 30 Bilder/s (siehe Abschnitt 4); Sender-Politik/Wärme; **Strom größer als der Kanal** (Bilder warten oder werden verworfen); **stehende Karte** (kein Fehler: das iPhone sendet dann kaum Bilder) | q2, q3, q5, q7 |
| Bild „hinkt hinterher" / nicht synchron | Warteschlange bis etwa 0,8 s (1536 Pakete); Vorlauf der Zeitstempel (`lead_ms`: 0 werksnah, 840 ms bei der Zusatz-Datei) und Takt (26 oder 34 Pakete je 13 ms) | q3, q7, `clock_resyncs`; **Probefahrt mit beiden Dateien** |
| Karte springt zur Werkskarte zurück | 2 s ohne Bild (`stop_no_frames_2s`), 5 s ohne Schlüsselbild nach einem Verlust (`stop_no_key_frame`), Telefon beendet das Bild (`stop_phone_stopped`) | q5, q6, `stop_*` |

## 2. Was seit beta.17 eingebaut ist (nur am Rechner geprüft)

1. **Verluste bemerken.** Der gemeinsame Speicher (Zwischenablage für das jeweils neueste Bild; „Slot", Version 2) zählt je Bild die Folgenummer um 2 weiter. Springt sie beim Lesen um mehr als 2, sind Bilder überschrieben worden, bevor der Videoteil sie las: das wird gezählt (`slot_loss_events`, `slot_publishes_lost`) und löst die Wiederherstellung aus. Das Urteil „Lesen fehlgeschlagen" wird nur noch gefällt, wenn die Folgenummer **stillsteht** (vorher konnte ein gleichzeitiges Schreiben einen falschen Abbruch auslösen).
2. **Kein Zwischenbild ohne Vorbild.** Nach einem Verlust wird das nächste Zwischenbild **nicht weitergegeben**; das Kombi behält das letzte gute Bild, bis ein neues Schlüsselbild kommt.
3. **Neues Schlüsselbild anfordern – der Rückweg.** Der Videoteil im `NavigationServer` schreibt den Grund (1 Sprung im Speicher, 2 Überlauf der Warteschlange, 4 Warten auf das Schlüsselbild, 8 Abbruch ohne Schlüsselbild) in den gemeinsamen Speicher zurück; der CarPlay-Teil liest ihn und sendet `forceKeyFrame` an das iPhone (dieselbe Steuerung wie `showUI`). **Regel:** eine Episode je Verlust; der erste Befehl sofort, Wiederholungen nach 1, 2, 4, 8 s (Obergrenze 8 s), höchstens 12 Versuche, mindestens 500 ms zwischen zwei Episoden; die Episode endet, sobald ein neues Schlüsselbild veröffentlicht wurde. Kommt es nach 5 s nicht, gibt das Radio die Karte an die Werksanzeige zurück (`stop_no_key_frame`), statt ein kaputtes Bild zu halten.
4. **Warteschlange.** Bei Überlauf wird nur Wartendes verworfen; die gerade gesendete Bildeinheit bleibt **vollständig** (kein abgeschnittenes PES-Paket, Zähler lückenlos, Zeitstempel zurückgesetzt), das Schlüsselbild wird neu eingereiht, wenn es hineinpasst, sonst wird ein neues angefordert.
5. **Konfiguration.** Leere und unveränderte Videokonfigurationen zählen nicht mehr als Wechsel; ein Bild über 244 KB (Größe des gemeinsamen Speichers: 250 000 Byte) wird nicht abgeschnitten, sondern verworfen und ein neues Schlüsselbild angefordert.
6. **Zwei Fehler behoben, die die Messung verfälscht hätten:** das Lesen der Bildart (Exp-Golomb) lieferte nur den Suffix statt `2^k−1+Suffix` (I/P/B wären vertauscht gezählt worden); eine Vergleichsfunktion der C-Bibliothek, die im CarPlay-Programm nicht vorhanden ist, wurde durch eine eigene Schleife ersetzt (sonst hätte die Prüfung `verify.sh` das Teil abgelehnt).
7. **Messen.** Zähler für die Form des Stroms (Bilder und Kilobyte je Sekunde, Lücken zwischen Bildern, Abstand der Schlüsselbilder), für P/B/I, größtes Bild, die Wiederherstellung und die Warteschlange (Liste in [`DIAGNOSE.md`](DIAGNOSE.md)); dazu die **SPS/PPS** des iPhone-Stroms im Ereignisprotokoll, die `tools/h264probe.cjs` liest (Profil, Level, Größe, Referenzbilder, CAVLC/CABAC, B-Bilder, angekündigte Bildrate).

**Geprüft am Rechner:** 10 Modultests des Videoweges (darunter ein Stresstest mit gleichzeitigem Schreiben und Lesen), 71 Prüfungen des Videoteils mit künstlichem Strom (einschließlich eines Prüfers für den erzeugten Transportstrom: Zählerfolge, PES-Längen), 68 der Steuerung (Wiederherstellung), ARM-Bau und `verify.sh`. **Nicht geprüft:** alles im Radio und im Auto.

## 3. Individualitäten – was bei wem anders sein kann

| Individualität | Warum sie zählt | Was belegt ist | Was offen ist / wie es gemessen wird |
|---|---|---|---|
| **Strom des iPhones** (Profil, Level, Größe, CABAC, B-Bilder) | Der Werksstrom ist **Baseline 3.1, 800×480, 1 Referenzbild, CAVLC, ohne B-Bilder, ohne Zeitangabe in der SPS** (aus dem Mitschnitt des Testers, beta.15, am Rechner gelesen). Wir reichen den Strom des iPhones **unverändert** durch (Pass-through) | der Werksstrom (siehe links) | was das iPhone sendet: **offen** bis zum ersten Lauf mit beta.17 → q1, q9, q10 |
| **Decoder im Kombi** | Welche Profile/Größen das Kombi annimmt, ist **nicht dokumentiert**; die Werkskarte ist immer Baseline 3.1 | – | nur durch Probefahrt: Foto/Video des Kombis (Schritt „Das Kombi zeigt die Karte") |
| **Bildrate des iPhones** | Wir bieten dem Telefon als Obergrenze `maxFPS 25` an (bis beta.17: 30; ob 25 ruhiger läuft, ist ungeprüft). Unter der Obergrenze entscheidet das iPhone selbst (Abschnitt 4) | die Beschreibung, die wir anbieten | tatsächliche Rate: q2 |
| **Datenmenge gegen Kanal** | Der Kanal zum Kombi ist mit 26 Paketen je 13 ms ≈ **2,8 Mbit/s Nutzdaten** (werksnah, 345,6 KB/s) bzw. 34 Paketen je 13 ms ≈ **3,7 Mbit/s** (Zusatz-Datei, 456,1 KB/s) fest; das Werk selbst sendet im Mittel ≈ 3 Mbit/s | die Kapazität (Rechnung aus den Paketzahlen) | Bitrate des iPhones: q3; Überlauf: q7 |
| **Verlust zwischen den Teilen** | siehe Abschnitt 1 | Erkennung und Wiederherstellung sind eingebaut und am Rechner geprüft | wie oft es im Radio passiert: q6 |
| **Antwort des iPhones auf `forceKeyFrame`** | Das Telefon (oder ein Funk-Adapter dazwischen) kann den Befehl **ignorieren**; dann kommt kein neues Schlüsselbild | `showUI` und `forceKeyFrame` nutzen denselben Weg; ob das iPhone `forceKeyFrame` annimmt, ist **nicht gemessen** | q6 (`recover_*`, `keyframe_*`) |
| **Stehende Karte** | Steht die Karte still, sendet das iPhone möglicherweise länger als 2 s kein Bild; der Videoteil gibt die Karte dann an die Werksanzeige zurück (`STALE_MS 2000`), und beim nächsten Bild übernimmt er sie wieder → mögliches **Hin und Her** | **offen** (reine Konstruktionsfrage, nicht gemessen) | `au_gaps_over_1000ms`, `stop_no_frames_2s`, `window_au_min` (Sekunden ohne Bild) |
| **Lange Fahrt** | Wärme am iPhone (nach der Analyse der iOS-Binärdateien durch Luka: Bildratengrenze 15 bzw. 5 bei höheren Wärmestufen, **nicht** an einem echten iPhone nachgemessen), Warteschlange, Speicher | – | Messdauer q11 (unter 10 min Strom: „sagt nichts"); **mindestens 30 min** fahren |
| **Takt und Zeitstempel** | 26 oder 34 Pakete je 13 ms, Vorlauf 0 oder 840 ms, PAT/PMT nur im ersten Block oder alle 3 Blöcke: das Kombi nimmt vielleicht nur eines davon sauber an | PIDs und Tabellen: **byteweise gleich** zu denen des verwandten Projekts (am Rechner nachgerechnet) | welcher Takt im Kombi besser aussieht: **nur Probefahrt**, siehe [`VIDEOPROFIL.md`](VIDEOPROFIL.md) |
| **Anderes iPhone / andere iOS-Version** | Sender-Politik und Karten-App ändern sich mit iOS (die Analyse von Luka betrifft iOS 26.6 und 27.0 als Binärdateien) | – | Bericht des Testers: iPhone-Modell, iOS-Version, Kabel oder Adapter (Vorlage in der Anleitung) |
| **Andere Radios, Kombis, Firmware** | Dieses Projekt gilt für das Radio `MST2_EU_VW_P0879D` (MU 0879) und das AID `5NA 920 791 B`; das Kombi des Testers ist ein 12,3″-Kombi | – | Einzelfall; Ergebnisse gelten nicht automatisch für andere |
| **Wechsel der Größe/Drehung im Lauf** | jede neue Konfiguration beginnt mit einem neuen Schlüsselbild (Bild stockt kurz) | Behandlung eingebaut | q10 |

## 4. Bildrate: was das iPhone entscheidet – und der Hebel, den wir **nicht** eingebaut haben

Quelle: die öffentliche Dokumentation eines **anderen** Projekts ([`luka-dev/mib2q-carplay-rgi`](https://github.com/luka-dev/mib2q-carplay-rgi), GPL-3.0, Ordner `docs/altscreen-and-video/`, für Audi MHI2Q mit Qualcomm-Prozessor, iOS 26.6/27.0; wir haben **nichts** übernommen, nur Fakten gelesen, siehe [`QUELLEN.md`](../QUELLEN.md)). Vieles davon ist an einem **Labor-Telefon (vphone)** gemessen, nicht an einem echten iPhone, und nicht an unserem Radio:

- Das iPhone wählt die Rate in einer **Leiter nach der geschätzten Bandbreite** (unter 0,5 Mbit/s 10 Bilder/s, unter 1 Mbit/s 20, unter 4 Mbit/s 30, sonst 60) und begrenzt sie auf das angebotene `maxFPS`. Bei einer **USB-Verbindung** mit CarPlay nimmt es die Obergrenze **direkt**. Die Leiter wählt standardmäßig nie 10 oder 20, weil die Untergrenze 1 Mbit/s beträgt.
- Ohne weitere Angaben zeichnet die Karten-App die zweite Anzeige im Labor mit **15 Bildern/s** (gemessen: 16–21 Bilder/s am Ausgang). Mit der Fahrzeug-Kennung **PPID** (Teil der iAP2-Identifikation, Parameter 34) wählt das Telefon aus seinem Fahrzeugprofil-Katalog das Profil **`mapsRefreshRate=30`**: im Labor **29,7 Bilder/s** am Ausgang (`PPID_PROFILE_COMPARISON.md`, `ALTSCREEN_FRAME_RATE.md` im Projekt von Luka). Die Wirkung hängt von der auf dem Telefon installierten Profil-Version ab und kehrt bei einer Verbindung ohne PPID zurück.
- **Unser Radio schickt – nach dem iAP2-Protokoll des Radios aus dem beta.16-Lauf des Testers (`shm_iap2.log`, die Meldung `IdentificationInformation`) – keine PPID:** gesendet werden Name, Modell, Hersteller, Seriennummer, Firmware, Hardware-Version, die Nachrichtenlisten, Stromquelle, die externen Zubehör-Protokolle, Sprachen, die Transportkomponenten (USB-Host mit CarPlay, Bluetooth) und die Positionskomponente, also die Parameter 0–10, 12, 13, 16, 17, 22 und 30, **kein Parameter 34**. Ob die Karten-App bei **diesem** Telefon deshalb mit 15 Bildern/s zeichnet, ist **nicht gemessen**: q2 zeigt es mit dem nächsten Lauf (das Telefon kündigt in der SPS meist **keine** Bildrate an; die Zahl in q2 ist die tatsächlich eingetroffene).
- Das Telefon hat eine **ausgehende Warteschlange von 67 ms** Bilddauer: stockt das Auslesen des Sockets kurz, verwirft es Bilder, auch bei reichlich Bandbreite. Unser Empfangsfaden schreibt nur in den gemeinsamen Speicher (ein Bild, immer das neueste, ohne auf den Videoteil zu warten) und kann daher **nicht** durch den Videoteil aufgehalten werden; ob andere Verzögerungen im CarPlay-Programm des Radios dazukommen, ist **nicht gemessen**.

**Hebel (nicht eingebaut, nur dokumentiert):**

| Hebel | Wirkung (laut Quelle) | Warum nicht eingebaut |
|---|---|---|
| **PPID** an die Identifikation anhängen (`mapsRefreshRate=30`) | Karten-App zeichnet 30 statt 15 Bilder/s (Labor) | Die Kennung wählt ein **Fahrzeugprofil mit weiteren Einstellungen** je nach installierter Profil-Version; ob ein Wert, der in einer Version nur die Bildrate ändert, in einer anderen mehr bewirkt, wissen wir nicht. Entscheidung des Auftraggebers; erst nach q2 sinnvoll |
| **Regelmäßiges Schlüsselbild** anfordern (z. B. alle 2 s, wie bei tetesh) | begrenzt, wie lange ein Fehler stehen bleibt | kostet Kanal (ein Schlüsselbild ist groß); Funk-Adapter ignorieren den Befehl vielleicht; erst nach q4/q6 |
| **Umcodieren** im Radio (Plan B, Abschnitt 5) | feste Größe, Profil, Rate, Schlüsselbildabstand, Bitrate | großer Aufwand, Zugriff auf Decoder/Encoder des Radios nötig, mehr Verzögerung; erst wenn q1/q3/q7 zeigen, dass der Durchreich-Weg nicht reicht |
| **Telemetrie des Telefons lesen** (Opcode 5 im Strom 111: eingereichte Bilder, verworfene Bilder) | zeigt, ob das iPhone selbst Bilder verwirft | nur dokumentiert (Luka); Aufwand gegen Nutzen nach dem ersten Lauf |
| **Letztes Bild wiederholen** bei stehender Karte | verhindert das Hin und Her (Abschnitt 3) | erst klären, ob es überhaupt auftritt (`au_gaps_over_1000ms`) |

## 5. tetesh: wie läuft das dort mit FPS und Video?

Projekt [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) (Dokumentation `docs/en`): **Android Auto** (nicht CarPlay) im Kombi `5NA 920 790 D` an einem Radio **ohne** Werksnavigation, im Auto erprobt. **Nach der Dokumentation des Projekts** (von uns nicht nachgeprüft):

- Das Projekt **decodiert** das Bild des Android-Telefons und **codiert es neu** mit dem Hardware-Encoder des Radios: **Baseline, Level 3.1, 25 Bilder/s, Zielrate etwa 5 Mbit/s, ein Schlüsselbild alle 50 Bilder (≈ 2 s)**.
- Gesendet wird **ein Bild je 40-ms-Takt** (25 Bilder/s), gewählt nach dem vollständigen Decodieren; die Zeitstempel liegen **840 ms vor der Sendeuhr** (Budget 13 ms je Block + 40 ms Decodierung + 200 ms Stau = 812 ms, aufgerundet auf das 40-ms-Raster). Blöcke zu **34 Paketen alle 13 ms**, ein Taktpaket am Blockanfang, PAT/PMT in jedem Bild.
- Damit hat das Projekt **volle Kontrolle**: feste Größe, Profil, Rate, Schlüsselbild-Abstand – ein Fehler im Bild steht höchstens ≈ 2 s. Der Preis: Umcodieren kostet Rechenzeit und Verzögerung und braucht Zugriff auf Decoder und Encoder des Radios.

**Was wir davon haben und was nicht:** Wir **reichen den Strom des iPhones durch** (kein Umcodieren): wenig Last, kein Zusatzzugriff, die Werksnavigation bleibt – aber **keine Kontrolle** über das, was das iPhone sendet. Von tetesh stammt nur die **Zusatz-Datei** `OPTIONAL_ALT_TS_CONF` (34 Pakete je 13 ms, Vorlauf 840 ms, PAT/PMT alle 3 Blöcke) als **zweiter Versuch** für die Pacing-Zahlen; PIDs und Tabellen sind **byteweise gleich** zu denen des Projekts (am Rechner nachgerechnet). Dessen Gegenmittel gegen Fehler (regelmäßiges Schlüsselbild) ersetzen wir durch **Verlust erkennen → Bild halten → Schlüsselbild anfordern**, was ein Fehler **im Kombi** nicht abdeckt. **Lizenz:** das Projekt steht unter einer gemischten Lizenz mit nicht kommerziellen Bedingungen, unseres unter MIT: **kein Code, kein Text übernommen** ([`QUELLEN.md`](../QUELLEN.md)). Dessen Ergebnis gilt für ein **anderes Kombi** und Android Auto; es gilt **nicht automatisch** für das AID `5NA 920 791 B`.

## 6. Plan B: Umcodieren (nur wenn die Messung es verlangt)

Nur wenn der nächste Lauf zeigt, dass (a) das Kombi den Strom des iPhones nicht sauber zeigt (q1 weicht ab **und** Fotos zeigen Fehler), oder (b) der Kanal den Strom nicht trägt (q3 über 100 %, q7 Überläufe, auch mit der Zusatz-Datei). Dann wäre die Richtung: Strom im Radio decodieren und mit **fester** Größe, Baseline 3.1, 25 Bildern/s, Bitrate unter der Kapazität und Schlüsselbild alle ≈ 2 s neu codieren (so macht es tetesh). **Nicht begonnen**; hängt davon ab, ob die Hardware-Decoder/Encoder des Radios aus unserem Teil erreichbar sind (offen).

## 7. Was der nächste Lauf des Testers klärt

| Frage | Antwort in | Danach |
|---|---|---|
| Kommt überhaupt ein Strom im Kombi an? | Ketten-Abschnitt „Kartenbild" (b13–b18) und das Foto | Wenn nein: erst das (Haken, Schema, `isoTX`), nicht die Bildqualität |
| Was sendet das iPhone (Profil/Größe/Bildrate)? | q1, q2, q9 | Bei Abweichung vom Werk und Fehlern im Foto: Plan B in Betracht ziehen |
| Passt der Strom in den Kanal? | q3, q7 | Bei Überlauf: Zusatz-Datei (34/13) probieren, danach Plan B |
| Gehen Bilder verloren? Hilft die Wiederherstellung? | q6 | Bei „aufgegeben": das Telefon (oder der Adapter) ignoriert `forceKeyFrame` → Plan B oder regelmäßiges Schlüsselbild |
| Wie weit sind Schlüsselbilder auseinander? | q4 | Über 10 s: Hebel „regelmäßiges Schlüsselbild" |
| Stört die stehende Karte? | q5, `stop_no_frames_2s` | Hebel „letztes Bild wiederholen" |
| Hält es eine längere Fahrt? | q11 (mindestens 30 min Strom) | – |
| Sieht das Bild im Kombi sauber aus? | **nur ein Mensch:** Foto/Video, Beschreibung („Blöcke", „Streifen", „Einfrieren", „grün") | – |

## 8. Grenzen (ehrlich)

- Die Zähler zeigen, was **im Radio** gezählt wurde; PASS heißt „nichts gefunden", **nicht** „das Kombi zeigt ein fehlerfreies Bild".
- Alles in diesem Dokument über das Verhalten des **iPhones** (Bildrate, Leiter, Wärme, Warteschlange, `mapsRefreshRate`) stammt aus der **Analyse eines anderen Projekts** (Binärdateien, Labor-Telefon); an einem echten iPhone und an **unserem** Radio ist es **nicht gemessen**.
- Die Wiederherstellung ist **am Rechner** geprüft (künstliche Verluste, Stresstest, Gegenstelle als Prüfstück); dass das iPhone `forceKeyFrame` annimmt und mit einem Schlüsselbild antwortet, ist **offen**.
- Die Lesbarkeit der SPS/PPS-Prüfung ist an echten x264-Strömen gegen `ffprobe` geprüft; **welches Profil das Kombi akzeptiert**, ist unbekannt.
- **100 %** lässt sich nicht zusichern. Mit beta.17 lässt sich jeder Fehler **erkennen, zählen und (soweit er bei uns entsteht) beheben**; was bleibt, wird gemessen und danach entschieden.
