# Änderungsverlauf / Changelog

**Deutsch zuerst – English version below: [English](#english).**

Ehrlicher Stand: **Am Fahrzeug geprüft sind nur Beta 4 und Beta 6** (Installation und Deinstallation sauber; mit angeschlossenem iPhone fiel das
Radio nach einigen Minuten aus, CarPlay und die Karte im Kombi erschienen nicht, siehe [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)).
Alles ab Beta 7 ist **nur am Computer geprüft** (Host-Tests, Nachbau des Dateibaums). Die Versionsnummern folgen den Git-Markierungen `v0.1.0-beta.N`.

## beta.13 – 2026-12-02 – Mitschnitt des Werksstroms (nur lesend)
- Der Videoteil schreibt die **Struktur** dessen mit, was die Navigation des Radios an `isoTX` schickt (Größen, Zeiten, PID-Zählung, PCR, PTS/DTS, PAT/PMT, SPS/PPS,
  NAL-Typen), in `/dev/shmem/mst2-eu-factory-ts.log`; der Dauer-Logger kopiert sie auf die Karte. **Keine Bilddaten.** Die Werksdaten laufen unverändert weiter.
  Zweck: nachsehen, wie der Strom bei diesem Radio und Kombi wirklich aufgebaut ist, bevor wir unseren danach bauen. Einzelheiten: [`docs/MITSCHNITT.md`](docs/MITSCHNITT.md).
- Feste Grenzen (520 Ereignisse, 90 KB Datei), kein Zugriff auf Dateien im heißen Pfad, Notfalldatei und Selbstschutz gelten auch dafür.
- Geprüft nur am Rechner: Host-Test mit künstlichem Transportstrom und ein Zufallstest, dessen Puffer an einer gesperrten Speicherseite enden. **Nicht im Radio.**
- Alles andere wie beta.12 (CRC-neutrale Installation, im Fahrzeug weiterhin ungeprüft).

## beta.12 – 2026-12-02 – Installation CRC-neutral
- `procman_core.cfg` und `runHMI.sh` werden beim Bau vorbereitet und haben **dieselbe Länge und denselben CRC32 wie die Originale**
  (Standard- und NavIgnore-Variante getrennt). Der Installer kopiert nur noch und schreibt `runHMI.sh` nicht mehr auf dem Radio um.
  Hintergrund und Grenzen: [`docs/INTEGRITAET.md`](docs/INTEGRITAET.md). Ob das die Ausfälle beseitigt, ist eine **Annahme** (Auto: offen).
- Die Deinstallation stellt aus der eigenen Kopie der Originale wieder her (auch die bekannte Community-Variante).
- Neu: `tools/crc-neutral.cjs` mit Tests; Probeläufe zeigen, dass die installierten Dateien Länge und CRC32 der Originale haben.

## beta.11 – 2026-11-12 – Stabilität
- Keine Threads mehr im Initialisierungsteil der Bibliotheken: Start erst beim ersten Telefon.
- Kill-Switch (Datei `mst2-eu-disable`) und RAM-Absturzmarken je Teil (drei Abstürze in Folge schalten den Teil ab).

## beta.10 – 2026-11-12 – Videoweg
- Zwei Fehler gefunden und behoben, die erst ein echter H.264-Strom zeigte: falsche Bild-PID in der PMT, und eine gültige avcC-Konfiguration mit Erweiterungsbytes wurde abgelehnt.

## beta.9 – 2026-11-12
- AirPlay-Beschreibung der zweiten Anzeige als umschaltbares „Schema B" (RAM-Datei, Standard unverändert).

## beta.8 – 2026-11-12
- Der CarPlay-Hook sendet die Start-Nachricht `0x5200` („StartRouteGuidanceUpdate"), auf die das iPhone mit Routendaten wartet.

## beta.7 – 2026-11-06
- Der iPhone-Hook bietet die Routenführungs-Komponente nach einer Ablehnung durch das iPhone nicht mehr an (der Treiber beendet sich sonst bei der 7. Ablehnung).

## beta.6 – 2026-11-05 (im Fahrzeug geprüft)
- Deinstallation mit geprüfter Quelle, Rückbau und Nachkontrolle. Beim reinen Protokollbetrieb wird das grüne Statusbild nach 10 s entfernt.

## beta.5 – 2026-11-03
- Absturz des `NavigationServer` beim Start behoben (QNX-`dlsym`-Handles, keine Aufrufe über Nullzeiger).

## beta.4 – 2026-11-03 (im Fahrzeug geprüft)
- SD-Paket nur noch Installieren und Deinstallieren; Teststand ehrlich aktualisiert.

## beta.3 und beta.2 – 2026-11-03
- Installer und SD-Skript kommen mit dem kleinen Werkzeugsatz des Radios zurecht (`rmdir` nicht mehr zwingend).

## beta.1 – 2026-11-02
- Erste öffentliche Version: Weiterentwicklung des Originals für Nordamerika auf das EU-Gerät `MST2_EU_VW_P0879D` (siehe [`docs/AENDERUNGEN.md`](docs/AENDERUNGEN.md)).

---

<a id="english"></a>

# Changelog (English)

Honest status: **only beta 4 and beta 6 were checked in a vehicle** (installation and uninstall clean; with an iPhone connected the radio dropped
out after a few minutes, CarPlay and the cluster map did not appear, see [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)). Everything from
beta 7 on is **checked on a computer only** (host tests, mock file tree). Version numbers follow the Git tags `v0.1.0-beta.N`.

## beta.13 – 2026-12-02 – capture of the factory stream (read-only)
- The video part records the **structure** of what the radio's navigation sends to `isoTX` (sizes, times, PID counts, PCR, PTS/DTS, PAT/PMT, SPS/PPS,
  NAL types) into `/dev/shmem/mst2-eu-factory-ts.log`; the permanent logger copies it to the card. **No picture data.** The factory data goes on unchanged.
  Purpose: see how the stream is really built on this radio and cluster before building ours accordingly. Details: [`docs/MITSCHNITT.md`](docs/MITSCHNITT.md).
- Fixed limits (520 events, 90 KB file), no file access on the hot path; the emergency file and the self-protection apply to it as well.
- Checked on a computer only: host test with an artificial transport stream and a random test whose buffers end at a protected memory page. **Not in a radio.**
- Everything else as in beta.12 (CRC-neutral installation, still unchecked in a vehicle).

## beta.12 – 2026-12-02 – CRC-neutral installation
- `procman_core.cfg` and `runHMI.sh` are prepared at build time and have **the same length and CRC32 as the originals** (standard and NavIgnore
  variant separately). The installer only copies and no longer rewrites `runHMI.sh` on the radio. Background and limits:
  [`docs/INTEGRITAET.md`](docs/INTEGRITAET.md). Whether this removes the drop-outs is an **assumption** (car: open).
- Uninstall restores from its own copy of the originals (also the known community variant).
- New: `tools/crc-neutral.cjs` with tests; rehearsals show that the installed files have the length and CRC32 of the originals.

## beta.11 – 2026-11-12 – stability
- No threads in the libraries' initialisation function any more: they start with the first phone.
- Kill switch (file `mst2-eu-disable`) and RAM crash marks per part (three crashes in a row switch the part off).

## beta.10 – 2026-11-12 – video path
- Two errors found and fixed that only a real H.264 stream showed: wrong picture PID in the PMT, and a valid avcC configuration with extension bytes was refused.

## beta.9 – 2026-11-12
- AirPlay description of the second display as a switchable "schema B" (RAM file, default unchanged).

## beta.8 – 2026-11-12
- The CarPlay hook sends the start message `0x5200` ("StartRouteGuidanceUpdate") that the iPhone waits for before it sends route data.

## beta.7 – 2026-11-06
- The iPhone hook stops offering the route-guidance component after the iPhone rejected it (the driver quits at the 7th rejection otherwise).

## beta.6 – 2026-11-05 (checked in a vehicle)
- Uninstall with a verified source, roll-back and final check. In log-only mode the green status picture is removed after 10 s.

## beta.5 – 2026-11-03
- Crash of `NavigationServer` at start fixed (QNX `dlsym` handles, no calls through null pointers).

## beta.4 – 2026-11-03 (checked in a vehicle)
- SD package reduced to install and uninstall; test status updated honestly.

## beta.3 and beta.2 – 2026-11-03
- Installer and SD script cope with the radio's small tool set (`rmdir` no longer essential).

## beta.1 – 2026-11-02
- First public version: continuation of the North-American original for the EU unit `MST2_EU_VW_P0879D` (see [`docs/AENDERUNGEN.md`](docs/AENDERUNGEN.md)).
