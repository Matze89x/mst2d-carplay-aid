# Changes compared to the US original

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

> **This repository is intended exclusively for the EU market and the unit `MST2_EU_VW_P0879D`.**
> It is **not** for North America (US/NAR) and not for any other unit. For the US unit `MST2_US_VW_P0867D` please use the
> original repository: <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>.
> **Verified in a vehicle: installation, boot, boot protection, counters, capture of the factory stream, uninstall and (beta.17) the installation of the CarPlay hooks; with beta.15 to beta.17 the radio stayed stable. Open: a picture from the iPhone has never yet appeared in the cluster** (in beta.17 the CarPlay connection broke off, the cause is not proven; beta.18 switches the hooks on in levels and is checked on a computer only; see [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md) and [`TESTEN.md`](../TESTEN.md)).

The starting point is the original `tehfalcon-vw/mst2-nar-carplay-maps` (version 0.1.0-beta.1, MIT license), which builds on
`cartellone99/delphi-carplay-cluster-bridge` (MIT). License and attribution notices remain in `LICENSE` and `NOTICE`. The
earlier development stays unchanged in the git history.

## 1. Target unit and market

- **New:** target description [`targets/MST2_EU_VW_P0879D.json`](../../targets/MST2_EU_VW_P0879D.json) for the train
  `MST2_EU_VW_P0879D` (MU `0879`, variant `STD2Nav_EU_VW`), generated with `tools/make-target.cjs` from the original firmware package.
- **Removed:** the target description of the US unit (`MST2_US_VW_P0867D`), the US-specific wrapper command for package
  building (`tools/build-p0867d-stage.cjs`) and every US/NAR reference in documentation, tests and messages.
  **There is no support for US units here any more.**
- `tools/verify-target.cjs` accepts only targets of region `EU`; `tools/build-iap2-config.cjs` checks against the EU target.
- **Cluster:** only the first-generation Active Info Display (AID 1; 12.3 inch, 1440×540 pixels; production up to calendar week
  47/2018). **Not suitable:** AID 2 / "Digital Cockpit Pro" (10.25 inch, 1280×480; from calendar week 48/2018 and facelift) and the **intermediate model 3G0 920 790 E** (from 2020, statement of the project owner). New in the
  target description (`cluster`), in the README, in `TESTEN.md` and in the installer message; the installer cannot check it.
- **Intended hardware:** radio **3Q0 035 864** (no index letter, or A, B, C; Delphi MST2, software stage `MST2_EU_VW_P0879D`) and cluster
  **AID 1: 5NA 920 791** (no index letter, or A, B); statement and assumption of the project owner, not verified. The original names only train and variant, no part numbers. New in the target
  description (`hardware`), in the README, in `TESTEN.md` and in the installer message; the installer cannot check part numbers.
- **Map window:** 1010×376 pixels (according to the project owner the map area of the cluster there; safe area 1010×248 from y = 58) and the size information 244×91 mm **unchanged from the original**.
  **Open point:** 244×91 mm is, by calculation, a 10.25 inch panel (AID 2); a 12.3 inch panel would be about 293×110 mm. Whether the
  values fit an AID 1 is not verified in a vehicle; they were deliberately not changed without a test.

## 2. Firmware comparison

All data were compared against the firmware files; details and tables in [`FIRMWARE-ABGLEICH.md`](../FIRMWARE-ABGLEICH.md).
In short: of 14 required files **6 are byte-identical** with the original (iAP2 driver, `libiap2client`, `libAirPlay`,
`libAirPlaySupport`, `dsiifc.jar`, `mm-ipod`), **8 differ** (`iap2.cfg`, `MediaHandler`, `runHMI.sh`, `bundles.properties`,
`CarPlay`, `ClusterServices`, `NavigationServer`, `Most`); `STDF.bin` and `procman_core.cfg` (6408 → 6444 bytes) differ too.
All 18 fixed addresses and function prologues of the hooks match the EU firmware.

## 3. Program code

