# Freiwillige Tester gesucht

**Deutsch zuerst – English version below: [English](#english).**

> **Wichtig: Dieses Projekt ist nur für das Gerät `MST2_EU_VW_P0879D` (EU) bestimmt und am Fahrzeug erst teilweise geprüft (Beta 4 und 6: Installation und Deinstallation sauber; mit angeschlossenem iPhone fällt das Radio nach etwa 1,5 Minuten aus – siehe [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md)). Bitte zuerst auf dem Tisch testen und das iPhone nicht im Fahrzeug anschließen, solange der Fehler offen ist.**
> Wer es ausprobiert, tut das auf eigene Gefahr; es kann zu einer Boot-Schleife führen. Für US-Geräte (`MST2_US_VW_P0867D`)
> bitte das Original verwenden: <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>.

> **Stand beta.31 (2026-12-25) – der einfache Weg mit zwei SD-Karten:** Für Tester ohne Konsole gibt es eine Schritt-für-Schritt-Anleitung: [`tester/ANLEITUNG_DE.txt`](tester/ANLEITUNG_DE.txt) (Checkliste, Karte 1 installieren, Tests A bis F, Karte 2 deinstallieren) und den Rückmeldebogen [`tester/REPORT_TEMPLATE.txt`](tester/REPORT_TEMPLATE.txt). Voraussetzung: Das Radio ist bereits mit dem MST2-Aktivator von Congo & Duke freigeschaltet (nicht Teil dieses Projekts), und die **Original-Firmware liegt bereit**, falls gar nichts mehr geht. Die Karten-Inhalte baut man aus diesem Repository selbst (siehe README, „Bauen“).

Wir freuen uns über **freiwillige Tester mit genau diesem Gerät**. Ohne Tests am Fahrzeug bleibt alles hier ein Entwurf.

## Voraussetzungen

1. Gerät mit Zug **exakt** `MST2_EU_VW_P0879D` und MU `0879` (Versionsanzeige prüfen). Andere Züge – auch andere EU-Züge –
   werden vom Installer abgelehnt. **Zusätzlich muss das Kombi ein Active Info Display der 1. Generation (AID 1) sein**: 12,3 Zoll, 1440×540 Pixel, verbaut bis Kalenderwoche 47/2018.
   **Nicht geeignet:** AID 2 / „Digital Cockpit Pro" (10,25 Zoll, 1280×480, ab Kalenderwoche 48/2018 und Facelift) **und das Zwischenmodell 3G0 920 790 E** (ab 2020, zwischen AID 1 und AID 2; Angabe des Projekteigners). Das kann der Installer nicht prüfen.
   Vorgesehen sind das Radio mit der Teilenummer **3Q0 035 864** (ohne Index-Buchstabe oder A, B, C) und das Kombi **AID 1 5NA 920 791** (ohne Index-Buchstabe oder A, B); die Index-Buchstaben sind eine Annahme des Projekteigners und nicht geprüft – bitte deine in der Meldung angeben.
2. **Bereits funktionierender Root-Zugang** (serielle Konsole oder Telnet) und ein **vorher erprobter Wiederherstellungsweg**.
   Dieses Projekt liefert weder Freischaltung noch Firmware.
3. Beschreibbare FAT32-SD-Karte (der Installer bricht ab, wenn sie nicht beschreibbar ist), stabile Stromversorgung, Fahrzeug im Stand.
4. Eine eigene Sicherung der Originalsoftware.

## Ablauf

**Ab beta.35, für Tester wichtig:** Protokolle entstehen nur, wenn im obersten Ordner der SD-Karte eine (leere) Datei `mst2-eu-debug` liegt und die Karte beim Einschalten des Radios steckt. Bitte für jeden Testlauf anlegen; ohne sie gibt es nichts auszuwerten ([`SCHALTER.md`](SCHALTER.md)).

1. Prüfen, ohne etwas zu ändern: `ksh install.sh --check` (meldet auch, ob die SD-Karte beschreibbar ist).
2. Installieren: `ksh install.sh`. Der Installer sichert jede geänderte Datei auf dem Gerät **und** auf der SD-Karte und stellt
   bei einem Fehler die Originale selbst wieder her. Erst nach der Meldung „Installation erfolgreich abgeschlossen" neu starten.
   **Ab beta.14** prüft der Installer zuerst, ob `/persistence` beschreibbar ist (für den Boot-Schleifen-Schutz, [`SCHUTZ.md`](SCHUTZ.md)). Bricht er dort ab, wurde **nichts** geändert: bitte die Ausgabe melden.
   Der erste Start danach ist ein **Probelauf**: bleibt das Radio dabei nicht mindestens 2 Minuten an, wird die Installation beim 3. Mal von selbst abgeschaltet (Radio läuft dann wie ohne das Projekt).
   Bitte deshalb nach der Installation nicht mehrmals kurz hintereinander ein- und ausschalten, sondern den ersten Start mindestens 2 Minuten laufen lassen.
   **Für den Fahrer, wichtig:** nach der Installation **nicht mehr als zwei kurze Starts** (jeweils unter 2 Minuten) hintereinander; **vor dem nächsten Start das Radio mindestens 2 Minuten laufen lassen** (dann ist der Start bestätigt, und danach erträgt der Schutz bis zu drei kurze Starts).
   Der **dritte** kurze Start (nach einer Bestätigung: der vierte) schaltet das Projekt **dauerhaft** ab, **ohne dass etwas kaputt ist**: das Radio läuft dann wie ohne das Projekt, und es bleibt so, bis neu installiert wird oder die Datei `mst2-eu-rearm` gelaufen ist ([`SCHUTZ.md`](SCHUTZ.md)).
   Bisher ist das in keinem Fahrzeuglauf aufgetreten (beta.18 bis beta.24: Journal danach immer `J1 O 00`).
   **Woran man es erkennt (ab beta.25):** `node tools/diagnose.cjs <Ordner>` setzt den Abschnitt „Schutz" an den **Anfang** des Berichts: die erste Zeile heißt dann „SCHUTZ AUSGELOEST: alle Teile aus" (Boot-Schutz) oder „SCHUTZ AUSGELOEST: CarPlay-Haken aus (Stufe X), die uebrigen Teile laufen" (Stufenleiter), sonst „Schutz nicht ausgeloest" ([`DIAGNOSE.md`](DIAGNOSE.md)); im Lauf-Ordner stehen in `hook_mst2-eu-rgi.log` und `hook_mst2-eu-stage-events.log` Zeilen `PROTECTION TRIPPED: …` (beim Abschalten der Haken auf Stufe X zusätzlich in `protokoll_ap.txt`) und in `journal_boot.txt` die Phase `T` (`J1 T …`).
   **Was dann zu tun ist:** nichts löschen, den ganzen Ordner `mst2d-carplay-aid` zurückschicken und melden, wie viele kurze Starts vorher waren; wieder einschalten nur durch Neuinstallation oder die Datei `mst2-eu-rearm` ([`SCHUTZ.md`](SCHUTZ.md), Abschnitt „Wieder scharf schalten"; mit echter Karte im Auto noch nie gesehen).
3. **Zuerst ohne iPhone (ab beta.12, entscheidender Test):** nach der Installation neu starten, **kein iPhone** anschließen und bei laufendem Motor
   **mindestens 12 Minuten** warten. Setzt sich das Radio zurück (blauer „EMERGENCY UPDATE"-Bildschirm)? Wann? Dann nicht weitermachen, sondern Zeit notieren und Logs sichern.
   Hintergrund: [`INTEGRITAET.md`](INTEGRITAET.md).
   **Mitschnitt (ab beta.13, weiterhin ohne iPhone):** die Navigation des Radios starten (beliebiges Ziel, Führung beginnen, das Auto muss nicht fahren),
   das Kombi auf die Kartenansicht stellen und sie **mindestens 6 Minuten** zeigen, dabei einmal kurz auf eine andere Ansicht und zurück. Danach in den Lauf-Ordnern
   auf der Karte nachsehen, ob `hook_mst2-eu-factory-ts.log` da ist (Textdatei, nur Kopfdaten, **keine Bilddaten**; [`MITSCHNITT.md`](MITSCHNITT.md)).
   Zeigt das Kombi keine Karte der Werksnavigation, das im Bericht vermerken.
4. Nur wenn das Radio stabil blieb, testen (nur im Stand): Gerät startet normal? Radio/Medien weiterhin in Ordnung? iPhone anschließen, CarPlay starten,
   Navigation starten: erscheinen Pfeile, Distanz, Straße, Ankunftszeit und Spuren im Kombi? Ändert sich die Kartenansicht
   im Kombi? Navigation beenden und iPhone trennen: kommt die Werkskarte zurück? Wiederverbinden und einen Zündungswechsel wiederholen.
   **Test E (ab beta.15, nur wenn B und C stabil blieben):** zuerst die **eigene Navigation des Radios** mit Ziel und Kartenansicht im Kombi starten, dann das iPhone anschließen, in Apple Karten eine Route starten und das Kombi 5 Minuten beobachten (Werkskarte, Karte vom iPhone, schwarz, eingefroren oder Neustart?). Hintergrund: [`VIDEOPROFIL.md`](VIDEOPROFIL.md).
   **Test F (ab beta.17, nur wenn ein Bild vom iPhone im Kombi erscheint):** Bildqualität bei längerer Fahrt. Mit laufender Karte **mindestens 30 Minuten fahren** (geht das nicht, im Stand laufen lassen und das im Bericht vermerken) und auf Blöcke, Streifen, Einfrieren, Grünstich, Ruckeln oder ein Bild achten, das hinter dem Telefon herhinkt. Dazu **mindestens 3 Anschluss-Zyklen** (iPhone abziehen und wieder anstecken; in beta.17 wechselte jeder Anschluss die Beschreibung der zweiten Anzeige C → B → A, ab beta.18 gibt es keinen Wechsel mehr). Fehler **fotografieren oder filmen** und die Minute des Laufs notieren. Hintergrund: [`BILDQUALITAET.md`](BILDQUALITAET.md).
   **Test G (ab beta.18, die Stufen der CarPlay-Haken; nach der Installation, vor Test E und F):** die Haken liefen in beta.18 bis beta.21 zuerst auf **Stufe 0** (sie beobachten nur) und stiegen nur nach **guten Verbindungen**; **seit beta.22 beginnt eine frische Installation auf Stufe 3** (alle Eingriffe von der ersten Verbindung an). Die Stufen sind in den Fahrzeugläufen beta.18 bis beta.24 gelaufen (hoch und herunter), **Stufe X und das Wiederscharfschalten nicht** ([`SCHUTZ.md`](SCHUTZ.md)). iPhone anschließen, CarPlay starten und die Verbindung **mindestens 1 Minute** halten (ab 15 s zählt sie als gut), dann abziehen und wieder anstecken, **mindestens 4 Verbindungen nacheinander**. **Nicht in den ersten 15 Sekunden abziehen:** kurze Verbindungen zählen als Fehlschläge (ein Kabelwackler zählt genauso), **zwei hintereinander senken die Stufe um eine**; die gesenkte Stufe bleibt dann die Obergrenze, bis neu installiert wird oder die Datei `mst2-eu-rearm` gelaufen ist, und erst nach acht schlechten Verbindungen in Folge (von Stufe 3 aus gerechnet) sind die Haken ganz aus (Stufe X, siehe [`SCHUTZ.md`](SCHUTZ.md)). Nach jeder Verbindung kurz notieren: erschien CarPlay auf dem Radio, kam etwas ins Kombi (Karte, schwarz, unverändert), brach die Verbindung ab (Meldung „App-Connect: Die Verbindung wurde abgebrochen")? Karte 1 bleibt bis zum Ende im Radio; danach den ganzen Ordner `mst2d-carplay-aid` zurückschicken (er enthält jetzt auch Journal und Protokolle der Haken und gegebenenfalls Absturzdateien).
   **Test H (ab beta.25, native Pfeile; nur wenn Test G keine Auffälligkeit zeigte):** ein eigener Fahrtest mit Apple Karten, bei dem **Fotos mit lesbarer Uhrzeit des Kombis** gemacht werden; Ablauf (erst 60 s ohne Route, dann Route starten, 40 s stehen, fahren, falsch abbiegen, Route beenden, iPhone abziehen) und Entscheidungstabelle F1 bis F5: [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md), Abschnitt „Fahrtest Pfeile“, und [`PFEILE.md`](PFEILE.md). Zurückschicken: den **ganzen** Ordner `mst2d-carplay-aid` (darin die Spuren `hook_mst2-eu-rgi.trace` und `hook_mst2-eu-hmi.trace`, nur Zahlen) und die Fotos mit der Uhrzeit je Foto (vier Ziffern, so wie das Kombi sie zeigt). Die Karte erst **2 Minuten nach Zündung aus** ziehen. **Datenschutz vor dem Weitergeben:** der zurückgeschickte Ordner kann **Straßennamen und das Ziel der Fahrt** (Zustandsdatei `hook_mst2-eu-rgi.state`) sowie **Positionsmeldungen des iPhones** (Protokoll des iAP2-Treibers, `shm_iap2.log`) enthalten; vor dem Weitergeben prüfen oder diese Dateien weglassen.
5. Deinstallieren: `ksh uninstall.sh` – entfernt alles vom Gerät; die Sicherungen auf der SD-Karte bleiben.
   **Auch vor jedem Radio-Update die Deinstallationskarte laufen lassen** [Vermutung, nicht geprüft]: ein Update, das nur die Apps-Partition ersetzt und die Startdatei `/etc/procman_core.cfg` stehen lässt, würde diese auf Bibliotheken zeigen lassen, die dann fehlen; ein Boot-Schutz greift dort nicht, weil unser Code gar nicht erst läuft ([`SCHUTZ.md`](SCHUTZ.md), Abschnitt „Grenzen").

## Was wir wissen möchten (bitte genau)

**Wenn etwas schiefgeht: Wir brauchen die Logs!** Nichts löschen, nichts aufräumen. Bei der SD-Karten-Version den ganzen Ordner
`mst2d-carplay-aid/sd_lauf<Nr>_<Kennung>/` sichern (Protokoll, Ablaufspur, Zustand vorher/nachher, Siegel, Sicherungen), beim Installer von Hand
die komplette Ausgabe. Kurz beschreiben, was du gemacht hast und was passiert ist. Ohne Logs können wir den Fehler nicht finden.

- Fahrzeug, Baujahr, Kombi-Generation (AID 1: 12,3″/1440×540 oder AID 2: 10,25″/1280×480), Teilenummern von Radio und Kombi (mit Index-Buchstaben), beim Kombi zusätzlich Software- und Hardwarestand aus Modul 17 (VCDS/OBD), Zug und MU. Keine Seriennummern, keine Fahrgestellnummer.
- Ein Foto des Kombis bei laufender Navigation (Lage, Größe und Schärfe des Kartenfensters; Schriftgrößen).
- iPhone-Modell, iOS-Version, Karten-App.
- Ergebnis für: Start, Führung im Kombi, Karte, Trennen, Wiederverbinden, Zündungswechsel.
- Ob die Deinstallation alles zurückgesetzt hat.
- Ab beta.15: die **ganzen** Lauf-Ordner zurückschicken; die Zähler (`hook_mst2-eu-stage-*.txt`) und das Ereignisprotokoll lesen wir mit `node tools/diagnose.cjs` aus ([`DIAGNOSE.md`](DIAGNOSE.md)). Bitte kurz festhalten, was das Kombi zeigte (Karte? schwarz? unverändert?), denn das sieht nur ein Mensch. Die Ordner enthalten außer Zahlen auch Kopien von Dateien des Radios, die Straßennamen und das Ziel der Route oder Positionsmeldungen des iPhones tragen können (Einzelheiten bei Test H): vor dem Weitergeben prüfen.
- Ab beta.18: wie viele Verbindungen es insgesamt waren und bei welcher CarPlay (oder etwas im Kombi) erschien oder abbrach; ob das Radio dazwischen neu startete; ob die Dateien `journal_ap.txt`, `protokoll_ap.txt` und gegebenenfalls `core_*` im Lauf-Ordner liegen (nichts löschen).
- Ab beta.17: bei Bildfehlern die Minute des Laufs, ein Foto oder Video und ob der Fehler von allein wieder verschwand (nach wenigen Sekunden, typisch für ein neues Schlüsselbild) oder blieb; in welchem Anschluss-Zyklus (1., 2., 3.) er auftrat. Ob die Karte nach dem Trennen des iPhones wieder die Werkskarte zeigte.
- Ab beta.14: ob der Installer wegen `/persistence` abbrach; ob das Projekt sich nach einem Start selbst abgeschaltet hat (in `hook_mst2-eu-rgi.log` Zeilen `guard boot: …`, dazu `journal_boot.txt` im Lauf-Ordner).
- Ab beta.25: ob der Schutz **ausgelöst** hat (erste Zeile „SCHUTZ AUSGELOEST …" in der Diagnose, Zeilen `PROTECTION TRIPPED: …` in `hook_mst2-eu-rgi.log`, `hook_mst2-eu-stage-events.log` und `protokoll_ap.txt`, Phase `T` in `journal_boot.txt`, Stufe `X` in `journal_ap.txt`) und wie viele kurze Starts oder Verbindungen davor lagen; ob die Datei `mst2-eu-rearm` benutzt wurde und was danach geschah.
- Ab beta.25 (Pfeile): was das Kombi bei der Route zeigte (Pfeil, Entfernung, Straßenzeile, Ankunftszeit; im Stand, vor und nach dem Abbiegen, an der Ampel, beim Falschabbiegen, nach Ende der Route, nach dem Abziehen des iPhones) und welche Karten-App lief; Fotos immer mit lesbarer Uhrzeit des Kombis.
- Logs (siehe oben) **ohne persönliche Daten** (zum Beispiel `sloginfo > /pfad/zur/karte/mst2-eu-carplay-maps.log`).

Teilweise Erfolge bitte genau melden: Pfeile ohne Karte, schwarze Karte, ein eingefrorenes Bild, ein Verbindungsabbruch oder
eine Boot-Schleife bezeichnen jeweils eine andere noch offene Grenze.

---

<a id="english"></a>

# Volunteer testers wanted

> **Important: this project is intended only for the unit `MST2_EU_VW_P0879D` (EU) and has only been partly verified in a vehicle (beta 4 and 6: installation and uninstall clean; with an iPhone connected the radio drops out after about 1.5 minutes – see [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md)). Please test on a bench first and do not connect an iPhone in a vehicle while the bug is open.**
> Anyone trying it does so at their own risk; it can cause a boot loop. For US units (`MST2_US_VW_P0867D`) please use the
> original: <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>.

We welcome **volunteer testers with exactly this unit**. Without tests in a vehicle everything here remains a draft.

> **State beta.31 (2026-12-25) – the simple way with two SD cards:** for testers without a console there are step-by-step instructions: [`tester/README_EN.txt`](tester/README_EN.txt) (checklist, install with card 1, tests A to F, uninstall with card 2) and the report form [`tester/REPORT_TEMPLATE.txt`](tester/REPORT_TEMPLATE.txt). Requirement: the radio is already unlocked with the MST2 activator by Congo & Duke (not part of this project), and the **original firmware is kept ready** in case nothing works any more. The card contents are built from this repository (see README, "Build").

## Requirements

1. A unit with the train **exactly** `MST2_EU_VW_P0879D` and MU `0879` (check the version screen). Other trains – including
   other EU trains – are refused by the installer. **In addition the cluster must be a first-generation Active Info Display (AID 1)**: 12.3 inch, 1440×540 pixels, fitted up to calendar week 47/2018.
   **Not suitable:** AID 2 / "Digital Cockpit Pro" (10.25 inch, 1280×480, from calendar week 48/2018 and facelift) **and the intermediate model 3G0 920 790 E** (from 2020, between AID 1 and AID 2; statement of the project owner). The installer cannot check this.
   Intended are the radio with part number **3Q0 035 864** (no index letter, or A, B, C) and the cluster **AID 1 5NA 920 791** (no index letter, or A, B); the index letters are an assumption of the project owner and not verified – please state yours in the report.
2. An **already working root shell** (serial console or Telnet) and a **recovery method you tried beforehand**. This project
   provides neither an unlock nor firmware.
3. A writable FAT32 SD card (the installer aborts if it is not writable), stable power, vehicle parked.
4. Your own backup of the original software.

## Procedure

**From beta.35, important for testers:** logs are written only when an (empty) file `mst2-eu-debug` lies in the top folder of the SD card and the card is inserted when the radio is switched on. Please create it for every test run; without it there is nothing to evaluate ([`SCHALTER.md`](SCHALTER.md)).

1. Check without changing anything: `ksh install.sh --check` (also reports whether the SD card is writable).
2. Install: `ksh install.sh`. The installer backs up every changed file on the unit **and** on the SD card and restores the
   originals itself on error. Reboot only after "Installation completed successfully".
   **From beta.14** the installer first checks that `/persistence` is writable (for the boot-loop protection, [`SCHUTZ.md`](SCHUTZ.md)). If it aborts there, **nothing** was changed: please report the output.
   The first boot afterwards is a **trial run**: if the radio does not stay up for at least 2 minutes during it, the installation switches itself off on the 3rd one (the radio then runs as without the project).
   So after installing, please do not switch on and off several times in quick succession; let the first boot run for at least 2 minutes.
   **For the driver, important:** after the installation **no more than two short starts** (each under 2 minutes) in a row; **before the next start let the radio run for at least 2 minutes** (then the start is confirmed, and afterwards the protection tolerates up to three short starts).
   The **third** short start (after a confirmation: the fourth) switches the project off **permanently**, **without anything being broken**: the radio then runs as without the project, and it stays that way until a reinstall or until the file `mst2-eu-rearm` has run ([`SCHUTZ.md`](SCHUTZ.md)).
   So far this has not occurred in any vehicle run (beta.18 to beta.24: the journal afterwards was always `J1 O 00`).
   **How to recognise it (from beta.25):** `node tools/diagnose.cjs <folder>` puts the section "Schutz" (protection) at the **start** of the report: its first row then reads "PROTECTION TRIPPED: all parts off" (boot protection) or "PROTECTION TRIPPED: CarPlay hooks off (level X), the other parts run" (level ladder), otherwise "Protection not tripped" ([`DIAGNOSE.md`](DIAGNOSE.md)); in the run folder `hook_mst2-eu-rgi.log` and `hook_mst2-eu-stage-events.log` hold lines `PROTECTION TRIPPED: …` (when the hooks are switched off at level X also `protokoll_ap.txt`) and `journal_boot.txt` the phase `T` (`J1 T …`).
   **What to do then:** delete nothing, send back the whole folder `mst2d-carplay-aid` and report how many short starts came before; switch it on again only by a reinstall or the file `mst2-eu-rearm` ([`SCHUTZ.md`](SCHUTZ.md), section "Re-arming"; never seen with a real card in a car).
3. **Without an iPhone first (from beta.12, the decisive test):** after the installation restart, connect **no iPhone** and, with the engine running,
   wait **at least 12 minutes**. Does the radio reset (blue "EMERGENCY UPDATE" screen)? When? If so, do not go on; note the time and save the logs.
   Background: [`INTEGRITAET.md`](INTEGRITAET.md).
   **Capture (from beta.13, still without an iPhone):** start the radio's own navigation (any destination, begin guidance; the car does not have to move),
   set the cluster to its map view and keep it there for **at least 6 minutes**, switching once briefly to another view and back. Afterwards look in the run folders
   on the card for `hook_mst2-eu-factory-ts.log` (text file, headers only, **no picture data**; [`MITSCHNITT.md`](MITSCHNITT.md)).
   If the cluster shows no map from the factory navigation, note that in the report.
4. Only if the radio stayed stable, test (parked only): does the unit start normally? Are radio/media still fine? Connect an iPhone, start CarPlay, start
   navigation: do arrows, distance, street, arrival time and lanes appear in the cluster? Does the cluster map change? End
   navigation and disconnect the iPhone: does the factory map return? Repeat reconnect and one ignition cycle.
   **Test E (from beta.15, only if B and C stayed stable):** first start the **radio's own navigation** with a destination and the map view in the cluster, then connect the iPhone, start a route in Apple Maps and watch the cluster for 5 minutes (factory map, map from the iPhone, black, frozen or restart?). Background: [`VIDEOPROFIL.md`](VIDEOPROFIL.md).
   **Test F (from beta.17, only if a picture from the iPhone appears in the cluster):** picture quality on longer drives. Drive **at least 30 minutes** with the map running (if that is not possible, let it run while parked and say so in the report) and watch for blocks, stripes, freezing, a green tint, stutter or a picture that lags behind the phone. Also **at least 3 connect cycles** (unplug the iPhone and plug it in again; in beta.17 every connect changed the description of the second display C → B → A, from beta.18 there is no rotation any more). **Photograph or film** errors and note the minute of the run. Background: [`BILDQUALITAET.md`](BILDQUALITAET.md).
   **Test G (from beta.18, the levels of the CarPlay hooks; after the installation, before tests E and F):** in beta.18 to beta.21 the hooks started at **level 0** (they only watch) and climbed only after **good connections**; **since beta.22 a fresh installation starts at level 3** (all interventions from the first connection on). The levels have run in the vehicle runs beta.18 to beta.24 (up and down), **level X and re-arming have not** ([`SCHUTZ.md`](SCHUTZ.md)). Connect the iPhone, start CarPlay and keep the connection up for **at least 1 minute** (from 15 s it counts as good), then unplug and plug in again, **at least 4 connections in a row**. **Do not unplug within the first 15 seconds:** short connections count as failures (a cable wobble counts the same), **two in a row lower the level by one**; the lowered level then stays the ceiling until a reinstall or until the file `mst2-eu-rearm` has run, and only after eight bad connections in a row (counted from level 3) are the hooks fully off (level X, see [`SCHUTZ.md`](SCHUTZ.md)). After every connection note briefly: did CarPlay appear on the radio, did anything reach the cluster (map, black, unchanged), did the connection break off (message "App-Connect: the connection was aborted")? Card 1 stays in the radio until the end; then send back the whole folder `mst2d-carplay-aid` (it now also holds the journal and logs of the hooks and, if any, crash files).
   **Test H (from beta.25, native arrows; only if test G showed nothing unusual):** a drive test of its own with Apple Maps, with **photos with the clock time of the cluster readable**; procedure (first 60 s without a route, then start the route, stand 40 s, drive, turn wrong, end the route, unplug the iPhone) and the decision table F1 to F5: [`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md), section "Drive test: arrows", and [`PFEILE.md`](PFEILE.md). Send back: the **whole** folder `mst2d-carplay-aid` (it holds the traces `hook_mst2-eu-rgi.trace` and `hook_mst2-eu-hmi.trace`, numbers only) and the photos with the time of each photo (four digits, as the cluster shows it). Pull the card only **2 minutes after ignition off**. **Privacy before passing it on:** the returned folder can hold **street names and the destination of the drive** (state file `hook_mst2-eu-rgi.state`) and **position messages of the iPhone** (log of the iAP2 driver, `shm_iap2.log`); check it before passing it on, or leave these files out.
5. Uninstall: `ksh uninstall.sh` – removes everything from the unit; the backups on the SD card stay.
   **Run the uninstall card before every radio update, too** [assumption, not checked]: an update that replaces only the apps partition and leaves the start file `/etc/procman_core.cfg` in place would leave that file pointing at libraries that are then missing; a boot protection does not act there because our code does not run at all ([`SCHUTZ.md`](SCHUTZ.md), section "Limits").

## What we would like to know (please be precise)

**If anything goes wrong: we need the logs!** Do not delete or tidy up anything. With the SD card version save the whole folder
`mst2d-carplay-aid/sd_lauf<no>_<ID>/` (log, trace, state before/after, seal, backups); with the installer run by hand, the complete output.
Briefly describe what you did and what happened. Without logs we cannot find the error.

- Vehicle, model year, cluster generation (AID 1: 12.3″/1440×540 or AID 2: 10.25″/1280×480), part numbers of radio and cluster (with index letters), for the cluster also software and hardware version from module 17 (VCDS/OBD), train and MU. No serial numbers, no VIN.
- A photo of the cluster while navigation is running (position, size and sharpness of the map window; font sizes).
- iPhone model, iOS version, map app.
- Result for: boot, guidance in the cluster, map, disconnect, reconnect, ignition cycle.
- Whether uninstall restored everything.
- From beta.15: send back the **whole** run folders; we read the counters (`hook_mst2-eu-stage-*.txt`) and the event log with `node tools/diagnose.cjs` ([`DIAGNOSE.md`](DIAGNOSE.md)). Please note briefly what the cluster showed (map? black? unchanged?), because only a person sees that. Besides numbers the folders hold copies of files of the radio that can carry street names and the destination of the route or position messages of the iPhone (details at test H): check them before passing them on.
- From beta.18: how many connections there were in total and on which one CarPlay (or anything in the cluster) appeared or broke off; whether the radio restarted in between; whether the files `journal_ap.txt`, `protokoll_ap.txt` and, if any, `core_*` are in the run folder (delete nothing).
- From beta.17: for picture errors, the minute of the run, a photo or video and whether the error went away by itself (after a few seconds, typical for a new key frame) or stayed; in which connect cycle (1st, 2nd, 3rd) it occurred. Whether the factory map came back after the iPhone was disconnected.
- From beta.14: whether the installer aborted because of `/persistence`; whether the project switched itself off after a boot (lines `guard boot: …` in `hook_mst2-eu-rgi.log`, plus `journal_boot.txt` in the run folder).
- From beta.25: whether the protection has **tripped** (first row "PROTECTION TRIPPED …" in the diagnosis, lines `PROTECTION TRIPPED: …` in `hook_mst2-eu-rgi.log`, `hook_mst2-eu-stage-events.log` and `protokoll_ap.txt`, phase `T` in `journal_boot.txt`, level `X` in `journal_ap.txt`) and how many short starts or connections came before; whether the file `mst2-eu-rearm` was used and what happened afterwards.
- From beta.25 (arrows): what the cluster showed during the route (arrow, distance, street line, arrival time; standing, before and after the turn, at the traffic light, when turning wrong, after the end of the route, after unplugging the iPhone) and which map app ran; photos always with the clock time of the cluster readable.
- Logs (see above) **without personal data** (for example `sloginfo > /path/to/card/mst2-eu-carplay-maps.log`).

Please report partial successes precisely: arrows without a map, a black map, one frozen frame, a disconnect or a boot loop
each identify a different remaining boundary.
