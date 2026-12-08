# Diagnose: Stufenzähler und `tools/diagnose.cjs` (ab beta.15)

**Deutsch zuerst – English version below: [English](#english).**

> **Kurz:** Bisher konnte ein Test im Auto nur „geht nicht" lauten. Ab beta.15 zählt jeder Teil, **wie weit die Kette gekommen ist** (Telefon → CarPlay → Schlüssel → Bildstrom → Bilder → gemeinsamer Speicher →
> Videoteil → `isoTX` → Blöcke → Kombi), und schreibt die Zähler in kleine Textdateien. Der Dauer-Logger der SD-Karte kopiert sie ohnehin mit; das Werkzeug `tools/diagnose.cjs` liest die zurückgebrachten Ordner
> am Rechner und nennt **den ersten Schritt, der nicht geklappt hat**. Geprüft nur am Rechner; ob die Dateien im Radio entstehen, ist **nicht geprüft**.

## Was geschrieben wird

| Datei im Radio (`/dev/shmem/…`) | Kopie im Lauf-Ordner | Schreibt | Inhalt |
|---|---|---|---|
| `mst2-eu-stage-airplay.txt` | `hook_mst2-eu-stage-airplay.txt` | CarPlay-Teil | `/info` und `SETUP` gesehen, Sitzungsschlüssel, Empfänger gestartet, Telefon verbunden, gelesene Bytes, Pakete, Konfiguration, Bilder, Schlüsselbilder, Fehlercodes; **ab beta.16:** `hook_attempts`, `hook_resolve_via` (Weg der Suche: 0 global, 1 Hauptprogramm, 2 benannte Bibliothek), `hook_resolve_code/index/delta/word0/word1`, `hook_cf_missing` = Grund, warum der Haken nicht eingebaut wurde (Code 1 erstes Symbol nicht gefunden, 2 anderes Symbol fehlt, 3 andere Adresse, 4 Befehlswörter anders, 5 Schlüsselfunktion fehlt oder liegt woanders, 6 CoreFoundation-Symbol fehlt, Nummer in `hook_cf_missing`); **ab beta.17 (zwei Wege je Haken):** `hook_got_mask` / `hook_patch_mask` (Bit 0 `/info`, 1 `SETUP`, 2 `TearDown`, 3 `PlatformControl`, Bit 3 nur über die GOT), `hook_calls_via_got` / `hook_calls_via_patch` (wie oft der Haken tatsächlich aufgerufen wurde), `hook_slots_changed` (ein anderer hat einen GOT-Eintrag überschrieben, wir haben ihn zurückgeschrieben), `hook_got_step_<haken>` (0 eingebaut, 1–3 Befehlswort des Sprungstücks anders, 4 Sprungstück führt zu anderem Eintrag, 5 Eintrag enthält Unerwartetes, **6 Schreibrecht auf die Seite verweigert (`hook_got_errno_<haken>`)**, 7 Wort hielt nicht), `hook_got_kind_<haken>` (1 Eintrag noch ungebunden, 2 an das Werk gebunden, 3 schon unser, 4 anderswo in der Bibliothek), `hook_patch_step_<haken>` (0 eingebaut, 1 Funktionsanfang anders, 3 keine Seite für den Sprung, 4 Sprungseite nicht ausführbar zu bekommen, **5 Schreibrecht auf die Codeseite verweigert und kein Ersatz möglich**, 6 gepatcht, aber Seite nicht wieder ausführbar, 8 Literalprüfung) mit `hook_patch_errno_*`, `hook_patch_flags_*` (1 Seite durch private Kopie ersetzt, 2 Befehls-Cache-Aufruf schlug fehl, 4 Sprungseite musste RWX sein), `hook_patch_syncerr_*`; `send_command_ready`; **Schema:** `schema_now`, `schema_sticky` (1 A, 2 B, 3 C; das Schema, nach dem das Telefon den Strom 111 verlangt hat), `schema_cursor`, `schema_file` (RAM-Datei hat Vorrang), `info_schema_a/b/c` (wie oft angeboten), `alt_stream_schema_a/b/c` (nach welchem Schema das Telefon den Strom 111 in `SETUP` verlangte); **`TearDown`:** `teardown_whole_session`, `teardown_with_stream_111`, `teardown_only_stream_111`, `teardown_stream_111_stripped`; **`PlatformControl`:** `platform_control_calls`, `platform_suggest_ui` (das Telefon will die Oberfläche), `platform_suggest_ui_made_ok` (von uns mit Erfolg beantwortet), `platform_suggest_ui_stock_status`; **Karten-Anforderung:** `control_started` / `control_start_failed`, `showui_sent` / `showui_refused` / `showui_completed_ok` / `showui_completed_failed` / `showui_last_status`, `keyframe_sent` / `keyframe_refused` / `keyframe_completed_ok` / `keyframe_completed_failed` / `keyframe_last_status`; **Bildqualität, ab beta.17:** `slices_p` / `slices_b` / `slices_i` / `slices_sp_si` / `slices_unreadable` (Art der Bilder), `largest_frame_seen_bytes`, `oversize_frames_dropped` (Bild größer als der gemeinsame Speicher: verworfen, neues Schlüsselbild angefordert), `video_configs_empty` / `video_configs_repeated` (leere und unveränderte Konfigurationen werden nicht mehr als Wechsel gezählt), `last_refused_packet_opcode` / `last_refused_packet_bytes`; **der Rückweg nach einem Verlust:** `key_requests_from_gate`, `key_request_reasons_from_gate`, `loss_episodes_this_side`, `recover_episodes`, `recover_requests_sent` / `recover_requests_refused`, `recover_completed_ok` / `recover_completed_failed` / `recover_last_status`, `recover_resolved_by_key_frame`, `recover_given_up`, `recover_open_now`, `recover_wait_last_ms` / `recover_wait_max_ms`; im Ereignisprotokoll steht die Zeile `video config (avcC …)` mit den ersten höchstens 96 Byte der Konfiguration (Profil, Level, SPS, PPS) als Hex |
| `mst2-eu-stage-gate.txt` | `hook_mst2-eu-stage-gate.txt` | Videoteil im `NavigationServer` | `isoTX` geöffnet, Bilder gelesen, Sitzungen, geschriebene Blöcke, Leer- und Videopakete, Warteschlange, Überläufe, Schreibfehler, Karten-Hoheit, **Grund jedes Abbruchs**; **ab beta.17:** `stop_no_key_frame` (Karte nach 5 s ohne Schlüsselbild zurückgegeben), `slot_has_way_back`, `slot_loss_events` / `slot_publishes_lost` (Verluste zwischen CarPlay-Teil und Videoteil: Lücke in der Folgenummer), `key_requests_raised`, `key_request_reasons` (Bitmaske: 1 Verlust im Speicher, 2 Überlauf der Warteschlange, 4 Warten auf das Schlüsselbild, 8 Abbruch ohne Schlüsselbild), `key_request_no_channel` (Anforderung ohne Rückweg), `key_request_open_now`, `key_wait_max_ms`, `overflow_key_fitted`, `queue_over_half`, `au_gap_max_ms` / `au_gaps_over_100ms` / `…_250ms` / `…_1000ms` (Lücken zwischen zwei Bildern), `idr_count_gaps` / `idr_gap_min_ms` / `idr_gap_max_ms` / `idr_gap_last_ms` (Abstand der Schlüsselbilder), `bytes_in_kb`, `windows_1s` / `window_au_sum` / `window_au_min` / `window_au_max` / `window_kb_sum` / `window_kb_max` (Form des Stroms in Fenstern zu 1 s: Bilder und Kilobyte je Sekunde); die Taktzahlen des Stroms (`map stream: packets per block`, `block interval ms`, `lead ms`) stehen im Ereignisprotokoll |
| `mst2-eu-stage-rgi.txt` | `hook_mst2-eu-stage-rgi.txt` | RGI-Teil (Zielführung) | iAP2-Protokoll geöffnet, Bytes, angewendete und abgelehnte Zielführungsmeldungen |
| `mst2-eu-stage-hmi.txt` | `hook_mst2-eu-stage-hmi.txt` | HMI-Bündel (Java) | gelesene Zustände, veröffentlicht/Fehler, Kopf des gemeinsamen Speichers, Befehle „Werkskarte aus/an" |
| `mst2-eu-stage-events.log` | `hook_mst2-eu-stage-events.log` | alle Teile | Ereignisse in der **Reihenfolge**, in der sie eintraten (höchstens 7000 Byte; die frühen, wichtigen bleiben erhalten) |