- **`native/` (RGI core, video, QNX hooks):** the logic is **no longer unchanged**. Identifiers and messages were changed (table in section 8); the hook addresses of the original apply because the affected libraries are byte-identical.
  On top comes our own code (details per version in [`CHANGELOG.md`](../../CHANGELOG.md)): a paced video stream like the factory's (profiles W/U, settings file), a video part with session, recovery and hand-back to the factory, the check of the CarPlay target and the installation of the CarPlay hooks in two layers (GOT slot, code patch),
  descriptions of the second display (schema A fixed from beta.18), the map request (`showUI`/`forceKeyFrame`), protection against picture errors (picture memory version 2, loss report, key-frame request), counters for the diagnosis, the boot-loop protection with a journal, the capture of the factory stream and, from beta.18, the **levels of the CarPlay hooks** with a permanent journal and log in `/persistence` (`dcc_ap.h`): factory CarPlay always works first.
- **`hmi/` (Java bundle):** behavior **unchanged**, only the package is now `mst2.eu.cluster`. It compiles against the
  `MIBHMI` of the EU unit; all seven stock classes it calls and the event numbers for map visibility (`1074841845`,
  `1074841846`) exist there.
- **New:** `hmi/build.sh` and `hmi/test.sh` (Linux/macOS) next to the PowerShell scripts.

## 4. Package build and tools

- **`tools/build-stage.cjs`** (new, generic) replaces the US-specific builder. It also writes `stage.conf` with the target's
  expected values, which the installer reads.
- **`tools/make-target.cjs`** (new): generates a target description from a firmware and aborts if the function prologues do
  not match the template.
- **`tools/verify-static-bindings.cjs`** (new): checks the fixed addresses against the unpacked firmware (18 checks).
- **`tools/rehearse-install.sh`** (new): rehearses check, install and uninstall on a mock file tree.
- **`tools/docker/Dockerfile`** (new): Linux environment for build and tests (Node 22, Clang, LLD, CMake, `mksh`).
- **Change to `runHMI.sh`:** the original replaced the whole file with a prebuilt version. Now **only the first boot class
  path assignment** is extended with our jar; the rest of the file stays functionally unchanged. **Since beta.12** the file is prepared at build time and shipped **CRC-neutral** (same length and CRC32 as the original, see `FAHRZEUGTESTS.md`) instead of being rewritten on the radio. A known community variant
  (an extra line, e.g. the NavIgnore dual-navigation patch) is therefore preserved. The target description lists this variant
  under `knownVariants`.

## 5. Installer and uninstaller

- Driven by `stage.conf` instead of built-in values; **check mode** `ksh install.sh --check` changes nothing.
- **SD card first:** if the SD card is not writable, it aborts **before any change** (also reported in check mode).
- **Double backup:** every modified or overwritten file is backed up on the unit **and** on the SD card, each copy verified
  with `cmp`, plus `MANIFEST.txt` on the card. Existing backup directories are never overwritten.
- On any error the installer restores the originals itself and leaves both backups in place.
- **Uninstaller:** restores and verifies the originals, stores a copy of the on-unit backup on the SD card and then removes
  **everything** of this project from the unit (payload **and** backup on the unit), checking for leftovers. The backups on
  the SD card are kept for analysis. `BACKUP_DIR_OVERRIDE` allows restoring from a copy of the backup.
