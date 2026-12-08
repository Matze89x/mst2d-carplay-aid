# Änderungsverlauf / Changelog

**Deutsch zuerst – English version below: [English](#english).**

Ehrlicher Stand: **Im Fahrzeug erprobt sind Beta 4 und Beta 6 (früher Ausfall mit iPhone) sowie beta.15, beta.16 und beta.17 bei einem Fernprüfer**: Installation, Boot-Schutz, Zähler-Dateien, Mitschnitt des Werksstroms und
Deinstallation arbeiten im Radio, das Radio blieb auch mit iPhone stabil. In beta.17 saßen die CarPlay-Haken zum ersten Mal, danach **brach die CarPlay-Verbindung ab** (Ursache nicht belegt). **Nicht** gelungen ist bisher, dass die iPhone-Karte im Kombi erscheint,
siehe [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md). Alles, was **neu** in beta.18 ist, ist **nur am Computer geprüft** (Host-Tests, Nachbau des Dateibaums) und in keinem Radio gelaufen. Die Versionsnummern folgen den Git-Markierungen `v0.1.0-beta.N`.

## beta.18 – 2026-12-08 – Auswertung des dritten Radiotests (beta.17): Werks-CarPlay zuerst, Stufen mit dauerhaftem Journal, Beweise überstehen den Neustart
- **Befund aus dem Radiotest mit beta.17** (Fernprüfer, `MST2_EU_VW_P0879D` MU 0879, 12,3"-Kombi) [gemessen, wo nicht anders gekennzeichnet]: Installation und Deinstallation sauber, Boot-Schutz bestätigt, die eigene Navigation des Radios zeigte die Karte im Kombi [Angabe]. **Alle vier CarPlay-Haken saßen** (über den GOT-Eintrag, Maske 15, ohne Code-Patch; in beta.16 war der Einbau gescheitert).
  Mit iPhone meldete das Radio „Verbindung über Apple CarPlay", dann „App-Connect: Die Verbindung wurde abgebrochen"; **CarPlay erschien nicht, das Kombi blieb leer** [Video, Angabe]. **Warum, ist nicht belegt:** der Dauer-Logger der Karte 1 endete nach etwa 35 s, und die Zähler und das Ereignisprotokoll lagen im Arbeitsspeicher und waren beim nächsten Start weg.
  Es war der **erste Lauf des CarPlay-Verhaltens überhaupt** (in beta.15 und beta.16 liefen die Haken nie). Vermutungen, alle ungeprüft: die geänderte Antwort auf `/info` (Schema C ersetzte die ganze Merkmalsliste), ein Fehler im Haken, die zusätzlichen Haken oder der Sender 0x5200, etwas Äußeres. Einzelheiten: [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md).
- **Regel: das Werks-CarPlay geht immer zuerst.** Der Eingriff wird in **Stufen** zugeschaltet (`dcc_ap.h`, `airplay_hook.c`): **0** = Haken eingebaut, aber nur Beobachten (jede Antwort bleibt die des Werks, es wird nur gezählt); **1** = Schema A für die zweite Anzeige (Strom 111, `showUI`, `forceKeyFrame`); **2** = Stufe 1 und der Sender der Start-Nachricht 0x5200;
  **3** = Stufe 2 und die Karten-Optionen in der Anforderung (`showETA`, `showSpeedLimit`, `maneuverLayout`); **X** = Haken nicht eingebaut (Zustand wie beta.16). **Eine frische Installation beginnt bei Stufe 0.**
- **Ein Versuch ist eine Verbindung des Telefons** (vom ersten `/info` oder `SETUP` bis zum Abbau der Sitzung). Hielt sie mindestens 15 s, gilt sie als gut: die Fehlpunkte werden gelöscht, die **nächste** Verbindung läuft eine Stufe höher (bis Stufe 3). Endete sie früher, oder findet der nächste Start des Prozesses einen „offenen" Versuch (Absturz, Reset, Strom weg), gibt das einen Fehlpunkt;
  **zwei Fehlpunkte in Folge** nehmen die Stufe zurück (0 → X), und diese Stufe ist die neue Obergrenze. Eine Stufe gilt immer erst für die nächste Verbindung. Bei einem Fehler kostet das höchstens zwei abgebrochene Verbindungen, danach läuft das Werks-CarPlay.
- **Dauerhaftes Journal und Protokoll:** `/persistence/mst2-eu-ap.dat` (19 Byte Text mit 16-Bit-Prüfwert, geschrieben mit `fsync` und Rücklesen; das Journal sagt „offen", **bevor** eine Antwort verändert wird) und `/persistence/mst2-eu-ap.log` (Zeilen `s<Starts> t=<ms> L<Stufe> Text [Zahl]`, höchstens 12 000 Byte je Datei, ab 6 000 Byte beim Prozessstart nach `.log.1` gedreht, wichtige Zeilen mit `fsync`).
  **Ohne lesbares und beschreibbares Journal beim Start werden die Haken gar nicht eingebaut** (Protokollzeile „the attempt journal cannot be read and written"; `hook_resolve_code` 9, bei „aus" 8). Der Wächter-Faden (eine Sekunde Takt) entsteht erst bei der ersten Verbindung, nicht im Startcode.
- **Schema A ist fest** (an die Werkliste angehängt, statt sie zu ersetzen), der Wechsel C → B → A entfällt. **Höchstens 25 Bilder je Sekunde** für die zweite Anzeige in allen Schemata (vorher 30 in A und C).
- **Beweise überstehen den Neustart** (SD-Logger, nur Lesen und Kopieren): Journal und Protokolle als `journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt` und die **Absturzdateien aus `/persistence/coredumps`** (`core_<N>_<Name>`, Hinweise in `abstuerze.txt`; Grenzen 16 MB je Datei, 64 MB gesamt, 20 Dateien; doppelte werden erkannt).
  Die Deinstallationskarte sichert Journal und Protokolle vorher auf der Karte (Ordner `dauerhaft`), bevor sie sie entfernt; Absturzdateien löscht kein Teil dieses Projekts. Der Installer entfernt ein altes Stufen-Journal (das Protokoll bleibt), der Deinstaller Journal und Protokolle, `mst2-eu-rearm` setzt die Stufen zurück.
- **Diagnose** (`tools/diagnose.cjs`): neue Zeile „Stufen der CarPlay-Haken (Journal)" (Stufe, Obergrenze, Fehlpunkte, Starts, gute, schlechte und offene Versuche, Dauer der letzten Verbindung), neue Gründe für „Haken nicht eingebaut" (Journal sagt aus / Journal nicht brauchbar), neue Zähler `ap_*` und `cluster_max_fps`.
- **Weitere Möglichkeiten gefunden:** beim Auswerten haben wir weitere Möglichkeiten gefunden, die Anzeige im Kombi zu verbessern. Sie sind **nicht** in beta.18; sie kommen später und schrittweise, erst wenn die Stufen im Radio halten.
- Geprüft **nur am Rechner:** Host-Tests von Journal, Protokoll und Verbindungslogik (107 Prüfungen: vier feste Vektoren, jede einzelne Bytefälschung an allen 19 Stellen, Längen 0 bis 22, Stufenleiter, Fehlpunkte, offene Versuche, Zeitüberlauf, Drehung und Grenzen des Protokolls, Dateisystem-Ausfälle), dazu unverändert Haken (112), Steuerung (68), Beschreibungen (49), Ziel-Test (18) und Videoteil (71, 7 ohne Uhr);
  103 Node-Tests (davon 38 der Diagnose, mit denselben Vektoren), Übersetzung für ARM mit `-Werror` und Prüfung der eingeführten Symbole, Probeläufe des Installers (LIMITED 0/1) und der SD-Karten (mksh und dash, drei Umgebungen: Wieder-scharf-schalten, Logger, byteweise Kopie der Absturzdatei, Deinstallationsarchiv).
  **Nicht im Radio:** das gesamte beta.18-Verhalten: ob das Journal im Prozess `airplay` so geschrieben und gelesen wird, ob die Stufen sich wie geplant bewegen, ob Stufe 0 wirklich nichts ändert, ob Schema A und die Optionen das iPhone nicht stören und ob ein Bild im Kombi erscheint. Ein Absturz beim ersten Aufruf eines Hakens lässt sich am Rechner nicht ausschließen.
- Alles andere wie beta.17 (Standard-Videodatei), beta.14 (Boot-Schleifen-Schutz) und beta.12 (CRC-neutrale Installation).

## beta.17 – 2026-12-08 – Auswertung des zweiten Radiotests (beta.16): Haken über den GOT-Eintrag, drei Beschreibungen (Schema C), Karten-Anforderung, Schutz vor Bildfehlern
- **Befund aus dem Radiotest mit beta.16** (Fernprüfer, `MST2_EU_VW_P0879D` MU 0879, 12,3"-Kombi) [gemessen]: Radio stabil, Boot-Schutz und Diagnosedateien wie bei beta.15, Deinstallation sauber, das Ziel der eigenen Navigation des Radios erscheint im Kombi.
  Mit iPhone (CarPlay mit Apple Karten, aktive Route am Radio sichtbar) blieb das **Kombi unverändert**. Grund: **der CarPlay-Haken wurde wieder nicht eingebaut** (`hook_enabled=0`, „a hook could not be installed (function start differs)"),
  obwohl die Prüfung des Ziels jetzt bestand (`hook_resolve_via=1`, `hook_resolve_code=0`) und unser Abfänger des Sitzungsschlüssels im Radio arbeitete („session master key captured"). Das Video des Testers (mp4) war nicht lesbar.
  Warum der Einbau scheiterte, ist **nicht gemessen** [Schluss aus dem Code]: der Code-Patch aus beta.15/16 verlangte Speicher, der zugleich schreibbar und ausführbar ist (RWX), rundete den Bereich für `msync` nicht auf Seiten, und der Sprung für `Setup` hätte ein falsches Literal geladen (Wort bei 0x17548, ein Sprungbefehl, statt 0x1754c = 0x10c28).
- **Einbau der Haken in zwei Schichten** (`got_hook.c`, `runtime_hook.c`, `airplay_hook.c`): **Schicht 1** schreibt nur den **GOT-Eintrag** des Sprungstücks (PLT) der Funktion: reine Daten, keine Rechte auf Bibliothekscode nötig. Gültig, weil in `libAirPlay.so` (P0879D, SDK 210.81)
  alle Aufrufe von `/info`, `Setup` und `TearDown` über dieses Sprungstück laufen (an der Firmware-Datei geprüft: alle Sprünge, Literale, PC-relativen Adressbildungen und dynamischen Verschiebungen). Vor dem einen Schreiben werden die drei Befehlswörter des Sprungstücks, das Ziel des Stücks und der Inhalt des Eintrags geprüft.
  **Schicht 2** (Code-Patch) wird nur für einen Haken versucht, den Schicht 1 abgelehnt hat: jetzt **ohne RWX** (schreibbar füllen, dann ausführbar schalten; bei verweigertem Schreibrecht ersetzt eine private Kopie der Seite die Seite am selben Ort) und mit dem richtigen Literal. `/info` und `Setup` sind zwingend, `TearDown` räumt nur auf.
  Jeder Schritt beider Schichten hinterlässt Zahlen mit `errno` (`hook_got_step_*`, `hook_patch_step_*`, …) und **vor** jedem Schritt eine Ereigniszeile, damit ein Absturz zeigt, wo er geschah.
- **Drei Beschreibungen der zweiten Anzeige (Schema A, B, C):** neu ist **Schema C** nach dem Vorbild eines Projekts, das mit iOS 27.2 nachgewiesen ist (`altScreenSuggestUIURLs`, echte `false`-Werte für `drawUIOutsideSafeArea` und `viewAreaTransitionControl`, `enabledFeatures` im Wurzelwörterbuch, Kopie des Werks-Displays ohne acht Schlüssel; Fläche 1010 × 376, 30 Bilder/s).
  Die Auswahl wechselt bei jedem Anschluss (C → B → A), solange das Telefon den Strom 111 nicht verlangt; hat es ihn nach einem Schema verlangt, bleibt dieses. Von Hand wählbar über die RAM-Datei `/dev/shmem/mst2-eu-rgi-infoschema` (`a`, `b`, `c`; nur per Telnet).
- **`SETUP` und `TearDown` mit Strom 111:** `SETUP` geht unverändert an das Werk, die Antwort wird danach ergänzt. Das Werk kennt Strom 111 beim Abbau nicht: ein `TearDown` nur mit 111 wird nicht weitergereicht, ein gemischter ohne 111.
- **Karten-Anforderung** (`altctl.c`, nur die Entscheidungen sind eigener Code, getrennt testbar): ein Faden **nach** dem Aufbau der Sitzung (nicht im Startcode, Regel aus beta.14) sendet `showUI` mit der Adresse der Karte (`maps:/car/instrumentcluster`; bei Schema A/B `…/map`; RAM-Datei `/dev/shmem/mst2-eu-rgi-url`: `b`, `m`, `c`)
  und danach `forceKeyFrame` über `AirPlayReceiverSessionSendCommand` des CarPlay-Programms, mit Wiederholung und Obergrenze.
- **`PlatformControl` (vierter Haken, nur GOT):** `suggestUI` des Telefons wird, solange Strom 111 läuft, mit Erfolg beantwortet (das Werk antwortet sonst mit einem Fehler).
- **Diagnose** (`tools/diagnose.cjs`, `docs/DIAGNOSE.md`): zeigt je Haken die Schritte beider Schichten, die Schemata, `showUI`/`forceKeyFrame` und `PlatformControl`. **Fehler behoben:** aus dem echten Mitschnitt des Testers (das Werk schreibt jedes TS-Paket in zwei Teilen) erzeugte `--write-conf`
  Unsinnszahlen („0 Pakete", „1 ms"), die der Parser des Radios abgelehnt hätte; jetzt entstehen daraus nur PIDs, Beschreibung und Tabellen, und jede Zahl wird gegen die Grenzen des Parsers geprüft.
- **Zweite Videodatei zum Ausprobieren** (`OPTIONAL_ALT_TS_CONF/mst2-eu-ts.conf` im Paket, nur auf Anweisung; `--variant tetesh`): Takt wie bei einem verwandten, im Auto laufenden Projekt (34 Pakete je 13 ms, Vorlauf 840 ms, PAT/PMT etwa je Bild).
  Die PAT- und PMT-Abschnitte aus dem Mitschnitt des Testers sind **byteweise gleich** den Tabellen dieses Projekts [am Rechner nachgerechnet]. Die Standarddatei auf Karte 1 bleibt die werksnahe (26 Pakete je 13 ms, Vorlauf 0). Einzelheiten: [`docs/VIDEOPROFIL.md`](docs/VIDEOPROFIL.md).
- **Schutz vor Bildfehlern bei längerer Fahrt** (Anlass: Berichte von Nutzern über Artefakte, falsche Bildrate und Bild-Synchronisation; ausführlich und ehrlich: [`docs/BILDQUALITAET.md`](docs/BILDQUALITAET.md)): zwischen zwei Schlüsselbildern rechnet jedes Bild auf dem vorigen auf; geht eines verloren, bleibt der Fehler im Bild stehen, bis ein neues Schlüsselbild kommt.
  Der **Bildspeicher** zwischen CarPlay-Teil und Videoteil (`/dev/shmem/mst2_eu_alt111`) ist jetzt **Version 2**: Kapazität 250 000 Byte, Zähler +2 je Veröffentlichung, ein Sprung über 2 bedeutet „Veröffentlichung verloren". Der Videoteil gibt die Folgebilder dann nicht weiter (das letzte gute Bild bleibt stehen), schreibt den Grund durch den Speicher zurück (1 Sprung, 2 Überlauf, 4 Warten, 8 kein Schlüsselbild),
  und der CarPlay-Teil fordert ein Schlüsselbild an (`forceKeyFrame`): eine Episode je Verlust, erste Anforderung sofort, Wiederholung nach 1, 2, 4, 8 s (Obergrenze 8 s), höchstens 12 Versuche, mindestens 500 ms zwischen zwei Episoden; beendet, wenn ein neues Schlüsselbild veröffentlicht wird. Kommt 5 s lang keines, bekommt das Werk die Karte zurück (`stop_no_key_frame`).
  **Überlauf der Warteschlange:** das Bild in Arbeit wird zu Ende geschrieben (kein halb abgeschnittenes PES-Paket) und das Schlüsselbild neu eingereiht. **Zu große Bilder** (über 250 000 Byte) werden verworfen, gezählt, und ein Schlüsselbild wird angefordert. Wirkung im Radio: **ungeprüft**; drahtlose Adapter ignorieren `forceKeyFrame` teils.
- **Zähler für die Bildqualität** (neue Zahlen in den Stufen-Dateien von CarPlay-Teil und Videoteil): Fenster zu einer Sekunde (Bilder je Fenster, Kilobyte), größte Lücke zwischen Bildern und Zahl der Lücken über 100/250/1000 ms, Abstand der Schlüsselbilder, Verlustereignisse und ihre Gründe, Bildtypen (P/B/I) aus dem ersten Slice-Kopf, größtes Bild, abgewiesene Pakete, Konfigurationswechsel;
  das Ereignisprotokoll nennt die Videokonfiguration (avcC mit SPS/PPS) des iPhones. **Auswertung am Rechner:** `tools/h264probe.cjs` liest SPS/PPS (Profil, Stufe, Größe, Bildrate aus der VUI, B-Bilder, CABAC; mit echten x264-Beispieldateien und `ffprobe` gegengeprüft) und `tools/diagnose.cjs` bewertet in den Schritten q1 bis q11, ob der Strom des iPhones in den Kanal zum Kombi passt (Datenmenge gegen Kapazität),
  ob etwas verloren und wieder gut gemacht wurde und wie lange der Lauf überhaupt etwas aussagt. **PASS heißt: die Zähler fanden nichts; nicht: das Kombi zeigt ein sauberes Bild** (das sieht nur ein Mensch). Offen und **nicht gebaut** (nur beschrieben): `mapsRefreshRate` über die Identifikation des Radios (der Parameter 34 fehlt dort), regelmäßige Schlüsselbilder, Neukodierung wie beim verwandten Projekt.
- Geprüft **nur am Rechner:** Host-Tests des Hakens (112 Prüfungen, auch gegen die echte `libAirPlay.so` der Firmware: Sprungstück, Eintrag, Prolog, `SendCommand`), der Steuerung mit Wiedereinstieg (68), der Beschreibungen A/B/C (49), des Ziel-Tests (18) und des Videoteils im NavigationServer (71 Prüfungen, 7 ohne Uhr; mit Verlust, Wiedereinstieg und Überlauf),
  10 Prüfprogramme der Videobausteine (darunter ein Stresstest des Bildspeichers), 98 Node-Tests (davon 35 der Diagnose, mit C-Parser, und 22 der H.264-Leseroutine), die Übersetzung für ARM mit `-Werror` und die Prüfung der eingeführten Symbole (`verify.sh`: neu `__get_errno_ptr` für das `errno` der Schritte und `dlopen` im Haken-Teil; beide importieren auch die Werksbibliotheken aus `libc.so.3`), Probeläufe von Installer und Karten.
  **Nicht im Radio:** ob GOT-Schreibrecht erlaubt ist, ob das Telefon den Strom 111 verlangt, ob `showUI`/`forceKeyFrame` ankommen, ob das iPhone Schlüsselbilder auf Anforderung liefert, ob das Kombi `5NA 920 791 B` Bilder annimmt und ob das Bild bei längerer Fahrt sauber bleibt.
- Alles andere wie beta.16 (Standard-Videodatei), beta.14 (Boot-Schleifen-Schutz) und beta.12 (CRC-neutrale Installation).

## beta.16 – 2026-12-07 – Auswertung des ersten Radiotests (beta.15), CarPlay-Haken und werksnaher Strom
- **Befund aus dem ersten echten Radiotest** (Fernprüfer, `MST2_EU_VW_P0879D` MU 0879, Aktivator vorher installiert): Radio in allen Tests stabil (auch mit iPhone), Boot-Schutz und Zähler-Dateien funktionierten, Deinstallation sauber,
  Mitschnitt des Werksstroms vorhanden. **Erster Fehlschritt: der CarPlay-Haken wurde nicht eingebaut** (`hook_enabled=0`, „does not match the target"), also kam kein iPhone-Bild beim Videoteil an.
- **CarPlay-Haken (`airplay_hook.c`, `airplay_target.c`):** die Prüfung nennt jetzt den **Grund** (Code 1 Symbol noch nicht sichtbar, 2 Symbol fehlt, 3 andere Adresse mit Abstand, 4 Befehlswörter anders mit den gefundenen Wörtern,
  5 Schlüsselfunktion, 6 CoreFoundation-Symbol fehlt mit Nummer) in `hook_resolve_*`, `hook_cf_missing`, `hook_attempts` und im Ereignisprotokoll. Die Suche nach den Funktionen geht jetzt **in drei Wegen** (global, dann über den Griff des Hauptprogramms, dann über die benannte Bibliothek `libAirPlaySupport.so`; `hook_resolve_via` nennt den Weg). Vorher prüft der Teil, ob er im richtigen Programm läuft (sonst still beenden). **Kein Faden** im Startcode (Regel aus beta.14). Ungeprüft im Radio, ob die Suche der Grund war.
- **Werksnaher Strom aus dem Mitschnitt:** neue Voreinstellungsdatei `mst2-eu-ts.conf` in der Karte: Takt 26 Pakete je 13 ms (≈ 3 Mbit/s wie das Werk), **Vorlauf 0** (PTS ≈ Takt wie beim Werk), PAT/PMT **byteweise vom Werk** (mit Beschreibungen 0x2a und 0x28).
  PIDs 0 / 0x10 / 0x1000 / 0x11 sind vom Werk bestätigt. Bild im Werk: 800 × 480, Baseline, Level 3.1.
- Geprüft **nur am Rechner:** neuer Host-Test `native/delphi-qnx/test/airplay_target_host.c` (18 Prüfungen mit nachgebautem `dlopen`/`dlsym`: Grund für jeden Fehlschlag, Wege 1 bis 3), Parser der Einstellungsdatei akzeptiert die Datei (13 Schlüssel, Tabellen vorhanden); die Übersetzung für ARM mit `-Werror`
  (nur Syntaxprüfung der geänderten Dateien).
- **Nicht** in beta.16: Schlüsselbild-Anforderung beim iPhone, Anpassung der Bildgröße.

## beta.15 – 2026-12-03 – klare Diagnose und werksnaher Videostrom
- **Diagnose:** jeder Teil zählt, wie weit die Kette gekommen ist, und schreibt die Zähler in `/dev/shmem/mst2-eu-stage-<teil>.txt` (CarPlay-Teil, Videoteil, RGI-Teil, HMI-Bündel) plus ein gemeinsames Ereignisprotokoll
  `mst2-eu-stage-events.log`; der Dauer-Logger kopiert sie mit. Das neue Werkzeug `tools/diagnose.cjs` liest die zurückgebrachten Ordner und nennt **den ersten Schritt, der nicht geklappt hat**
  (PASS/FAIL/UNKNOWN je Schritt, Hinweis zum Fehlschritt, Neustart des Radios erkannt). Nur Zahlen und feste Wörter, keine Bilddaten oder Namen. Einzelheiten: [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md).
- **Videostrom wie der des Werks (Profil W, Voreinstellung):** getakteter Strom mit konstanter Rate (alle 13 ms ein Block zu 34 Paketen mit Taktpaket, Leerpaketen und PAT/PMT im ersten Block), eigene Takt-PID, PTS/DTS aus der Ankunft
  der Bilder. Der frühere Strom bleibt als **Profil U**. Ohne lesbare Uhr, bei Überlauf oder 2 s ohne Bild gibt der Videoteil die Karte an das Werk zurück; jeder Abbruch hat einen gezählten Grund.
- **Einstellungsdatei `mst2-eu-ts.conf`** auf der Karte: stellt Profil und alle Zahlen um, ohne neuen Bau; ein Fehler lehnt die ganze Datei ab. `diagnose.cjs` leitet die Zahlen aus dem Mitschnitt des Werksstroms (Test D) ab und schreibt die Datei
  (`--write-conf`). Einzelheiten: [`docs/VIDEOPROFIL.md`](docs/VIDEOPROFIL.md).
- Geprüft **nur am Rechner**: 306 Prüfungen des Stroms (ASAN/UBSAN, `ffprobe`), der Videoteil selbst im Host-Test mit nachgebauter Uhr/`isoTX`/Speicher (47 Prüfungen, auch ohne Uhr), Parser der Einstellungsdatei, Java-Test, 59 Node-Tests, Probeläufe.
  **Nicht im Radio.** Ob das Kombi `5NA 920 791 B` den Strom annimmt, ist offen; die Schlüsselbild-Anforderung beim iPhone (`forceKeyFrame`) kommt erst mit beta.16.
- Alles andere wie beta.14 (Boot-Schleifen-Schutz), beta.13 (Mitschnitt) und beta.12 (CRC-neutrale Installation): im Fahrzeug weiterhin ungeprüft.

## beta.14 – 2026-12-03 – Schutz vor Boot-Schleifen und fremden Prozessen
- **Probelauf mit Journal:** eine 15-Byte-Datei `/persistence/mst2-eu-boot.dat` zählt Starts ohne Bestätigung; nach der Installation sind 2 erlaubt, der 3. schaltet alle Teile ab (danach bestätigt: 3 erlaubt,
  der 4. schaltet ab). Bestätigt ist ein Start, wenn der HMI-Teil oder der Videoteil 120 Sekunden am Stück läuft. Das Journal wird vor jeder Handlung der Teile geschrieben (`fsync`, Rücklesen).
  Ohne beschreibbaren Speicher läuft alles wie vorher; der Installer bricht dann vor jeder Änderung ab (Ausnahme: Datei `schutz-optional.txt` auf der Karte).
- **Nur im eigenen Prozess:** jeder Teil arbeitet nur in dem Programm, für das er gebaut ist (Symbolprüfung per `dlsym`, gegen alle 397 Dateien der Firmware geprüft); Kindprozesse mit geerbtem `LD_PRELOAD` bleiben unberührt.
  Ausweg: Datei `mst2-eu-any-process` auf der Karte.
- Wieder scharf schalten: neu installieren oder Datei `mst2-eu-rearm` in `mst2d-carplay-aid/` der Karte. Die Installation und die Deinstallation entfernen das Journal; der Dauer-Logger sichert es als `journal_boot.txt`.
- Ausführlich mit allen Grenzen: [`docs/SCHUTZ.md`](docs/SCHUTZ.md). Geprüft **nur am Rechner** (Host-Tests mit nachgebautem Dateisystem, Java-Test, Probeläufe von Installer und SD-Karten mit nachgebautem `/persistence`). **Nicht im Radio.**
- Alles andere wie beta.13 (Mitschnitt des Werksstroms) und beta.12 (CRC-neutrale Installation): im Fahrzeug weiterhin ungeprüft.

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

Honest status: **beta 4 and beta 6 (the early drop-out with an iPhone) and beta.15, beta.16 and beta.17 with a remote tester were run in a vehicle**: installation, boot guard, counter files, capture of the factory
stream and uninstall work in the radio, and the radio stayed stable with an iPhone as well. With beta.17 the CarPlay hooks were in place for the first time, and after that **the CarPlay connection broke off** (cause not proven). What has **not** worked so far is the iPhone map appearing in the cluster,
see [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md). Everything that is **new** in beta.18 is **checked on a computer only** (host tests, mock file tree) and has not run in any radio. Version numbers follow the Git tags `v0.1.0-beta.N`.

## beta.18 – 2026-12-08 – evaluation of the third radio test (beta.17): factory CarPlay first, levels with a permanent journal, evidence that survives a restart
- **Findings of the radio test with beta.17** (remote tester, `MST2_EU_VW_P0879D` MU 0879, 12.3" cluster) [measured unless marked otherwise]: installation and uninstall clean, boot guard confirmed, the radio's own navigation showed its map in the cluster [statement]. **All four CarPlay hooks were in place** (through the GOT slot, mask 15, no code patch; in beta.16 the installation had failed).
  With the iPhone the radio showed "connection via Apple CarPlay", then "App-Connect: the connection was aborted"; **CarPlay did not appear, the cluster stayed empty** [video, statement]. **Why is not proven:** the permanent logger of card 1 ended after about 35 s, and the counters and the event log lived in RAM and were gone at the next start.
  It was the **first run of the CarPlay behaviour at all** (in beta.15 and beta.16 the hooks never ran). Suspicions, all unchecked: the changed answer to `/info` (schema C replaced the whole feature list), a defect in the hook, the additional hooks or the 0x5200 sender, something external. Details: [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md).
- **Rule: factory CarPlay always works first.** The change is switched on in **levels** (`dcc_ap.h`, `airplay_hook.c`): **0** = hooks installed, but only watching (every answer stays the factory's, things are only counted); **1** = schema A for the second display (stream 111, `showUI`, `forceKeyFrame`); **2** = level 1 and the sender of the start message 0x5200;
  **3** = level 2 and the map options in the request (`showETA`, `showSpeedLimit`, `maneuverLayout`); **X** = hooks not installed (the state of beta.16). **A fresh installation starts at level 0.**
- **An attempt is one connection of the phone** (from the first `/info` or `SETUP` to the teardown of the session). If it lasted at least 15 s it counts as good: the strikes are cleared and the **next** connection runs one level higher (up to level 3). If it ended sooner, or the next start of the process finds an "open" attempt (crash, reset, power lost), that is one strike;
  **two strikes in a row** take the level back (0 → X), and that level is the new ceiling. A level always applies to the next connection only. In case of a fault this costs at most two aborted connections; after that factory CarPlay runs.
- **Permanent journal and log:** `/persistence/mst2-eu-ap.dat` (19 bytes of text with a 16-bit check value, written with `fsync` and read-back; the journal says "open" **before** any answer is changed) and `/persistence/mst2-eu-ap.log` (lines `s<starts> t=<ms> L<level> text [number]`, at most 12,000 bytes per file, rotated to `.log.1` at process start from 6,000 bytes, key lines with `fsync`).
  **Without a journal that can be read and written at the start, the hooks are not installed at all** (log line "the attempt journal cannot be read and written"; `hook_resolve_code` 9, 8 for "off"). The watch thread (one-second tick) is created at the first connection, not in the start code.
- **Schema A is fixed** (appended to the factory list instead of replacing it), the rotation C → B → A is gone. **At most 25 frames per second** for the second display in all schemas (30 before in A and C).
- **Evidence survives a restart** (SD logger, reading and copying only): the journal and logs as `journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt` and the **crash files from `/persistence/coredumps`** (`core_<N>_<name>`, notes in `abstuerze.txt`; limits 16 MB per file, 64 MB in total, 20 files; duplicates are recognised).
  The uninstall card first saves the journal and logs on the card (folder `dauerhaft`) before removing them; no part of this project deletes crash files. The installer removes an old level journal (the log stays), the uninstaller the journal and logs, `mst2-eu-rearm` resets the levels.
- **Diagnosis** (`tools/diagnose.cjs`): new row "Levels of the CarPlay hooks (journal)" (level, ceiling, strikes, starts, good, bad and open attempts, duration of the last connection), new reasons for "hooks not installed" (journal says off / journal not usable), new counters `ap_*` and `cluster_max_fps`.
- **Further possibilities found:** while evaluating we found further possibilities to improve the display in the cluster. They are **not** in beta.18; they come later and step by step, only once the levels hold in the radio.
- Checked **on a computer only:** host tests of the journal, log and connection logic (107 checks: four fixed vectors, every single falsified byte at all 19 positions, lengths 0 to 22, the ladder, strikes, open attempts, clock wrap, rotation and limits of the log, file-system failures), plus unchanged hook (112), controller (68), descriptions (49), target test (18) and video part (71, 7 without a clock);
  103 Node tests (38 of them for the diagnosis, with the same vectors), the ARM build with `-Werror` and the check of the imported symbols, rehearsals of the installer (LIMITED 0/1) and of the SD cards (mksh and dash, three environments: re-arming, logger, byte-exact copy of the crash file, uninstall archive).
  **Not in a radio:** the whole beta.18 behaviour: whether the journal is written and read like this inside the `airplay` process, whether the levels move as planned, whether level 0 really changes nothing, whether schema A and the options leave the iPhone alone and whether a picture appears in the cluster. A crash on the first call of a hook cannot be ruled out on a computer.
- Everything else as beta.17 (standard video file), beta.14 (boot-loop guard) and beta.12 (CRC-neutral installation).

## beta.17 – 2026-12-08 – evaluation of the second radio test (beta.16): hooks through the GOT slot, three descriptions (schema C), map request, protection against picture errors
- **Findings of the radio test with beta.16** (remote tester, `MST2_EU_VW_P0879D` MU 0879, 12.3" cluster) [measured]: the radio stayed stable, boot guard and diagnosis files as with beta.15, the uninstall was clean, the destination of the radio's own navigation shows in the cluster.
  With the iPhone (CarPlay with Apple Maps, active route visible on the radio) the **cluster stayed unchanged**. Reason: **the CarPlay hook was not installed again** (`hook_enabled=0`, "a hook could not be installed (function start differs)"),
  although the check of the target now passed (`hook_resolve_via=1`, `hook_resolve_code=0`) and our session-key interceptor worked in the radio ("session master key captured"). The tester's video (mp4) was not readable.
  Why the installation failed is **not measured** [conclusion from the code]: the code patch of beta.15/16 asked for memory that is writable and executable at the same time (RWX), did not round the range for `msync` to pages, and the jump for `Setup` would have loaded a wrong literal (the word at 0x17548, a branch, instead of 0x1754c = 0x10c28).
- **Installing the hooks in two layers** (`got_hook.c`, `runtime_hook.c`, `airplay_hook.c`): **layer 1** writes only the **GOT slot** of the function's PLT stub: data only, no permission on library code needed. Valid because in `libAirPlay.so` (P0879D, SDK 210.81)
  every call of `/info`, `Setup` and `TearDown` goes through that stub (checked on the firmware file: all branches, literals, PC-relative address formations and dynamic relocations). Before the one write, the three instruction words of the stub, the slot the stub leads to and the content of the slot are checked.
  **Layer 2** (code patch) is tried only for a hook that layer 1 refused: now **without RWX** (fill writable, then switch to executable; if write permission is refused a private copy of the page replaces the page at the same address) and with the right literal. `/info` and `Setup` are mandatory, `TearDown` only cleans up.
  Every step of both layers leaves numbers with `errno` (`hook_got_step_*`, `hook_patch_step_*`, …) and an event line **before** each step, so that a crash shows where it happened.
- **Three descriptions of the second display (schema A, B, C):** new is **schema C**, modelled on a project proven with iOS 27.2 (`altScreenSuggestUIURLs`, real `false` values for `drawUIOutsideSafeArea` and `viewAreaTransitionControl`, `enabledFeatures` in the root dictionary, a copy of the factory display without eight keys; area 1010 × 376, 30 frames/s).
  The choice moves with every connection (C → B → A) as long as the phone does not ask for stream 111; once it asked after a schema, that schema stays. Selectable by hand through the RAM file `/dev/shmem/mst2-eu-rgi-infoschema` (`a`, `b`, `c`; telnet only).
- **`SETUP` and `TearDown` with stream 111:** `SETUP` goes to the factory unchanged, the answer is completed afterwards. The factory does not know stream 111 at teardown: a `TearDown` with 111 only is not passed on, a mixed one is passed on without 111.
- **Map request** (`altctl.c`, only the decisions are our own code, testable apart): a thread **after** the session is set up (not in the start code, rule from beta.14) sends `showUI` with the address of the map (`maps:/car/instrumentcluster`; with schema A/B `…/map`; RAM file `/dev/shmem/mst2-eu-rgi-url`: `b`, `m`, `c`)
  and then `forceKeyFrame` through `AirPlayReceiverSessionSendCommand` of the CarPlay program, with retries and an upper limit.
- **`PlatformControl` (fourth hook, GOT only):** the phone's `suggestUI` is answered with success while stream 111 runs (the factory would answer with an error).
- **Diagnosis** (`tools/diagnose.cjs`, `docs/DIAGNOSE.md`): shows per hook the steps of both layers, the schemas, `showUI`/`forceKeyFrame` and `PlatformControl`. **Bug fixed:** from the tester's real capture (the factory writes every TS packet in two pieces) `--write-conf`
  produced nonsense numbers ("0 packets", "1 ms") that the radio's parser would have refused; now only PIDs, descriptor and tables come out of it, and every number is checked against the limits of the parser.
- **A second video file to try** (`OPTIONAL_ALT_TS_CONF/mst2-eu-ts.conf` in the package, only when told to; `--variant tetesh`): pacing like a related project that runs in a car (34 packets every 13 ms, lead 840 ms, PAT/PMT about per frame).
  The PAT and PMT sections from the tester's capture are **byte for byte equal** to the tables of that project [recomputed on a computer]. The standard file on card 1 stays the factory-like one (26 packets every 13 ms, lead 0). Details: [`docs/VIDEOPROFIL.md`](docs/VIDEOPROFIL.md).
- **Protection against picture errors on longer drives** (reason: reports from users about artefacts, a wrong frame rate and picture synchronisation; in detail and honestly: [`docs/BILDQUALITAET.md`](docs/BILDQUALITAET.md)): between two key frames every picture builds on the previous one; if one is lost the error stays in the picture until a new key frame arrives.
  The **picture memory** between the CarPlay part and the video part (`/dev/shmem/mst2_eu_alt111`) is now **version 2**: capacity 250,000 bytes, counter +2 per publish, a jump above 2 means "a publish was lost". The video part then does not pass on the following pictures (the last good picture stays), writes the reason back through the memory (1 jump, 2 overflow, 4 waiting, 8 no key frame),
  and the CarPlay part asks for a key frame (`forceKeyFrame`): one episode per loss, the first request at once, retries after 1, 2, 4, 8 s (cap 8 s), at most 12 tries, at least 500 ms between two episodes; it ends when a new key frame is published. If none comes within 5 s the factory gets the map back (`stop_no_key_frame`).
  **Queue overflow:** the picture in flight is finished (no PES packet cut in half) and the key frame is queued again. **Oversize pictures** (over 250,000 bytes) are dropped, counted, and a key frame is requested. Effect in a radio: **unchecked**; wireless adapters partly ignore `forceKeyFrame`.
- **Counters for picture quality** (new numbers in the stage files of the CarPlay part and the video part): windows of one second (pictures per window, kilobytes), the largest gap between pictures and the number of gaps over 100/250/1000 ms, distance of key frames, loss events and their reasons, picture types (P/B/I) from the first slice header, largest picture, refused packets, configuration changes;
  the event log names the video configuration (avcC with SPS/PPS) of the iPhone. **Evaluation on a computer:** `tools/h264probe.cjs` reads SPS/PPS (profile, level, size, frame rate from the VUI, B pictures, CABAC; cross-checked with real x264 sample files and `ffprobe`) and `tools/diagnose.cjs` judges in steps q1 to q11 whether the iPhone's stream fits the channel to the cluster (data rate against capacity),
  whether anything was lost and recovered, and how much the run proves at all. **PASS means: the counters found nothing; not: the cluster shows a clean picture** (only a person sees that). Open and **not built** (described only): `mapsRefreshRate` through the radio's identification (parameter 34 is missing there), regular key frames, re-encoding like the related project.
- Checked **on a computer only:** host tests of the hook (112 checks, also against the real `libAirPlay.so` of the firmware: stub, slot, prologue, `SendCommand`), of the controller with recovery (68), of the descriptions A/B/C (49), of the target check (18) and of the video part inside the NavigationServer (71 checks, 7 without a clock; with loss, recovery and overflow),
  10 test programs of the video building blocks (among them a stress test of the picture memory), 98 Node tests (35 of them for the diagnosis, with the C parser, and 22 of the H.264 reader), the ARM build with `-Werror` and the check of the imported symbols (`verify.sh`: new are `__get_errno_ptr` for the `errno` of the steps and `dlopen` in the hook part; the factory libraries import both from `libc.so.3` as well), rehearsals of installer and cards.
  **Not in a radio:** whether write permission on the GOT page is granted, whether the phone asks for stream 111, whether `showUI`/`forceKeyFrame` arrive, whether the iPhone delivers key frames on request, whether the cluster `5NA 920 791 B` accepts pictures and whether the picture stays clean on longer drives.
- Everything else as beta.16 (standard video file), beta.14 (boot-loop guard) and beta.12 (CRC-neutral installation).

## beta.16 – 2026-12-07 – evaluation of the first radio test (beta.15), CarPlay hook and factory-like stream
- **Findings of the first real radio test** (remote tester, `MST2_EU_VW_P0879D` MU 0879, Activator installed first): the radio stayed stable in every test (also with an iPhone), the boot guard and the counter files worked, the uninstall was clean,
  and the capture of the factory stream exists. **First failed step: the CarPlay hook was not installed** (`hook_enabled=0`, "does not match the target"), so no iPhone picture reached the video part.
- **CarPlay hook (`airplay_hook.c`, `airplay_target.c`):** the check now records the **reason** (code 1 symbol not visible yet, 2 symbol missing, 3 other address with the difference, 4 instruction words differ with the words found,
  5 key function, 6 CoreFoundation symbol missing with its number) in `hook_resolve_*`, `hook_cf_missing`, `hook_attempts` and in the event log. The functions are now looked up **in three ways** (global, then through the main program's handle, then through the named library `libAirPlaySupport.so`; `hook_resolve_via` names the way). Before that the part checks that it runs in the right program (otherwise it ends quietly). **No thread** in the start code (rule from beta.14). Not verified in a radio whether the lookup was the cause.
- **Factory-like stream from the capture:** a new default settings file `mst2-eu-ts.conf` on the card: rate 26 packets per 13 ms (about 3 Mbit/s like the factory), **lead 0** (PTS about equal to the clock as in the factory), PAT/PMT **byte for byte from the factory**
  (with descriptors 0x2a and 0x28). PIDs 0 / 0x10 / 0x1000 / 0x11 are confirmed by the factory. Factory picture: 800 x 480, Baseline, level 3.1.
- Checked **on a computer only:** new host test `native/delphi-qnx/test/airplay_target_host.c` (13 checks: the reason for every kind of failure), the settings file parser accepts the file (13 keys, tables present); ARM compile with `-Werror`
  (syntax check of the changed files only).
- **Not** in beta.16: key-frame request to the iPhone, adapting the picture size.

## beta.15 – 2026-12-03 – clear diagnosis and a factory-like video stream
- **Diagnosis:** every part counts how far the chain got and writes the counters into `/dev/shmem/mst2-eu-stage-<part>.txt` (CarPlay part, video part, RGI part, HMI bundle) plus a shared event log
  `mst2-eu-stage-events.log`; the permanent logger copies them along. The new tool `tools/diagnose.cjs` reads the returned folders and names **the first step that did not work**
  (PASS/FAIL/UNKNOWN per step, a hint for the failing step, a restart of the radio is recognised). Numbers and fixed words only, no picture data or names. Details: [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md).
- **Video stream like the factory's (profile W, default):** a paced stream with a constant rate (every 13 ms a block of 34 packets with a clock packet, null packets and PAT/PMT in the first block), an own clock PID, PTS/DTS from the arrival
  of the frames. The earlier stream stays as **profile U**. With no readable clock, on overflow or after 2 s without a frame the video part hands the map back to the factory; every stop has a counted reason.
- **Settings file `mst2-eu-ts.conf`** on the card: changes the profile and every number without a new build; an error refuses the whole file. `diagnose.cjs` derives the numbers from the capture of the factory stream (test D) and writes the file
  (`--write-conf`). Details: [`docs/VIDEOPROFIL.md`](docs/VIDEOPROFIL.md).
- Checked **on a computer only**: 306 checks of the stream (ASAN/UBSAN, `ffprobe`), the video part itself in a host test with a faked clock/`isoTX`/slot (47 checks, also without a clock), parser of the settings file, Java test, 59 Node tests, rehearsals.
  **Not in a radio.** Whether the cluster `5NA 920 791 B` accepts the stream is open; requesting a key frame from the iPhone (`forceKeyFrame`) only comes with beta.16.
- Everything else as in beta.14 (boot-loop protection), beta.13 (capture) and beta.12 (CRC-neutral installation): still unchecked in a vehicle.

## beta.14 – 2026-12-03 – protection against boot loops and foreign processes
- **Trial run with a journal:** a 15-byte file `/persistence/mst2-eu-boot.dat` counts boots without confirmation; after the install 2 are allowed, the 3rd switches every part off (once confirmed: 3 allowed, the 4th
  switches off). A boot is confirmed when the HMI part or the video part has been running for 120 seconds in a row. The journal is written before any part acts (`fsync`, read-back). Without writable storage everything
  runs as before; the installer then aborts before any change (exception: a file `schutz-optional.txt` on the card).
- **Own process only:** each part works only in the program it was built for (symbol check via `dlsym`, verified against all 397 files of the firmware); child processes with an inherited `LD_PRELOAD` are left alone.
  Escape: a file `mst2-eu-any-process` on the card.
- Re-arming: reinstall or a file `mst2-eu-rearm` in the card's `mst2d-carplay-aid/`. Install and uninstall remove the journal; the permanent logger saves it as `journal_boot.txt`.
- Details with all limits: [`docs/SCHUTZ.md`](docs/SCHUTZ.md). Checked **on a computer only** (host tests with a mock file system, Java test, rehearsals of the installer and the SD cards with a mock `/persistence`). **Not in a radio.**
- Everything else as in beta.13 (capture of the factory stream) and beta.12 (CRC-neutral installation): still unchecked in a vehicle.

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