Die Zähler-Dateien werden als Ganzes neu geschrieben (Kopfzeile `# mst2-eu stage v1 <teil> t=<ms>`, danach `name=wert`). Zeiten `t=` der nativen Teile sind Millisekunden der Uhr des Radios (nur Unterschiede zählen);
die Java-Zeilen zählen ab dem Start des Bündels, **die Reihenfolge der Zeilen in der Ereignisdatei ist die gemeinsame Zeitleiste**. Gibt es keine lesbare Uhr, steht `t=0`.

**Datenschutz:** Es werden nur **Zahlen und feste Wörter** geschrieben, plus die Codec-Konfiguration des Bildstroms (Profil, Level, SPS/PPS-Bytes, die Bildgröße) und die ersten Bytes der eigenen PAT/PMT. Keine Bilddaten, keine Positionen, keine Namen, keine Straßen.

## Das Werkzeug

```
node tools/diagnose.cjs <ordner> [<ordner> ...] [--lang de|en|both] [--json] [--write-conf <datei>] [--tables] [--variant w|tetesh]
```

`<ordner>` ist ein Lauf-Ordner (`sd_lauf<N>_<Kennung>`) oder ein Ordner, der solche Ordner enthält (zum Beispiel `mst2d-carplay-aid` von der Karte). Mehrere Läufe desselben Ordners werden nach Nummer geordnet:
**folgt auf einen Lauf ein weiterer, hat sich das Radio neu gestartet** (Schritt „Das Radio blieb mit unserem Strom stabil"). Gelesen wird nur; nichts wird verändert. Benötigt Node.js ab Version 22.

Je Lauf gibt es vier Tabellen mit **PASS** (belegt), **FAIL** (belegt, dass es nicht klappte), **UNKNOWN** (keine Daten) und **SKIP** (nicht erreicht, weil ein früherer Schritt scheiterte):

1. **Allgemein:** Lief das Radio (Logger-Zyklen, daraus die Dauer), Journal des Boot-Schleifen-Schutzes (`journal_boot.txt`), Selbstschutz der Teile (`hook_mst2-eu-rgi.log`), sind die beta.15-Zähler vorhanden.
2. **Zielführung (Text, Pfeile, Entfernung):** `mm-ipod` bietet die Komponente an → Startanfrage `0x5200` gesendet → iAP2-Protokoll gelesen → Meldung angewendet → HMI veröffentlicht.
3. **Kartenbild (CarPlay-Video):** CarPlay-Haken installiert → `/info` → unser Display angeboten → `SETUP` mit Zweitbild-Strom → Sitzungsschlüssel → Empfänger gestartet → iPhone verbunden → Daten gelesen → Pakete erkannt →
   Konfiguration → Bilder → Schlüsselbild im gemeinsamen Speicher → **Videoteil liest** → **`isoTX` offen** → Sitzung → Blöcke geschrieben → Karten-Hoheit → HMI blendet die Werkskarte aus → Strom stabil → Radio stabil → *Kombi zeigt die Karte*.
4. **Bildqualität (ab beta.17, Schritte q1–q11, unabhängig voneinander, keine Kette):** was das iPhone sendet und ob es sauber ankommt – siehe unten und [`BILDQUALITAET.md`](BILDQUALITAET.md).

Unter jedem Fehlschritt steht, was der Zähler sagt und was als Nächstes zu prüfen ist. **Der letzte Schritt ist immer UNKNOWN:** ob das Kombi die Karte zeigt, sieht nur ein Mensch (Foto, Bericht).

**Mit dem Mitschnitt des Werksstroms** (`hook_mst2-eu-factory-ts.log`, Test D, [`MITSCHNITT.md`](MITSCHNITT.md)) leitet das Werkzeug zusätzlich die Zahlen **dieses** Radios und Kombis ab (PIDs, Blockgröße, Blocktakt, Vorlauf der Zeitstempel, DTS, PAT-Wiederholung)
und schreibt mit `--write-conf` eine fertige `mst2-eu-ts.conf` ([`VIDEOPROFIL.md`](VIDEOPROFIL.md)).

## Bildqualität (ab beta.17): Schritte q1–q11

Jeder Schritt ist **PASS** (nichts gefunden), **FAIL** (belegt) oder **UNKNOWN** (keine Daten, oder nur ein Mensch kann es beurteilen). Ein Lauf aus beta.15/16 oder ohne Bildstrom ergibt nur UNKNOWN mit dem Grund; **nichts wird erfunden**.

| Schritt | Was er prüft | Woher die Zahlen | FAIL wenn … |
|---|---|---|---|
| q1 | **Strom des iPhones** gegen den Werksstrom: Profil, Level, Größe, Referenzbilder, CAVLC/CABAC, B-Bilder, angekündigte Bildrate | die SPS/PPS im Ereignisprotokoll (`video config (avcC …)`), gelesen von `tools/h264probe.cjs`; Werksstrom aus dem Mitschnitt (sonst Baseline 3.1, 800×480, aus dem Mitschnitt vom 2026-12-07) | nie: Abweichung = UNKNOWN (ob das Kombi es zeigt, sieht nur ein Mensch) |
| q2 | **Bildrate** am Eingang des Radios | Fenster zu 1 s (`windows_1s`, `window_au_*`) | nie (wenig Bilder bei stehender Karte ist kein Fehler) |
| q3 | **Datenmenge gegen Kanal:** Auslastung des Stroms zum Kombi | `window_kb_*` gegen Pakete je Block und Blocktakt aus dem Ereignisprotokoll | Mittel über 100 % der Kapazität (über 80 %: UNKNOWN „knapp") |
| q4 | **Abstand der Schlüsselbilder** (so lange kann ein Fehler stehen bleiben) | `idr_gap_*` | nie (über 10 s: UNKNOWN mit Hinweis) |
| q5 | **Lücken** zwischen Bildern | `au_gaps_*`, `stop_no_frames_2s`, Sekunden ohne Bild | nie (Lücken gehören zur stehenden Karte, siehe Grenzen) |
| q6 | **Verluste bemerkt und behoben** | `slot_loss_events`, `key_requests_raised`, `recover_*`, `stop_no_key_frame` | Anforderung ohne Rückweg; Telefon lieferte nach Anforderung kein Schlüsselbild (aufgegeben, oder Karte nach 5 s zurückgegeben) |
| q7 | **Warteschlange:** Überlauf, abgeschnittenes Bild | `queue_overflows`, `queue_max`, `overflow_key_fitted` | jeder Überlauf |
| q8 | **Zu große Bilder, abgewiesene Daten** | `oversize_frames_dropped`, `frame_errors`, `feed_errors` | jedes verworfene Bild, jeder Fehler |
| q9 | **Bildtypen** P / B / I | `slices_*` | nie (B-Bilder: UNKNOWN, der Werksstrom hat keine) |
| q10 | **Konfigurationswechsel** im Lauf | `video_configs`, `video_config_errors` | unlesbare Konfiguration |
| q11 | **Aussagekraft:** wie lange wurde gemessen | `windows_1s` (Sekunden Strom) | nie (unter 10 min: UNKNOWN „sagt nichts über eine längere Fahrt") |

**Wichtig:** PASS in diesem Abschnitt heißt „die Zähler im Radio fanden nichts". Es heißt **nicht**, dass das Kombi ein fehlerfreies Bild zeigt – das ist und bleibt Schritt „Das Kombi zeigt die Karte" (nur ein Mensch).

## So liest man das Ergebnis

- **Erster Fehlschritt in „Kartenbild" bei 1 (Haken):** die Zähler `hook_got_step_*` und `hook_patch_step_*` sagen **für jeden Haken und jeden Weg**, an welcher Stelle es scheiterte (Tabelle oben); steht bei beiden Wegen eines Hakens ein Fehler, ist dieser Haken nicht eingebaut. `/info` und `SETUP` sind zwingend (Maske Bit 0 und 1; fehlt eines, bleiben alle Haken aus), `TearDown` (Bit 2) räumt nur auf und `PlatformControl` (Bit 3, nur über die GOT) ist freiwillig. Der zweite Weg (Code-Patch) wird nur für einen Haken versucht, den der erste Weg (GOT) abgelehnt hat.
- **Erster Fehlschritt in „Kartenbild" bei 3–4 (Schema):** `info_schema_a/b/c` zeigt, welche Beschreibung das Telefon bekam, `alt_stream_schema_*`, nach welcher es den Strom 111 verlangte. Verlangt es ihn nach **keiner** (alle `alt_stream_schema_* = 0` trotz mehrerer Anschlüsse), liegt es nicht am Videoweg, sondern an der Beschreibung (oder am Telefon). Die Auswahl wechselt bei jedem Anschluss ohne Strom 111 von C über B nach A; **mindestens drei Anschlüsse hintereinander** durchprobieren (Kabel ab und wieder an).
- **Bei 7 (Karten-Anforderung):** `showui_sent` > 0 mit `showui_completed_ok` = 0 heißt, dass das Telefon die Anforderung nicht annahm (`showui_last_status`); `showui_refused` zählt die Fälle, in denen der Befehl nicht abgesetzt werden konnte (`send_command_ready=0`: Funktion nicht gefunden).
- **Erster Fehlschritt in „Kartenbild" bei 2–5:** CarPlay kommt nicht bis zum Zweitbild-Strom. Das ist die Seite des iPhones/CarPlay-Programms, **nicht** unser Videoweg.
- **Bei 6–12:** der Strom kommt an, wird aber nicht entschlüsselt, nicht erkannt oder hat kein Schlüsselbild (die Codes stehen dabei).
- **Bei „Videoteil liest" oder „`isoTX` offen":** die Bilder liegen im gemeinsamen Speicher, aber im `NavigationServer` fehlt das Gerät. Der Videoteil startet erst, wenn das Radio `isoTX` öffnet, **und das tut vermutlich nur die Werksnavigation, wenn sie ihre Karte im Kombi zeigt**. Das ist eine der Hauptfragen von beta.15.
- **Bei „Blöcke geschrieben" mit `write_failures`:** `isoTX` nimmt unsere Blöcke nicht an.
- **Bei „Das Radio blieb … stabil" (FAIL):** das Radio hat sich neu gestartet, nachdem unser Strom lief; `first_block_ms` und die Dauer des Laufs zeigen, wie lange danach.

## Grenzen (ehrlich)

- Die Zähler zeigen, was **im Radio** gezählt wurde. Dass etwas gezählt wurde, heißt nicht, dass das Kombi es anzeigt.
- **Nichts davon ist im Radio geprüft:** ob `/dev/shmem` beschreibbar ist, ob der Logger die Dateien rechtzeitig kopiert (alle 5 s, später 15 s: bei einem Neustart fehlt höchstens der letzte Zyklus), ob die Uhr lesbar ist.
- Die Zähler können Fehler verschleiern, wenn ein Teil gar nicht geladen wurde: dann **fehlt seine Datei**, und das Werkzeug zeigt UNKNOWN (oder FAIL, wenn andere Teile beweisen, dass sie fehlen müsste).
- **Bildqualität:** `tools/h264probe.cjs` liest, was der Strom über sich *sagt* (SPS/PPS); es wurde an echten libx264-Strömen gegen `ffprobe` geprüft (Profile, Level, Größe mit Beschnitt, interlaced, 4:2:2/4:4:4, 10 Bit, HRD, Skalierungsmatrix). Ob das **Kombi** einen Strom fehlerfrei zeigt, sagt das nicht. Bei **stehender Karte** schickt das iPhone möglicherweise länger als 2 s kein Bild: dann gibt das Radio die Karte zurück (offene Frage, die neuen Zähler `au_gaps_over_1000ms` und `stop_no_frames_2s` zeigen sie).
- Das Werkzeug wird am Rechner geprüft (`test/diagnose.test.cjs`, mit künstlichen Ordnern und künstlichem Mitschnitt, und der Parser der Einstellungsdatei in C); an dem echten Lauf des Testers (beta.16) wurde es gelesen (Befund dort: Haken nicht eingebaut, siehe `messungen/2026-12-08_VC_beta16/AUSWERTUNG.md`); die neuen beta.17-Zähler sind dort naturgemäß noch **nicht** vorhanden, ihre Auswertung ist nur am Rechner mit künstlichen Dateien geprüft.

---

<a id="english"></a>

# Diagnosis: stage counters and `tools/diagnose.cjs` (from beta.15)

> **In short:** until now a car test could only say "does not work". From beta.15 every part counts **how far the chain got** (phone → CarPlay → key → picture stream → frames → shared slot → video part →
> `isoTX` → blocks → cluster) and writes the counters into small text files. The permanent logger of the SD card copies them anyway; the tool `tools/diagnose.cjs` reads the returned folders on a computer and names
> **the first step that did not work**. Checked on a computer only; whether the files come into being inside the radio is **not checked**.

## What is written

| File in the radio (`/dev/shmem/…`) | Copy in the run folder | Written by | Content |
|---|---|---|---|
| `mst2-eu-stage-airplay.txt` | `hook_mst2-eu-stage-airplay.txt` | CarPlay part | `/info` and `SETUP` seen, session key, receiver started, phone connected, bytes read, packets, configuration, frames, key frames, error codes; **from beta.16:** `hook_attempts`, `hook_resolve_via` (way of the lookup: 0 global, 1 main program, 2 named library), `hook_resolve_code/index/delta/word0/word1`, `hook_cf_missing` = why the hook was not installed (code 1 first symbol not found, 2 other symbol missing, 3 other address, 4 instruction words differ, 5 key function missing or elsewhere, 6 CoreFoundation symbol missing, number in `hook_cf_missing`); **from beta.17 (two ways per hook):** `hook_got_mask` / `hook_patch_mask` (bit 0 `/info`, 1 `SETUP`, 2 `TearDown`, 3 `PlatformControl`, bit 3 through the GOT only), `hook_calls_via_got` / `hook_calls_via_patch` (how often the hook was really called), `hook_slots_changed` (someone else overwrote a GOT slot, we wrote it back), `hook_got_step_<hook>` (0 installed, 1–3 instruction word of the PLT stub differs, 4 the stub leads to another slot, 5 the slot holds something unexpected, **6 write permission on the page refused (`hook_got_errno_<hook>`)**, 7 the word did not stick), `hook_got_kind_<hook>` (1 slot still unresolved, 2 bound to the stock function, 3 already ours, 4 elsewhere in the library), `hook_patch_step_<hook>` (0 installed, 1 function start differs, 3 no page for the trampoline, 4 trampoline page could not be made executable, **5 write permission on the code page refused and no replacement possible**, 6 patched but the page is not executable again, 8 literal check) with `hook_patch_errno_*`, `hook_patch_flags_*` (1 page replaced by a private copy, 2 an instruction-cache call failed, 4 the trampoline page had to be RWX), `hook_patch_syncerr_*`; `send_command_ready`; **schema:** `schema_now`, `schema_sticky` (1 A, 2 B, 3 C; the schema after which the phone asked for stream 111), `schema_cursor`, `schema_file` (the RAM file wins), `info_schema_a/b/c` (how often offered), `alt_stream_schema_a/b/c` (after which schema the phone asked for stream 111 in `SETUP`); **`TearDown`:** `teardown_whole_session`, `teardown_with_stream_111`, `teardown_only_stream_111`, `teardown_stream_111_stripped`; **`PlatformControl`:** `platform_control_calls`, `platform_suggest_ui` (the phone wants the UI), `platform_suggest_ui_made_ok` (answered with success by us), `platform_suggest_ui_stock_status`; **map request:** `control_started` / `control_start_failed`, `showui_sent` / `showui_refused` / `showui_completed_ok` / `showui_completed_failed` / `showui_last_status`, `keyframe_sent` / `keyframe_refused` / `keyframe_completed_ok` / `keyframe_completed_failed` / `keyframe_last_status`; **picture quality, from beta.17:** `slices_p` / `slices_b` / `slices_i` / `slices_sp_si` / `slices_unreadable` (kind of pictures), `largest_frame_seen_bytes`, `oversize_frames_dropped` (picture bigger than the shared slot: dropped, new key frame requested), `video_configs_empty` / `video_configs_repeated` (empty and unchanged configurations are no longer counted as a change), `last_refused_packet_opcode` / `last_refused_packet_bytes`; **the way back after a loss:** `key_requests_from_gate`, `key_request_reasons_from_gate`, `loss_episodes_this_side`, `recover_episodes`, `recover_requests_sent` / `recover_requests_refused`, `recover_completed_ok` / `recover_completed_failed` / `recover_last_status`, `recover_resolved_by_key_frame`, `recover_given_up`, `recover_open_now`, `recover_wait_last_ms` / `recover_wait_max_ms`; the event log holds the line `video config (avcC …)` with the first 96 bytes at most of the configuration (profile, level, SPS, PPS) as hex |
| `mst2-eu-stage-gate.txt` | `hook_mst2-eu-stage-gate.txt` | video part in the `NavigationServer` | `isoTX` opened, frames read, sessions, blocks written, null and video packets, queue, overflows, write failures, map ownership, **the reason of every stop**; **from beta.17:** `stop_no_key_frame` (map handed back after 5 s without a key frame), `slot_has_way_back`, `slot_loss_events` / `slot_publishes_lost` (losses between the CarPlay part and the video part: a gap in the sequence number), `key_requests_raised`, `key_request_reasons` (bit mask: 1 loss in the slot, 2 queue overflow, 4 waiting for the key frame, 8 stop without a key frame), `key_request_no_channel` (request without a way back), `key_request_open_now`, `key_wait_max_ms`, `overflow_key_fitted`, `queue_over_half`, `au_gap_max_ms` / `au_gaps_over_100ms` / `…_250ms` / `…_1000ms` (gaps between two pictures), `idr_count_gaps` / `idr_gap_min_ms` / `idr_gap_max_ms` / `idr_gap_last_ms` (distance between key frames), `bytes_in_kb`, `windows_1s` / `window_au_sum` / `window_au_min` / `window_au_max` / `window_kb_sum` / `window_kb_max` (shape of the stream in windows of 1 s: pictures and kilobytes per second); the pacing numbers of the stream (`map stream: packets per block`, `block interval ms`, `lead ms`) are in the event log |
| `mst2-eu-stage-rgi.txt` | `hook_mst2-eu-stage-rgi.txt` | RGI part (route guidance) | iAP2 log opened, bytes, applied and rejected guidance messages |
| `mst2-eu-stage-hmi.txt` | `hook_mst2-eu-stage-hmi.txt` | HMI bundle (Java) | states read, published/errors, header of the shared slot, commands "factory map off/on" |
| `mst2-eu-stage-events.log` | `hook_mst2-eu-stage-events.log` | all parts | events in the **order** they happened (at most 7000 bytes; the early, important ones are kept) |

Counter files are rewritten as a whole (head line `# mst2-eu stage v1 <part> t=<ms>`, then `name=value`). `t=` of the native parts is milliseconds of the radio clock (only differences count); Java lines count from the start of the bundle;
**the order of the lines in the event file is the common timeline**. Without a readable clock `t=0` is written.

**Privacy:** only **numbers and fixed words** are written, plus the codec configuration of the picture stream (profile, level, SPS/PPS bytes, the picture size) and the first bytes of our own PAT/PMT. No picture data, no positions, no names, no streets.

## The tool

```
node tools/diagnose.cjs <folder> [<folder> ...] [--lang de|en|both] [--json] [--write-conf <file>] [--tables] [--variant w|tetesh]
```

`<folder>` is a run folder (`sd_lauf<N>_<id>`) or a folder that contains such folders (for example `mst2d-carplay-aid` from the card). Several runs of the same folder are ordered by number:
**if a run is followed by another one, the radio restarted** (step "The radio stayed up with our stream"). It only reads; nothing is changed. Needs Node.js 22 or newer.

Per run there are four tables with **PASS** (proven), **FAIL** (proven not to have worked), **UNKNOWN** (no data) and **SKIP** (not reached because an earlier step failed):

1. **General:** did the radio run (logger cycles, hence the duration), journal of the boot-loop protection (`journal_boot.txt`), self-protection of the parts (`hook_mst2-eu-rgi.log`), are the beta.15 counters present.
2. **Route guidance (text, arrows, distance):** `mm-ipod` offers the component → start request `0x5200` sent → iAP2 log read → message applied → HMI published.
3. **Map picture (CarPlay video):** CarPlay hooks installed → `/info` → our display offered → `SETUP` with a second-display stream → session key → receiver started → iPhone connected → data read → packets recognised →
   configuration → frames → key frame in the shared slot → **video part reads** → **`isoTX` open** → session → blocks written → map ownership → HMI hides the factory map → stream stable → radio stable → *the cluster shows the map*.
4. **Picture quality (from beta.17, steps q1–q11, independent of each other, no chain):** what the iPhone sends and whether it arrives cleanly – see below and [`BILDQUALITAET.md`](BILDQUALITAET.md).

Under each failing step stands what the counter says and what to look at next. **The last step is always UNKNOWN:** whether the cluster shows the map is only seen by a person (photo, report).

**With the capture of the factory stream** (`hook_mst2-eu-factory-ts.log`, test D, [`MITSCHNITT.md`](MITSCHNITT.md)) the tool also derives the numbers of **this** radio and cluster (PIDs, block size, block rate, lead of the time stamps, DTS, PAT repetition)
and, with `--write-conf`, writes a ready `mst2-eu-ts.conf` ([`VIDEOPROFIL.md`](VIDEOPROFIL.md)).

## Picture quality (from beta.17): steps q1–q11

Every step is **PASS** (nothing found), **FAIL** (proven) or **UNKNOWN** (no data, or only a person can judge it). A run of beta.15/16 or without a picture stream gives UNKNOWN with the reason only; **nothing is invented**.

| Step | What it checks | Where the numbers come from | FAIL when … |
|---|---|---|---|
| q1 | **Stream of the iPhone** against the factory stream: profile, level, size, reference frames, CAVLC/CABAC, B-frames, announced frame rate | the SPS/PPS in the event log (`video config (avcC …)`), read by `tools/h264probe.cjs`; factory stream from the capture (else Baseline 3.1, 800×480, from the capture of 2026-12-07) | never: a difference = UNKNOWN (whether the cluster shows it is only seen by a person) |
| q2 | **Frame rate** at the input of the radio | windows of 1 s (`windows_1s`, `window_au_*`) | never (few frames with a still map is no error) |
| q3 | **Data rate against the channel:** load of the stream to the cluster | `window_kb_*` against packets per block and block rate from the event log | average above 100 % of the capacity (above 80 %: UNKNOWN "tight") |
| q4 | **Distance between key frames** (how long an error can stay) | `idr_gap_*` | never (above 10 s: UNKNOWN with a note) |
| q5 | **Gaps** between pictures | `au_gaps_*`, `stop_no_frames_2s`, seconds without a picture | never (gaps belong to a still map, see limits) |
| q6 | **Losses noticed and made good** | `slot_loss_events`, `key_requests_raised`, `recover_*`, `stop_no_key_frame` | request without a way back; the phone delivered no key frame after the request (given up, or the map handed back after 5 s) |
| q7 | **Queue:** overflow, truncated picture | `queue_overflows`, `queue_max`, `overflow_key_fitted` | every overflow |
| q8 | **Oversize pictures, refused data** | `oversize_frames_dropped`, `frame_errors`, `feed_errors` | every dropped picture, every error |
| q9 | **Picture types** P / B / I | `slices_*` | never (B-frames: UNKNOWN, the factory stream has none) |
| q10 | **Configuration changes** in the run | `video_configs`, `video_config_errors` | unreadable configuration |
| q11 | **How much the run proves:** how long was measured | `windows_1s` (seconds of stream) | never (under 10 min: UNKNOWN "says nothing about a longer drive") |

**Important:** PASS in this section means "the counters in the radio found nothing". It does **not** mean that the cluster shows a flawless picture – that stays the step "The cluster shows the map" (only a person).

## How to read the result

- **First failing step in "Map picture" at 1 (hooks):** the counters `hook_got_step_*` and `hook_patch_step_*` say **for every hook and each way** where it failed (table above); if both ways of one hook show an error, that hook is not installed. `/info` and `SETUP` are mandatory (mask bits 0 and 1; if one is missing all hooks stay off), `TearDown` (bit 2) only cleans up and `PlatformControl` (bit 3, through the GOT only) is optional. The second way (code patch) is tried only for a hook that the first way (GOT) refused.
- **First failing step in "Map picture" at 3–4 (schema):** `info_schema_a/b/c` shows which description the phone got, `alt_stream_schema_*` after which one it asked for stream 111. If it asks after **none** (all `alt_stream_schema_* = 0` despite several connections) it is not the video path but the description (or the phone). The choice moves from C through B to A with every connection without stream 111; **try at least three connections in a row** (unplug and plug the cable).
- **At 7 (map request):** `showui_sent` > 0 with `showui_completed_ok` = 0 means the phone did not accept the request (`showui_last_status`); `showui_refused` counts the cases where the command could not be issued (`send_command_ready=0`: function not found).
- **First failing step in "Map picture" at 2–5:** CarPlay does not get as far as the second-display stream. That is on the iPhone / CarPlay program side, **not** our video path.
- **At 6–12:** the stream arrives but is not decrypted, not recognised or has no key frame (the codes are shown with it).
- **At "video part reads" or "`isoTX` open":** the frames are in the shared slot, but the `NavigationServer` lacks the device. The video part only starts when the radio opens `isoTX`, **and presumably only the factory navigation does that when it shows its map in the cluster**. That is one of the main questions of beta.15.
- **At "blocks written" with `write_failures`:** `isoTX` does not take our blocks.
- **At "The radio stayed up …" (FAIL):** the radio restarted after our stream ran; `first_block_ms` and the length of the run show how long after.

## Limits (honest)

- The counters show what was counted **in the radio**. That something was counted does not mean the cluster displays it.
- **None of this is checked in a radio:** whether `/dev/shmem` is writable, whether the logger copies the files in time (every 5 s, later 15 s: at a restart at most the last cycle is missing), whether the clock is readable.
- The counters can hide a mistake when a part was not loaded at all: then **its file is missing**, and the tool shows UNKNOWN (or FAIL when other parts prove it should exist).
- **Picture quality:** `tools/h264probe.cjs` reads what the stream *says* about itself (SPS/PPS); it was checked on real libx264 streams against `ffprobe` (profiles, level, size with cropping, interlaced, 4:2:2/4:4:4, 10 bit, HRD, scaling matrix). It does not tell whether the **cluster** shows a stream cleanly. With a **still map** the iPhone may send no picture for more than 2 s: then the radio hands the map back (open question; the new counters `au_gaps_over_1000ms` and `stop_no_frames_2s` show it).
- The tool is checked on a computer (`test/diagnose.test.cjs`, with artificial folders and an artificial capture, and the parser of the settings file in C); it was read on the tester's real run (beta.16; finding there: hooks not installed, see `messungen/2026-12-08_VC_beta16/AUSWERTUNG.md`); the new beta.17 counters are of course **not yet** there, their evaluation is checked on a computer with artificial files only.