- Messages are bilingual (German first); removal targets are guarded with `${VAR:?}`.
- **Beta 2, tool layer `installer/tools.sh`:** the first test in a real radio (beta 1) stopped at once because the radio lacks `dirname`,
  `cksum`, `id`, `tail`, `uptime` and `expr` at boot. The scripts now call only `cp rm mkdir rmdir chmod ls mount grep` directly; everything else goes
  through functions that use the program if it exists and a pure shell solution otherwise (comparison: `cmp`, `diff`, SHA-256, `cksum`, last resort size only).
  If something essential is missing, the installer aborts **before any change** with a clear message. The `runHMI.sh` line edit is byte-exact without
  `head`/`tail`. The SD script additionally writes `werkzeuge_<ID>.txt` (PATH and the contents of the radio's program folders). The rehearsals now also run
  in a restricted environment (`LIMITED=1`).
- **Beta 3:** the second test in a radio showed the real program list (among others **no `rmdir`**, `cmp`, `wc`, `head`, `tail`, `sha256sum`; present are `awk`, `touch`, `date`, `sync`, `mv`, `cat`).
  `rmdir` is no longer essential (fallback: `rm -r`, only for an empty folder). Rehearsals now run with exactly this list (`LIMITED=1`) and with only the seven essential programs (`LIMITED=2`).
- **Beta 4:** the SD package now contains only the folders `install` and `uninstall` (the check runs as step 1 of the installation and aborts before any change); one English guide. The ID of a run now also depends on the run number and the action (the radio's random state is always the same at boot).
- **Beta 5, fix for the NavigationServer crash:** the vehicle test of beta 4 showed `run fault ... signal 11 ... ip 0 NavigationServer` at startup and the emergency-update screen when connecting the iPhone.
  Likely cause: `dcc_qnx.h` defined `RTLD_DEFAULT` as 0 and `RTLD_NEXT` as -1; the real QNX 6.5 `<dlfcn.h>` uses **-2 and -3**. `dlsym` therefore returned NULL and `video_gate.c` called the result unchecked
  (jump to address 0). Fix: the right values, new helpers in `include/dcc_resolve.h` (first `RTLD_NEXT`, then the named library `libc.so.3`, or `libAirPlaySupport.so` for `AES_CBCFrame_Init`), and **never** a NULL call
  (`open`/`close`/`write`/`writev` return -1, `spawn` returns -1). The code comes from the original, whose author states it was never tried on a Delphi unit; the new values match the toolchain header and the sister projects
  that were validated on a unit. **This is a reasoned hypothesis, not confirmed in a vehicle.** Note: with the correct values the hooks really run for the first time; before they could run into nothing.
  A new SD card `logs` saves the system log and crash files without changing anything.
- **Beta 6, Deinstallation robuster:** `uninstall.sh` waehlt fuer jede Originaldatei eine **geprueft gueltige Quelle** (Groesse laut `stage.conf`, SHA-256 wenn vorhanden): 1. die Sicherung von `install.sh`, 2. fuer `runHMI.sh` den
  **Rueckbau** unseres Jars aus der aktuellen Datei (bewahrt auch eine Community-Variante), 3. optional eine eigene Kopie der Originale in `stock/` neben dem Skript (nur im privaten SD-Paket, nie im Repository). Fehlt fuer eine Datei jede
  gueltige Quelle, bricht es **vor jeder Aenderung** ab. Danach eine **Nachkontrolle**: alle vier Dateien sind Original und enthalten keinen Verweis auf `mst2-eu`, in `/extbin/apps` liegt nichts von diesem Projekt mehr.
  `UNINSTALL_MODE=rename` benennt statt zu loeschen. Die SD-Karte `install` installiert nur einmal und protokolliert danach bei jedem Start (Dauer-Logger).
  Beta 6, more robust uninstall: `uninstall.sh` picks a **verified valid source** for every stock file (size per `stage.conf`, SHA-256 when available): 1. the backup from `install.sh`, 2. for `runHMI.sh` **removing** our jar
  from the current file (also keeps a community variant), 3. optionally an own copy of the stock files in `stock/` next to the script (private SD package only, never in the repository). If any file has no valid source it aborts
  **before any change**. Then a **final check**: all four files are stock and contain no reference to `mst2-eu`, and nothing of this project is left in `/extbin/apps`. `UNINSTALL_MODE=rename` renames instead of deleting.
  The SD card `install` installs only once and then logs on every start (permanent logger).
- **Beta 18, levels of the CarPlay hooks:** the installer removes an old level journal (`/persistence/mst2-eu-ap.dat`; the log stays so that earlier runs remain readable), the uninstaller removes the journal and both log files. The SD script saves the journal, the logs and the crash files from `/persistence/coredumps` (reading and copying only, limited) and resets the levels with `mst2-eu-rearm`. Details: [`SCHUTZ.md`](../SCHUTZ.md).

## 6. Tests

State of beta.18: 103 tests (`npm test`; the original has 19), plus the CMake tests of the RGI core (unchanged) and 10 test programs of the video part (7 in the original), host tests of the native parts (level journal, log and connection logic 107 checks, hook 112, controller 68, video part inside the `NavigationServer` 71 and 7 without a clock, descriptions 49, target check 18 and more),
the ARM verification and the installer rehearsal. New compared with the original: tests for the generic package build, `stage.conf`, the EU target description, preservation of foreign boot class path assignments, the SD check and complete removal, the CRC neutrality, the diagnosis (`tools/diagnose.cjs`) and the H.264 reader (`tools/h264probe.cjs`).

## 7. Documentation

README, `ARCHITECTURE.md` and the sub-READMEs are bilingual (English first, German below, since 2026-12-30); new are `FIRMWARE-ABGLEICH.md`,
this file and [`TESTEN.md`](../TESTEN.md).

## 8. Renamed identifiers (not mixable with the original)

See the table in the German section (original US → here EU): install and backup directories, the four preload libraries, the
HMI jar, the Java package and bundle name, the shared-memory paths, the iAP2 component name (`MST2 NAR Cluster` →
`MST2 EUR Cluster`, same length of 16 characters) and two C symbols. The changed iAP2 component name is the only thing an iPhone
sees; it was not tested on a unit.

## 9. Unchanged

RGI decoder and session logic, video pipeline (AVCC → Annex B, MPEG-TS, fallback to the factory path), hook logic, behavior
of the HMI bundle, `LICENSE` and `NOTICE`.

## 10. What is verified – and what is not

Verified (without a vehicle): host and protocol tests, ARM build and verification, compiling the HMI bundle against the EU
`MIBHMI`, firmware comparison (see above), installer rehearsal on a mock tree (check mode, install, double backup, non-writable
SD card, rollback, uninstall, preservation of the community variant).
**Verified in a vehicle** (testers since 2026-11-03, most recently a remote tester with beta.17 on 2026-12-08; details in [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md)): installation with backups on the radio and the SD card, start, boot protection with a journal, counter files, capture of the factory stream, installation of the CarPlay hooks through the GOT slot (beta.17), uninstall with a final check; in the last three tests the radio stayed stable. In beta.17 the CarPlay connection broke off, the cause is not proven.
**Not verified:** a picture from the iPhone in the cluster, guidance in the cluster (text and arrows), fallback to the factory map after a session, ignition cycles, long drives and **everything that is new in beta.18** (levels, journal and log of the hooks, schema A, saving of the crash files). The original, too, is untested in a vehicle according to its author.
**Volunteer testers are welcome** – please read [`TESTEN.md`](../TESTEN.md).

---

<a id="deutsch"></a>

# Änderungen gegenüber der US-Originalversion

> **Dieses Repository ist ausschließlich für den EU-Markt und das Gerät `MST2_EU_VW_P0879D` bestimmt.**
> Es ist **nicht** für Nordamerika (US/NAR) und nicht für andere Geräte gedacht. Für das US-Gerät `MST2_US_VW_P0867D` bitte das
> Original-Repository verwenden: <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>.
> **Am Fahrzeug geprüft: Installation, Start, Boot-Schutz, Zähler, Mitschnitt des Werksstroms, Deinstallation und (beta.17) der Einbau der CarPlay-Haken; das Radio blieb in den Tests mit beta.15 bis beta.17 stabil. Offen: ein Bild vom iPhone ist im Kombi noch nie erschienen** (in beta.17 brach die CarPlay-Verbindung ab, die Ursache ist nicht belegt; beta.18 schaltet die Haken in Stufen zu und ist nur am Rechner geprüft; siehe [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md) und [`TESTEN.md`](../TESTEN.md)).

Ausgangspunkt ist das Original `tehfalcon-vw/mst2-nar-carplay-maps` (Version 0.1.0-beta.1, MIT-Lizenz), das auf
`cartellone99/delphi-carplay-cluster-bridge` (MIT) aufbaut. Die Lizenz- und Herkunftshinweise bleiben in `LICENSE` und
`NOTICE` erhalten. Die frühere Entwicklung steht unverändert in der Git-Historie.

## 1. Zielgerät und Markt

- **Neu:** Zielbeschreibung [`targets/MST2_EU_VW_P0879D.json`](../../targets/MST2_EU_VW_P0879D.json) für den Zug `MST2_EU_VW_P0879D`
  (MU `0879`, Variante `STD2Nav_EU_VW`), erzeugt mit `tools/make-target.cjs` aus dem originalen Firmwarepaket.
- **Entfernt:** die Zielbeschreibung des US-Geräts (`MST2_US_VW_P0867D`), die US-spezifische Befehlshülle für den Paketbau
  (`tools/build-p0867d-stage.cjs`) und alle US-/NAR-Bezüge in Dokumentation, Tests und Meldungen.
  **Unterstützung für US-Geräte gibt es hier nicht mehr.**
- `tools/verify-target.cjs` akzeptiert nur noch Ziele der Region `EU`; `tools/build-iap2-config.cjs` prüft gegen das EU-Ziel.
- **Kombi:** nur Active Info Display der 1. Generation (AID 1; 12,3 Zoll, 1440×540 Pixel; Produktion bis Kalenderwoche 47/2018).
  **Nicht geeignet:** AID 2 / „Digital Cockpit Pro" (10,25 Zoll, 1280×480; ab Kalenderwoche 48/2018 und Facelift) und das **Zwischenmodell 3G0 920 790 E** (ab 2020, Angabe des Projekteigners). Neu in der
  Zielbeschreibung (`cluster`), im README, in `TESTEN.md` und in der Installer-Meldung; der Installer kann es nicht prüfen.
- **Vorgesehene Hardware:** Radio **3Q0 035 864** (ohne Index-Buchstabe oder A, B, C; Delphi-MST2, Softwarestand `MST2_EU_VW_P0879D`) und Kombi
  **AID 1: 5NA 920 791** (ohne Index-Buchstabe oder A, B); Angabe und Annahme des Projekteigners, nicht geprüft. Das Original nennt nur Zug und Variante, keine Teilenummern. Neu in der
  Zielbeschreibung (`hardware`), im README, in `TESTEN.md` und in der Installer-Meldung; der Installer kann Teilenummern nicht prüfen.
- **Kartenfenster:** 1010×376 Pixel (nach Angabe des Projekteigners die Kartenfläche des dortigen Kombis; Sicherheitsfläche 1010×248 ab y = 58) und die Größenangabe 244×91 mm **unverändert aus dem Original**.
  **Offener Punkt:** 244×91 mm entsprechen rechnerisch einem 10,25-Zoll-Panel (AID 2); ein 12,3-Zoll-Panel wäre etwa 293×110 mm. Ob die
  Werte zu einem AID 1 passen, ist am Fahrzeug nicht geprüft; sie wurden bewusst nicht ohne Test geändert.

## 2. Firmware-Abgleich

Alle Daten wurden gegen die Firmwaredateien verglichen; Einzelheiten und Tabellen in
[`FIRMWARE-ABGLEICH.md`](../FIRMWARE-ABGLEICH.md). Kurz: Von 14 Pflichtdateien sind **6 bytegleich** mit dem Original
(iAP2-Treiber, `libiap2client`, `libAirPlay`, `libAirPlaySupport`, `dsiifc.jar`, `mm-ipod`), **8 weichen ab**
(`iap2.cfg`, `MediaHandler`, `runHMI.sh`, `bundles.properties`, `CarPlay`, `ClusterServices`, `NavigationServer`, `Most`); dazu
unterscheiden sich `STDF.bin` und `procman_core.cfg` (6408 → 6444 Byte). Alle 18 festen Adressen und Funktionsanfänge der
Hooks stimmen mit der EU-Firmware überein.

## 3. Programmcode

- **`native/` (RGI-Kern, Video, QNX-Hooks):** Die Logik ist **nicht mehr unverändert**. Bezeichner und Meldungen wurden geändert (Tabelle in Abschnitt 8); die Hook-Adressen aus dem Original gelten, weil die betroffenen Bibliotheken bytegleich sind.
  Dazu kommt eigener Code (Einzelheiten je Version im [`CHANGELOG.md`](../../CHANGELOG.md)): getakteter Videostrom wie beim Werk (Profile W/U, Einstellungsdatei), Videoteil mit Sitzung, Wiedereinstieg und Rückgabe an das Werk, Prüfung des CarPlay-Ziels und der Einbau der CarPlay-Haken in zwei Schichten (GOT-Eintrag, Code-Patch),
  Beschreibungen der zweiten Anzeige (ab beta.18 fest Schema A), Karten-Anforderung (`showUI`/`forceKeyFrame`), Schutz vor Bildfehlern (Bildspeicher Version 2, Verlustmeldung, Schlüsselbild-Anforderung), Zähler für die Diagnose, Boot-Schleifen-Schutz mit Journal, der Mitschnitt des Werksstroms und ab beta.18 die **Stufen der CarPlay-Haken** mit dauerhaftem Journal und Protokoll in `/persistence` (`dcc_ap.h`): das Werks-CarPlay geht immer zuerst.
- **`hmi/` (Java-Bündel):** Verhalten **unverändert**, nur das Paket heißt jetzt `mst2.eu.cluster`. Es lässt sich gegen das
  `MIBHMI` des EU-Geräts übersetzen; alle sieben aufgerufenen Stock-Klassen und die Ereignisnummern für die Sichtbarkeit der
  Karte (`1074841845`, `1074841846`) sind dort vorhanden.
- **Neu:** `hmi/build.sh` und `hmi/test.sh` (Linux/macOS) neben den PowerShell-Skripten.

## 4. Paketbau und Werkzeuge

- **`tools/build-stage.cjs`** (neu, allgemein) ersetzt den US-spezifischen Bauer. Es erzeugt zusätzlich `stage.conf` mit den
  Erwartungswerten des Ziels, die der Installer liest.
- **`tools/make-target.cjs`** (neu): erzeugt eine Zielbeschreibung aus einer Firmware und bricht ab, wenn die Funktionsanfänge
  nicht zur Vorlage passen.
- **`tools/verify-static-bindings.cjs`** (neu): prüft die festen Adressen gegen die entpackte Firmware (18 Prüfungen).
- **`tools/rehearse-install.sh`** (neu): spielt Prüfen, Installieren und Deinstallieren auf einem Nachbau des Dateibaums durch.
- **`tools/docker/Dockerfile`** (neu): Linux-Umgebung für Bau und Tests (Node 22, Clang, LLD, CMake, `mksh`).
- **Änderung `runHMI.sh`:** Das Original ersetzte die ganze Datei durch eine fertig gebaute Fassung. Jetzt wird **nur die erste
  Zuweisung des Boot-Klassenpfads** um unser Jar ergänzt; der Rest der Datei bleibt funktional unverändert. **Seit beta.12** wird die Datei beim Bau
  vorbereitet und **CRC-neutral** ausgeliefert (gleiche Länge und CRC32 wie das Original, siehe `FAHRZEUGTESTS.md`), nicht mehr auf dem Radio umgeschrieben. So bleibt eine
  bekannte Community-Variante (zusätzliche Zeile, z. B. der Dual-Navigations-Patch NavIgnore) erhalten. Die Zielbeschreibung
  kennt diese Variante als `knownVariants`.

## 5. Installer und Deinstaller

- Gesteuert von `stage.conf` statt fest eingebauter Werte; **Prüfmodus** `ksh install.sh --check` ändert nichts.
- **SD-Karte zuerst:** Ist die SD-Karte nicht beschreibbar, wird **vor jeder Änderung** abgebrochen (auch im Prüfmodus gemeldet).
- **Doppelte Sicherung:** Jede geänderte oder überschriebene Datei wird auf dem Gerät **und** auf der SD-Karte gesichert,
  jede Kopie einzeln mit `cmp` geprüft, auf der Karte zusätzlich `MANIFEST.txt`. Vorhandene Sicherungsordner werden nie überschrieben.
- Bei einem Fehler stellt der Installer die Originale selbst her und lässt beide Sicherungen liegen.
- **Deinstaller:** stellt die Originale her und prüft sie, legt eine Kopie der Geräte-Sicherung auf der SD-Karte ab und
  entfernt dann **alles** von diesem Projekt vom Gerät (Nutzlast **und** Sicherung auf dem Gerät), prüft auf Reste.
  Die Sicherungen auf der SD-Karte bleiben zur Analyse erhalten. `BACKUP_DIR_OVERRIDE` erlaubt die Wiederherstellung aus
  einer Kopie der Sicherung.
- Meldungen zweisprachig (Deutsch zuerst); Löschziele mit `${VAR:?}` abgesichert.
- **Beta 2, Werkzeug-Schicht `installer/tools.sh`:** Der erste Test in einem echten Radio (Beta 1) brach sofort ab, weil dem Radio beim
  Start `dirname`, `cksum`, `id`, `tail`, `uptime` und `expr` fehlen. Seitdem rufen die Skripte direkt nur noch `cp rm mkdir rmdir chmod ls mount grep`
  auf; alles andere geht über Funktionen, die das Programm nutzen, wenn es da ist, und sonst eine reine Shell-Lösung verwenden (Vergleich:
  `cmp`, `diff`, SHA-256, `cksum`, zuletzt nur die Größe). Fehlt etwas Zwingendes, bricht der Installer **vor jeder Änderung** mit einer klaren Meldung ab.
  Die Prüfung der Zeilen von `runHMI.sh` ist byte-genau ohne `head`/`tail`. Das SD-Skript schreibt zusätzlich `werkzeuge_<KENNUNG>.txt`
  (PATH und Inhalt der Programmordner des Radios). Die Proben laufen jetzt auch in einer eingeschränkten Umgebung (`LIMITED=1`).
- **Beta 3:** Der zweite Test im Radio zeigte die echte Programmliste (u. a. **kein `rmdir`**, `cmp`, `wc`, `head`, `tail`, `sha256sum`; vorhanden `awk`, `touch`, `date`, `sync`, `mv`, `cat`).
  `rmdir` ist nicht mehr zwingend (Ersatz: `rm -r`, nur bei leerem Ordner). Proben jetzt mit genau dieser Liste (`LIMITED=1`) und mit nur den sieben zwingenden Programmen (`LIMITED=2`).
- **Beta 4:** Das SD-Paket enthält nur noch die Ordner `install` und `uninstall` (die Prüfung läuft als Schritt 1 der Installation und bricht vor jeder Änderung ab); eine Anleitung in Englisch. Die Kennung eines Laufs hängt jetzt auch von Laufnummer und Aktion ab (der Zufallsstand des Radios ist beim Start immer gleich).
- **Beta 5, Korrektur des Absturzes im NavigationServer:** Der Fahrzeugtest von Beta 4 zeigte beim Start `run fault ... signal 11 ... ip 0 NavigationServer` und den Notfall-Update-Bildschirm beim Anschließen des iPhones.
  Wahrscheinliche Ursache: `dcc_qnx.h` definierte `RTLD_DEFAULT` als 0 und `RTLD_NEXT` als -1; das echte QNX-6.5-`<dlfcn.h>` hat **-2 und -3**. `dlsym` lieferte dadurch NULL, und `video_gate.c`
  rief das Ergebnis ohne Prüfung auf (Sprung an Adresse 0). Korrektur: richtige Werte, neue Hilfsfunktionen `include/dcc_resolve.h` (erst `RTLD_NEXT`, dann die benannte Bibliothek `libc.so.3`, bzw. `libAirPlaySupport.so`
  für `AES_CBCFrame_Init`), **nie** ein NULL-Aufruf (`open`/`close`/`write`/`writev` liefern -1, `spawn` -1). Der Code kommt aus dem Original, dessen Autor ihn nach eigener Angabe nie an einem Delphi-Gerät erprobt hat; die
  neuen Werte stimmen mit dem Toolchain-Header und mit den am Gerät geprüften Schwesterprojekten überein. **Das ist eine begründete Vermutung, am Fahrzeug nicht bestätigt.** Hinweis: Mit den richtigen Werten
  laufen die Hooks erstmals tatsächlich; vorher konnten sie ins Leere laufen. Neu ist außerdem eine SD-Karte `logs`, die Systemlog und Absturzdateien sichert, ohne etwas zu ändern.
- **Beta 18, Stufen der CarPlay-Haken:** Der Installer entfernt ein altes Stufen-Journal (`/persistence/mst2-eu-ap.dat`; das Protokoll bleibt, damit frühere Läufe lesbar bleiben), der Deinstaller entfernt Journal und beide Protokolldateien. Das SD-Skript sichert Journal, Protokolle und die Absturzdateien aus `/persistence/coredumps` (nur Lesen und Kopieren, begrenzt) und setzt mit `mst2-eu-rearm` die Stufen zurück. Einzelheiten: [`SCHUTZ.md`](../SCHUTZ.md).

## 6. Tests

Stand beta.18: 103 Tests (`npm test`; das Original hat 19), dazu die CMake-Tests des RGI-Kerns (unverändert) und 10 Prüfprogramme des Videoteils (im Original 7), Host-Tests der nativen Teile (Stufen-Journal, Protokoll und Verbindungslogik 107 Prüfungen, Haken 112, Steuerung 68, Videoteil im `NavigationServer` 71 und 7 ohne Uhr, Beschreibungen 49, Ziel-Prüfung 18 und weitere),
die ARM-Prüfung und der Installer-Probelauf. Neu gegenüber dem Original: Tests für den allgemeinen Paketbau, `stage.conf`, die EU-Zielbeschreibung, den Erhalt fremder Zuweisungen im Boot-Klassenpfad, die SD-Prüfung und das vollständige Entfernen, die CRC-Neutralität, die Diagnose (`tools/diagnose.cjs`) und die H.264-Leseroutine (`tools/h264probe.cjs`).

## 7. Dokumentation

README, `ARCHITECTURE.md` und die Unter-READMEs sind zweisprachig (Englisch zuerst, Deutsch darunter, seit 2026-12-30); neu sind
`FIRMWARE-ABGLEICH.md`, diese Datei und [`TESTEN.md`](../TESTEN.md).

## 8. Umbenannte Bezeichner (nicht mit dem Original mischbar)

| Original (US) | Hier (EU) |
|---|---|
| `/extbin/apps/mst2-nar-carplay-maps` | `/extbin/apps/mst2-eu-carplay-maps` |
| `/extbin/apps/mst2-nar-carplay-maps-backup` | `/extbin/apps/mst2-eu-carplay-maps-backup` |
| `libmst2_nar_ipod.so`, `…_launch.so`, `…_video_gate.so`, `…_airplay.so` | `libmst2_eu_ipod.so`, `…_launch.so`, `…_video_gate.so`, `…_airplay.so` |
| `mst2-nar-rgi-hmi.jar` | `mst2-eu-rgi-hmi.jar` |
| Java-Paket `mst2.nar.cluster`, Bündelname `MST2NARRGI` | `mst2.eu.cluster`, `MST2EURGI` |
| `/dev/shmem/mst2-nar-rgi.state`, `…-ready`, `….log`, `mst2_nar_alt111` | `/dev/shmem/mst2-eu-rgi.state`, `…-ready`, `….log`, `mst2_eu_alt111` |
| iAP2-Komponentenname `MST2 NAR Cluster` | `MST2 EUR Cluster` (gleiche Länge, 16 Zeichen) |
| C-Symbole `dcc_p0867d_airplay_resolve`, `struct dcc_p0867d_airplay_target` | `dcc_airplay_hook_resolve`, `struct dcc_airplay_hook_target` |

Der geänderte iAP2-Komponentenname ist das Einzige, was ein iPhone sieht; er wurde nicht am Gerät geprüft.

## 9. Unverändert

RGI-Dekoder und Sitzungslogik, Videopipeline (AVCC → Annex B, MPEG-TS, Wiederherstellung auf den Werkspfad), Hook-Logik,
Verhalten des HMI-Bündels, `LICENSE` und `NOTICE`.

## 10. Was geprüft ist – und was nicht

Geprüft (ohne Fahrzeug): Host- und Protokolltests, ARM-Bau und -Prüfung, Übersetzung des HMI-Bündels gegen das EU-`MIBHMI`,
Firmware-Abgleich (siehe oben), Installer-Probelauf auf einem Nachbau (Prüfmodus, Installation, doppelte Sicherung, nicht
beschreibbare SD-Karte, Rückrollen, Deinstallation, Erhalt der Community-Variante).
**Am Fahrzeug geprüft** (Tester seit 2026-11-03, zuletzt ein Fernprüfer mit beta.17 am 2026-12-08; Einzelheiten in [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md)): Installation mit Sicherungen auf Radio und SD-Karte, Start, Boot-Schutz mit Journal, Zähler-Dateien, Mitschnitt des Werksstroms, Einbau der CarPlay-Haken über den GOT-Eintrag (beta.17), Deinstallation mit Nachkontrolle; das Radio blieb in den letzten drei Tests stabil. In beta.17 brach die CarPlay-Verbindung ab, die Ursache ist nicht belegt.
**Nicht geprüft:** ein Bild vom iPhone im Kombi, Führung im Kombi (Text und Pfeile), Rückfall auf die Werkskarte nach einer Sitzung, Zündungswechsel, Langfahrten und **alles, was in beta.18 neu ist** (Stufen, Journal und Protokoll der Haken, Schema A, Sicherung der Absturzdateien). Auch das Original ist nach Angabe seines Autors am Fahrzeug nicht erprobt.
**Freiwillige Tester sind willkommen** – bitte [`TESTEN.md`](../TESTEN.md) lesen.
