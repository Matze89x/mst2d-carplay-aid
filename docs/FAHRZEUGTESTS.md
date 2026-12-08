# Fahrzeugtests / Vehicle tests

**Deutsch zuerst – English version below: [English](#english).**

Stand: 2026-12-08. Alle Angaben stammen aus Protokollen von Radios, die beim Test auf die SD-Karte geschrieben wurden (und, wo ausdrücklich so gekennzeichnet, aus Angaben des Testers). Ohne Seriennummern, ohne Fahrgestellnummer, ohne Standortdaten.

**Kurz und ehrlich (Stand beta.18):** Installation, Boot-Schutz, Zähler-Dateien, Mitschnitt des Werksstroms und Deinstallation haben in drei Radiotests (beta.15, beta.16, beta.17) funktioniert. In beta.17 wurden die CarPlay-Haken zum ersten Mal eingebaut (alle vier, über den GOT-Eintrag); danach **brach die CarPlay-Verbindung ab** („App-Connect: Die Verbindung wurde abgebrochen"). **Warum, ist nicht belegt:** die Zähler jenes Laufs lagen im Arbeitsspeicher und gingen verloren. **Ein Bild vom iPhone ist im Kombi bisher nie erschienen.** beta.18 folgt der Regel „das Werks-CarPlay geht immer zuerst": die Eingriffe werden in Stufen zugeschaltet, jede Stufe muss erst eine echte Verbindung überstehen, und die Beweise werden dauerhaft gespeichert. Alles, was in beta.18 neu ist, ist **nur am Rechner geprüft** und in **keinem Radio** gelaufen. Dass ein Bild „perfekt" ankommt, kann ohne Fahrzeugtest niemand zusichern ([`BILDQUALITAET.md`](BILDQUALITAET.md)).

## Test 3 und Test 4 (Fernprüfer, beta.15 und beta.16; Radio MU 0879, 12,3"-Kombi)

Die ersten Tests mit der Diagnose ab beta.15. **Gemessen** = steht in den Zähler-Dateien; **Angabe** = Aussage des Testers.

| | Test 3 (beta.15, 2026-12-07) | Test 4 (beta.16, 2026-12-08) |
|---|---|---|
| Installation, Boot-Schutz (Journal) | grün; Journal bestätigt (Phase O) [gemessen] | grün; Journal bestätigt (Phase O), 0 Starts ohne Bestätigung [gemessen] |
| Radio mit iPhone und CarPlay | stabil: Zähler bis etwa 24 Minuten ohne Neustart [gemessen]; nach Angabe kein Ausfall und kein Notfall-Bildschirm (die früheren Ausfälle nach etwa 1,5 bis 6 Minuten mit iPhone traten nicht auf) | stabil: Lauf mit Zählern etwa 14 bis 15 Minuten, kein Neustart [gemessen] |
| Mitschnitt des Werksstroms (Karte der Radio-Navigation im Kombi) | ja, 620 Zeilen, etwa 15 Minuten Kartenzeit [gemessen] | ja, 595 Zeilen, gleiche Struktur [gemessen] |
| CarPlay-Haken eingebaut | **nein**: Prüfung des Ziels scheiterte, ohne Grund zu nennen [gemessen] | **nein**: Prüfung des Ziels bestand (`hook_resolve_code=0`), der **Einbau** scheiterte („function start differs") [gemessen] |
| Bild vom iPhone im Kombi | nein (kein Bild gelesen) | nein; Angabe: „Nothing showing in the cluster" |
| Zielführung (Text, Pfeile) vom iPhone | nicht angekommen (`route_messages_applied=0`) [gemessen] | nicht angekommen (`route_messages_applied=0`, keine Zielführungs-Nachricht im iAP2-Protokoll) [gemessen] |
| Deinstallation | grün, Nachkontrolle bestanden [gemessen] | grün, Nachkontrolle bestanden [gemessen] |

Was die beiden Tests gezeigt haben:

1. **Stabil mit iPhone.** In beiden Tests blieb das Radio mit allen Teilen und mit iPhone stabil. Ob die Prüfsummen-Annahme (CRC-neutrale Installation, [`INTEGRITAET.md`](INTEGRITAET.md)) der Grund ist, bleibt offen: ein Test ohne diese Änderung wurde nicht gemacht.
2. **Das Radio öffnet `isoTX` selbst,** wenn seine eigene Navigation die Karte im Kombi zeigt (`iso_opens=3`, Arbeits-Faden gestartet, Uhr vorhanden). Der Videoteil im `NavigationServer` arbeitet also im richtigen Prozess; ohne Navigation des Radios wurde nicht getestet.
3. **Der Werksstrom ist vermessen:** 800 × 480, H.264 Baseline, Level 3.1, etwa 3 Mbit/s, PTS gleich Takt (Einzelheiten: [`VIDEOPROFIL.md`](VIDEOPROFIL.md), [`BILDQUALITAET.md`](BILDQUALITAET.md)).
4. **Erster Fehlschritt in beiden Tests: der Einbau des CarPlay-Hakens.** Ohne ihn kommt kein Bild vom iPhone, und ohne Bild ist alles dahinter (Speicher, Videoteil, Kombi) nicht ausgelöst worden, also auch nicht geprüft.
5. Das Video des Testers aus Test 4 war nicht lesbar; aus dem Video lässt sich nichts folgern.

## Test 5 (Fernprüfer, beta.17, 2026-12-08; Radio MU 0879, 12,3"-Kombi)

Der erste Lauf der CarPlay-Haken in einem echten Radio. **Gemessen** = steht in Dateien der Karten; **Video / Angabe** = aus dem Video des Testers (26 s) oder aus seiner Aussage.

| | Test 5 (beta.17) |
|---|---|
| Installation | grün: Prüfung und Installation Rückgabe 0, Sicherung auf Radio und Karte vollständig [gemessen] |
| Boot-Schutz (Journal) | Probestart bestätigt, nichts abgeschaltet [gemessen] |
| Navigation des Radios im Kombi | läuft einwandfrei [Angabe] |
| CarPlay-Haken eingebaut | **ja, alle vier** (Info, Setup, Abbau, Plattformsteuerung) über den GOT-Eintrag, Maske 15, Code-Patch nicht nötig [gemessen]; in beta.16 war der Einbau gescheitert |
| CarPlay-Verbindung | das Radio erkennt das iPhone als CarPlay-fähig und meldet „Verbindung über Apple CarPlay", dann „App-Connect: Die Verbindung wurde abgebrochen"; das iPhone bleibt auf dem Home-Bildschirm [Video] |
| Bild vom iPhone im Kombi | nein; Angabe: „Nothing showing in the cluster" |
| Zähler und Ereignisse dieses Laufs | **nicht vorhanden:** der Dauer-Logger der Karte 1 endete nach etwa 35 s (Zyklus 5 von 800); die Zähler lagen im Arbeitsspeicher und waren beim nächsten Start weg [gemessen] |
| Deinstallation | grün, Nachkontrolle bestanden [gemessen] |

Was der Test gezeigt hat, und was nicht:

1. **Der Einbau über den GOT-Eintrag klappt im Radio.** Alle vier Haken saßen, ohne Boot-Probleme [gemessen].
2. **Es war der erste Lauf des CarPlay-Verhaltens überhaupt.** In beta.15 und beta.16 liefen die Haken nie (`hook_enabled=0`); es gibt keinen früheren Lauf zum Vergleichen.
3. **Die Verbindung brach ab; der Grund ist nicht belegt.** Vermutungen, alle ungeprüft: (a) die geänderte Antwort auf `/info` (beta.17 bot bei der ersten Verbindung nach jedem Start Schema C an, das die ganze Merkmalsliste durch zwei Einträge ersetzt) lehnt das iPhone ab; (b) ein Fehler im Haken selbst (Absturz des Prozesses `airplay` beim ersten Aufruf); (c) die zusätzlichen Haken (Abbau, Plattformsteuerung) oder der Sender 0x5200; (d) etwas Äußeres (Kabel, iPhone, Zustand des Radios; dagegen spricht, dass beta.15 und beta.16 am selben Tag verbanden).
4. **Die iPod-Seite ist als Ursache unwahrscheinlich:** sie lief schon in beta.16 (Kennung angenommen, „Carplay available: Yes", etwa 15 Minuten stabil).
5. **Offen:** ob CarPlay bei einer späteren Verbindung doch im Radio erschien (die Angaben dazu sind unklar), und ob das iPhone nach der Deinstallation mit demselben Kabel wieder normal verbindet.
6. **Folgerung für beta.18:** Schema A statt des Wechsels C → B → A, der Sender erst auf einer höheren Stufe, ein Versuchs-Journal in `/persistence`, und Beweise, die einen Neustart überstehen (nächster Abschnitt „Neu in beta.18").

## Zusammenfassung der ersten beiden Tests

| | Test 1 (Beta 4) | Test 2 (Beta 6) |
|---|---|---|
| Fahrzeug | Tester, Radio MU 0879 mit 12,3"-AID (Teilenummern nicht genannt) | Fahrzeug des Projekteigners |
| Prüfung (Dateigrößen, Variante `runHMI.sh`) | bestanden (Standardvariante) | bestanden (NavIgnore-Variante des Radios) |
| Installation (Sicherung auf Radio **und** SD-Karte) | grün, Dateien wie erwartet | grün, Dateien wie erwartet |
| Radio startet danach | ja, **aber** Navigationsprogramm stürzte beim Start ab (`run fault … signal 11 … ip 0`) | ja, **kein** Absturz im Start (ein Lauf) |
| iPhone per Kabel anschließen | Radio fällt nach kurzer Zeit aus, danach blauer „EMERGENCY UPDATE"-Bildschirm | Radio fällt nach etwa 1,5 Minuten aus, danach blauer „EMERGENCY UPDATE"-Bildschirm |
| CarPlay / Karte im Kombi | nicht erschienen | nicht erschienen |
| Deinstallation | grün; Originale byteidentisch zurück (Sicherung auf Radio = Sicherung auf Karte) | grün; Nachkontrolle bestanden (alle vier Dateien Original, nichts von diesem Projekt mehr in `/extbin/apps`); die NavIgnore-`runHMI.sh` kam byteidentisch zurück; alles Entfernte lag vorher als Kopie auf der Karte |
| Radio danach | nach Neustart wieder normal | nach Neustart wieder normal |

## Was Test 2 im Protokoll zeigt (Dauer-Logger, alle 5 s)

1. Start mit installierter Version: **kein** `run fault`, keine Absturzdatei. Der in Test 1 gefundene Absturz im `NavigationServer` (falsche `RTLD_*`-Werte, siehe `docs/AENDERUNGEN.md`, Beta 5) trat nicht mehr auf. Ein Lauf ist kein Beweis.
2. Etwa 3:35 Minuten nach dem Start: iPhone angeschlossen. `mm-ipod`, `io-usb-dcd` und `mdnsd` starten, unser Hook meldet „EU RGI component offered". `CarPlay` und `NavigationServer` laufen mit unveränderten Prozessnummern weiter.
3. Etwa 1:30 Minuten später: `mm-ipod`, `io-usb-dcd` und `mdnsd` sind wieder weg, der USB-Treiber `io-usb` startet neu.
4. Etwa 40 Sekunden danach hört das Protokoll auf zu schreiben: das Radio ist ausgegangen oder hat sich zurückgesetzt. Es gibt keine Absturzdatei.

## Neu in beta.7: mögliche Ursache des Aussetzens, Schutz eingebaut (noch nicht im Auto geprüft)

Beim Lesen des Treibers `ipod-drvr-iap2.so` (P0879D) und eines verwandten Projekts (TechniSat/Preh, `perkthefox/mst2-cluster-nav`) ist uns eine plausible Erklärung aufgefallen. Statisch belegt (Disassemblierung):

- In `link_handle_payload` (0x169b0) zählt der Treiber bei jeder **IdentificationRejected**-Meldung einen Zähler bei `Gerät+0xb0` hoch. Ab der **7. Ablehnung** schreibt er ins Log und ruft `exit(-1)` auf. `mm-ipod` beendet sich dann. Der Zähler wird nirgends zurückgesetzt.
- `ident_info_reject_recv` (0x10d68) kennt nur die Parameter-IDs 6 bis 24. Wird unsere zusätzliche Komponente (Gruppe 30) abgelehnt, schaltet der Treiber sie **nicht** ab, sie wird bei jeder Wiederholung erneut angeboten.

**Nicht belegt:** ob das iPhone die Komponente wirklich ablehnt, und ob das das Aussetzen nach rund 1,5 Minuten erklärt. In den bisherigen Protokollen steht nur „EU RGI component offered“; `iap2.log` liegt im RAM und ist nach dem Neustart weg.

**Schutz:** Der Hook liest den Zähler und bietet die Komponente nur an, solange er 0 ist. Sein Log (`/dev/shmem/mst2-eu-rgi.log`) wird jetzt fortgeschrieben und nennt den Zählerstand („rejections so far: N“). Ein Logiktest mit nachgebauten Treiberfunktionen (`native/delphi-qnx/host_test.sh`) prüft das Verhalten; er sagt nichts darüber, was ein echtes iPhone oder der echte Treiber tut.

## Neu in beta.8: Start-Nachricht 0x5200 wird gesendet (noch nicht im Auto geprüft)

Der Vergleich mit dem TechniSat-Projekt `perkthefox/mst2-cluster-nav` zeigte eine Lücke: Das iPhone sendet Routendaten (0x5201/0x5202/0x5204) erst, **nachdem das Auto `StartRouteGuidanceUpdate` (0x5200) geschickt hat**. Bis beta.7 wurde diese Nachricht zwar gebaut, aber nie gesendet; der Delphi-Treiber sendet sie von selbst nicht.

- Neu: `libmst2_eu_airplay.so` (läuft im Prozess `CarPlay`) startet einen Sender. Er nutzt `libiap2client.so.1` (`iap2_connect`, `iap2_raw_msg_send`, `iap2_disconnect`, im `CarPlay`-Prozess schon geladen) und sendet einen 12-Byte-Rahmen an `/dev/ipod0`. Das ist der Pfad aus der Firmware; dass genau diese Zeichenkette an den Aufrufstellen übergeben wird, ist nicht bis zur Adresse aufgelöst.
- Er sendet nur, wenn der iPhone-Hook die Komponente angeboten hat (`/dev/shmem/mst2-eu-rgi-ready` = `offered`; nach einer Ablehnung `omitted`, vor der ersten Identifikation `pending`), alle 2 s zehnmal, danach alle 30 s, und hört auf, sobald die erste Routen-Nachricht im `iap2.log` steht (Marke `/dev/shmem/mst2-eu-rgi-seen` = `1`). Eine Datei `/dev/shmem/mst2-eu-rgi-nosend` schaltet ihn ab.
- Wirksam in den Bisect-Stufen mit `m` **und** `c` (`nmc`); ohne `m` wird die Komponente nie angeboten, dann wird nichts gesendet.
- Geprüft nur mit nachgebauten Funktionen (`native/delphi-qnx/host_test.sh`): Zeitpunkt, Rahmen, Wiederholung, Abbruch. Was ein echtes iPhone, `mm-ipod` oder die echte `libiap2client.so` tun, ist offen. Es ist möglich, dass das Senden das Verhalten beim Anschluss ändert; darum bleibt die Stufenfolge des Bisect-Tests.
- Im Auto zu lesen: Hook-Log (`0x5200 sent …` oder eine Fehlerzeile), Marke `…-seen`, im `iap2.log` Treffer `msgid=5201`.

## Neu in beta.9: AirPlay-Beschreibung der zweiten Anzeige als „Schema B", schaltbar (noch nicht im Auto geprüft)

Der Vergleich mit `perkthefox/mst2-cluster-nav` zeigte, dass unsere `/info`-Antwort an das iPhone anders aufgebaut ist als bei dem Projekt, das auf demselben AirPlay-Plug-in (SDK 210.81) im Auto lief: dort `extendedFeatures` (bei uns `enabledFeatures`), zusätzlich `displayPanels`, und die Hauptanzeige bekommt `uid` und `initialVideoStreams`.

- Standard bleibt **Schema A** (wie bisher). **Schema B** wird nur eingeschaltet, wenn die RAM-Datei `/dev/shmem/mst2-eu-rgi-infoschema` mit `b` beginnt. Sie wird bei jedem `/info` und SETUP gelesen; ohne Datei gilt wieder Schema A.
- Schema B: `/info` mit `extendedFeatures` = `altScreen`, `viewAreas`; `displays` und `displayPanels` mit Hauptanzeige (alle Stock-Schlüssel plus `uid`, `initialVideoStreams`) und Kombi-Anzeige (ohne `type`, mit `properties`, `drawUIOutsideSafeArea`, `maxFPS` 25); `enabledFeatures` in der SETUP-Antwort nur beim ersten Steuer-SETUP. Gibt es nicht genau eine Stock-Anzeige mit `uuid`, bleibt `/info` unverändert.
- Der sichere Bereich (Safe Area) und die Maße sind unsere bisherigen Werte, nicht die von perkthefox; sie hängen vom Kombi ab.
- Einschalten: Bisect-Stufe `nmcb` (nach `nmc`, setzt die Datei in dem Start, in dem sie aktiv ist, `MODUS.txt` zeigt `nmcb`) oder per Telnet `schalter.sh info-b` (ohne Neustart, ab der nächsten iPhone-Verbindung; `info-a` schaltet zurück).
- Geprüft nur mit einem nachgebauten Core Foundation (`native/delphi-qnx/host_test.sh`): Form des Wörterbuchs, Schutz bei unerwarteter Eingabe. Ob das iPhone Schema B annimmt und Stream 111 anfordert, ist offen; bei perkthefox selbst fordert es ihn bei einem Anwender trotz dieses Schemas nicht an (Issue 2). Eine falsche `/info`-Antwort könnte auch das normale CarPlay-Bild stören; darum ist es nur die letzte Stufe.

## Neu in beta.10: zwei Fehler im Video-Weg behoben, die erst ein echter H.264-Strom zeigte (noch nicht im Auto geprüft)

Beide Fehler fanden sich offline: ein echter H.264-Strom (x264, High 3.1, 1010×376) wurde durch unseren Code geschickt und mit `ffprobe`/`ffmpeg` geprüft.

- **PMT im MPEG-TS:** Unser Packer schrieb in die Programmtabelle (PMT) als Video- und Zeit-PID `0x100`, die Videopakete liegen aber auf `0x11`. Ein Empfänger, der die PMT liest, hätte kein Video gefunden. Jetzt nennt die PMT die PID der Pakete. Der Test `ts_test` schlägt mit dem alten Code fehl.
- **avcC mit Erweiterung:** `dcc_avc_configure` lehnte jede avcC-Konfiguration ab, die bei High Profile (100, 110, 122, 144) die vier Erweiterungsbytes am Ende hat (`fd f8 f8 00`, so schreiben x264 und ffmpeg sie). Jetzt werden sie akzeptiert, andere Reste bleiben verboten. Ob der iPhone-Encoder sie mitsendet, ist offen.

Danach: AVCC → Annex-B → MPEG-TS für 100 Bilder; `ffmpeg` decodiert fehlerfrei, die Bild-Prüfsummen sind identisch zur Referenz-Dekodierung der MP4-Datei, PTS steigend, High 3.1, 1010×376, PID 0x11. Das prüft nur unseren Code, nicht, ob das Radio oder das Kombi den Strom annimmt. Die Prüfwerkzeuge liegen privat unter `tools/ts_probe/` (nicht im Repository, brauchen ffmpeg).

## Neu in beta.11: Stabilität, Threads erst beim ersten Telefon und ein Selbstschutz (noch nicht im Auto geprüft)

Das Projekt `perkthefox/mst2-cluster-nav` (TechniSat) berichtet, dass sein Radio direkt nach dem Booten zurücksetzte, weil ein Hintergrund-Thread startete, bevor der Speicherverwalter des Radios bereit war, und schützt sich durch mehrere Schalter. Das wurde hier nachgebaut, soweit es ohne beschreibbaren Flash-Speicher des Radios geht.

- **Keine Threads im Initialisierungsteil mehr.** Der Arbeits-Thread der NavigationServer-Bibliothek (`n`) startet erst beim ersten Öffnen des `isoTX`-Geräts, der 0x5200-Sender im `CarPlay`-Prozess (`c`) beim ersten `/info` oder SETUP, der Relay in `mm-ipod` (`m`) beim ersten Aufbau der Identifikation. Vorher starteten alle drei (der Relay und der Arbeits-Thread seit dem Fork, der Sender seit beta.8) schon beim Laden der Bibliothek.
- **Kill-Switch.** Eine Datei `mst2-eu-disable` im Hauptordner der SD-Karte (oder in `/dev/shmem`) lässt alle Teile durchreichen: keine Änderung an `mm-ipod`, keine Komponente, kein Sender, keine Video-Einspeisung. Die Teile prüfen die Datei an ihren Entscheidungsstellen, ohne Neustart.
- **Absturzmarken.** Jeder Teil schreibt beim Start `1` in `/dev/shmem/mst2-eu-busy-<Teil>` und beim sauberen Ende `0` (DT_FINI, bei `mm-ipod` nach der ersten Identifikation). Findet ein Start `1`, ist der letzte Start abgestürzt: ein Strike. Drei Strikes in Folge schalten den Teil bis zum nächsten Start des Radios ab (`/dev/shmem/mst2-eu-off-<Teil>`). Ein sauberes Ende setzt die Strikes zurück. Das Log (`mst2-eu-rgi.log`) nennt den Grund.
- **Grenzen:** Die Marken liegen im RAM. Sie schützen vor einem Teil, der innerhalb eines Starts immer wieder abstürzt, **nicht** vor einem Reset des ganzen Radios (dafür kommt in beta.14 ein Journal auf `/persistence`, siehe unten und [`SCHUTZ.md`](SCHUTZ.md)). Ob QNX `DT_FINI` bei einem normalen Prozessende aufruft, ist nicht geprüft; wenn nicht, zählt ein normales Ende als Strike, und ein Teil wird nach drei Neustarts im selben Start abgeschaltet.
- **Nicht enthalten:** die Umhüllung des iAP2-Empfangseingangs (Treiber meldet bei Routenführung womöglich „Device timed out"); dafür ist eine eigene Analyse des Delphi-Treibers nötig.
- Geprüft mit nachgebauter Dateiverwaltung (`native/delphi-qnx/host_test.sh`): Kill-Switch an drei Stellen, Strikes, Zurücksetzen, Unabhängigkeit der Teile. Nicht geprüft: das Verhalten im Radio.

## Neu in beta.12: Installation CRC-neutral, wie es die Community-Skripte tun (im Radio erprobt in Test 3 und 4: Installation grün, Radio stabil)

Anlass: das Projekt `tetesh/mst2-delphi-mod` (Android Auto im AID desselben Zuges, im Fahrzeug erprobt) beschreibt, dass die `SystemManager` des MU 0879 CRC32-Ketten über feste Dateien bildet, darunter `/etc/procman_core.cfg` und `/extbin/apps/hmi/HMI/runHMI.sh`. Zwei Dateien liefern für jeden Startwert dasselbe Ergebnis genau dann, wenn **Länge und CRC32 gleich** sind. Die Community-Skripte (Congo/Duke, NavIgnore) halten deshalb beides ein: Leerraum wird gekürzt, vier Korrekturbytes stehen hinter einem Kommentar. Unsere eigene Messung bestätigt das: die NavIgnore-`runHMI.sh` auf einem Radio hat 12222 Byte und CRC32 `46C6D4CA`, wie das Original.

- **Bisher verletzt:** unsere Installation machte aus `runHMI.sh` 12276 Byte (CRC `95451AB3`) und aus `procman_core.cfg` 6709 Byte (CRC `6FE93C8E`, Original 6444 Byte und `3F65E978`).
- **Jetzt:** beide Dateien werden **vorgefertigt** ausgeliefert (`tools/crc-neutral.cjs`, `tools/build-stage.cjs`) mit **gleicher Länge und gleichem CRC32 wie das Original**; die Standard- und die NavIgnore-Variante von `runHMI.sh` je einzeln. Der Installer kopiert nur noch und prüft Länge und SHA-256 gegen `stage.conf`; er schreibt `runHMI.sh` nicht mehr auf dem Radio um. Fachlich ändern sich nur das Jar im Boot-Klassenpfad und die drei Startzeilen in `procman_core.cfg`; sonst werden Zierlinien und Leerzeilen (`runHMI.sh`) bzw. Ausrichtungs-Leerzeichen (`procman_core.cfg`) gekürzt, und am Ende steht eine Kommentarzeile `#crc-neutral …` mit vier druckbaren Korrekturbytes.
- **Deinstallation:** die Originale (und die bekannte NavIgnore-Variante) liegen als eigene Kopie im Deinstallations-Paket; die Rückgabe ist byteidentisch.
- **Stufen-Tests entfernt:** es gibt keine Bisect-Karte mehr. Karte 1 installiert und protokolliert, Karte 2 deinstalliert.
- **Geprüft:** Knoten-Tests (`test/crc-neutral.test.cjs`, 40 Tests gesamt), Probeläufe mit `mksh` und `dash` im Container (CRC-Vertrag der installierten Dateien, byteidentische Deinstallation, auch der Community-Variante). **Nicht geprüft:** das Verhalten im Radio. Ob die Resets etwa 5,5 bis 6 Minuten nach dem Start (siehe Test 2) wirklich an der Abweichung liegen, ist eine **Annahme**; der entscheidende Test ist Installation, **kein iPhone**, mindestens 10 Minuten warten. Ob der Prozess-Parser die gekürzten Leerzeichen in `procman_core.cfg` verträgt, ist nicht im Radio erprobt (die Community-Skripte kürzen ebenso).

## Neu in beta.13: Mitschnitt des Werksstroms, nur lesend (im Radio erprobt in Test 3 und 4: Mitschnitt entstand)

Anlass: Wir kennen den Aufbau des Videostroms, den die Navigation des Radios an das Kombi schickt, für **dieses** Radio und **dieses** Kombi nicht. Ein bei einem anderen Kombi (`5NA 920 790 D`) erprobtes Projekt nennt Zahlen, die nicht automatisch übertragbar sind. Unser eigener Strom (andere PID für die Tabelle PMT, Takt im Videopaket, nur PTS) war eine Annahme.

- **Neu:** der Videoteil schreibt die **Struktur** des Werksstroms in `/dev/shmem/mst2-eu-factory-ts.log` (Datei im Arbeitsspeicher, höchstens 90 000 Byte; der Dauer-Logger kopiert sie als `hook_mst2-eu-factory-ts.log` auf die Karte). **Keine Bilddaten.** Aufbau und Grenzen: [`MITSCHNITT.md`](MITSCHNITT.md).
- **Auslöser im Auto:** nur wenn die Navigation des Radios ihre Karte im Kombi zeigt (Ziel eingeben, Führung starten, Kartenansicht im Kombi, mindestens 6 Minuten, **ohne iPhone**). Ohne Werksnavigation oder ohne Kartenansicht bleibt die Datei aus; auch das ist ein Ergebnis.
- **Geprüft:** Host-Test mit künstlichem Transportstrom (PAT, PMT, PCR, H.264 mit AUD/SPS/PPS/IDR, Leerpakete): Zählung, PTS/DTS, PCR-Wert, SPS/PPS-Bytes, Zählerfehler, versetzter Anfang, `writev` mit zwei Puffern, Daten ohne Synchronbytes, Grenzen, mehrfacher Aufruf, abgeschnittene Zeilen; Zufallstest mit 40 000 Schreibvorgängen gegen Puffer, die an einer gesperrten Seite enden. Die Bibliotheken werden gebaut und per `readelf` geprüft (keine neuen Importe). **Nicht geprüft:** das Verhalten im Radio, ob der Werksstrom überhaupt über `write`/`writev` läuft, die Wirkung auf die `NavigationServer`.

## Neu in beta.14: Schutz vor Boot-Schleifen und fremden Prozessen (im Radio erprobt in Test 3 und 4: Journal geschrieben und bestätigt)

Anlass: `perkthefox/mst2-cluster-nav` musste seine Version 1.1.0 zurückziehen (Einheiten im Dauer-Reset direkt nach der Installation) und führte in 1.1.1 eine dauerhafte Startzählung ein. Unsere Schutzmarken aus beta.11 liegen im Arbeitsspeicher und überleben keinen Reset; eine Boot-Schleife würden wir nicht erkennen. Ausführlich: [`SCHUTZ.md`](SCHUTZ.md).

- **Probelauf und Journal:** eine 15-Byte-Datei `/persistence/mst2-eu-boot.dat` zählt Starts ohne Bestätigung. Nach der Installation sind 2 solche Starts erlaubt, der 3. schaltet **alle Teile ab** (danach bestätigt: 3 erlaubt, der 4. schaltet ab). Bestätigt wird, wenn der HMI-Teil oder der Videoteil 120 Sekunden am Stück läuft. Das Journal wird geschrieben (`fsync`, Rücklesen), **bevor** ein Teil etwas tut.
- **Nur im eigenen Prozess:** jeder Teil arbeitet nur in dem Programm, für das er gebaut ist (Prüfung per `dlsym` auf ein Symbol, das nur dieses Programm definiert). Kindprozesse, die den Preload erben, werden ignoriert. Dass es sie gibt, ist ein Verdacht.
- **Installer:** prüft vor jeder Änderung, ob `/persistence` beschreibbar ist (sonst Abbruch, Ausnahme: Datei `schutz-optional.txt` auf der Karte). Installation und Deinstallation entfernen ein altes Journal. Wieder scharf schalten ohne Neuinstallation: Datei `mst2-eu-rearm` in `mst2d-carplay-aid/` auf der Karte.
- **Neu im Protokoll:** Zeilen `guard boot: …` und `guard <Teil>: not the program this part is made for …` in `hook_mst2-eu-rgi.log`, das Journal als `journal_boot.txt` im Lauf-Ordner.
- **Geprüft nur am Rechner:** Host-Tests mit nachgebautem Dateisystem (über 50 Prüfungen zum Journal, Zufallsausfälle), Java-Test mit denselben Prüfwert-Vektoren, Probelauf des Installers und der SD-Karten (mksh und dash, drei Umgebungen).
- **Nicht geprüft (im Radio):** ob `/persistence` zur Laufzeit beschreibbar ist, ob das Journal einen Reset übersteht, ob `dlsym` im `NavigationServer` wie erwartet antwortet, ob die Bestätigung im HMI läuft. Falsche Auslösung ist möglich (mehrere kurze Starts unter 2 Minuten).
- **Wichtig für Tester:** jede Abweichung bitte melden, zum Beispiel wenn der Installer wegen `/persistence` abbricht (dann **nichts** ändern, Ausgabe schicken) oder wenn das Projekt sich selbst abgeschaltet hat (`hook_mst2-eu-rgi.log`, `journal_boot.txt`).

## Neu in beta.15: klare Diagnose und werksnaher Videostrom (im Radio erprobt in Test 3 und 4: Zähler-Dateien entstanden; der Videostrom kam nie zum Einsatz, weil kein Bild ankam)

Anlass: ein Test im Auto ließ bisher nur „geht nicht" zu, und unser Videostrom war eine Annahme. Ausführlich: [`DIAGNOSE.md`](DIAGNOSE.md) und [`VIDEOPROFIL.md`](VIDEOPROFIL.md).

- **Zähler und Ereignisse** in `hook_mst2-eu-stage-<teil>.txt` und `hook_mst2-eu-stage-events.log` (je Lauf-Ordner); `node tools/diagnose.cjs <ordner>` nennt am Rechner den **ersten Schritt, der nicht geklappt hat**, und erkennt einen Neustart des Radios (folgender Lauf).
- **Videostrom wie der des Werks** (Profil W, Voreinstellung): konstante Rate, eigene Takt-PID, PAT/PMT im ersten Block, PTS/DTS aus der Ankunft; das frühere Profil U bleibt wählbar. Die Einstellungsdatei `mst2-eu-ts.conf` (Ordner `mst2d-carplay-aid` der Karte) stellt alle Zahlen um; `diagnose.cjs --write-conf` erzeugt sie aus dem Mitschnitt (Test D).
- **Neuer Test E (nur wenn B und C stabil blieben):** zuerst die **eigene Navigation des Radios** mit Ziel und Kartenansicht im Kombi starten (damit das Radio das Kartengerät öffnet), dann das iPhone anschließen, in Apple Karten eine Route starten und das Kombi 5 Minuten beobachten: Werkskarte, Karte vom iPhone, schwarz, eingefroren oder Neustart?
- **Geprüft nur am Rechner:** 306 Prüfungen des Stroms (ASAN/UBSAN, `ffprobe`), der Videoteil selbst im Host-Test (47 Prüfungen), Java-Test, 59 Node-Tests, Parser der Einstellungsdatei, Probeläufe von Installer und SD-Karten.
- **Nicht geprüft (im Radio):** ob die Zähler-Dateien entstehen und rechtzeitig kopiert werden, ob das Radio `isoTX` ohne Werksnavigation öffnet, ob das Kombi `5NA 920 791 B` den Strom annimmt, ob das Takten mit 13 ms im Radio hält, ob das iPhone Schlüsselbilder ohne Anforderung schickt (beta.15 fordert keine an).
- **Wichtig für Tester:** den ganzen Ordner `mst2d-carplay-aid` (beider Karten) zurückschicken; die Auswertung macht das Werkzeug.

## Neu in beta.16: Grund der Haken-Prüfung und werksnaher Strom (im Radio erprobt in Test 4: Prüfung bestand, Einbau nicht, kein Bild)

Anlass: Test 3 (beta.15) scheiterte am ersten Schritt, ohne den Grund zu nennen, und der Werksstrom war nun vermessen.

- **Die Prüfung des Ziels nennt den Grund** (Codes 1 bis 6 in `hook_resolve_*`, `hook_cf_missing`, `hook_attempts`, Ereignisprotokoll); die Suche der Funktionen geht in drei Wegen (global, Hauptprogramm, benannte Bibliothek); vorher prüft der Teil, ob er im richtigen Programm läuft; kein Faden im Startcode. **Im Radio (Test 4):** die Prüfung bestand (`hook_resolve_via=1`, `hook_resolve_code=0`); **gescheitert ist der Einbau des Hakens** („function start differs"). Warum, wurde nicht gemessen.
- **Einstellungsdatei `mst2-eu-ts.conf`** mit den Zahlen des Werksstroms (26 Pakete je 13 ms, Vorlauf 0, PAT/PMT byteweise vom Werk). Ob das Gate die Datei las, ist ohne Sitzung nicht zu sehen.

## Neu in beta.17: Haken über den GOT-Eintrag, drei Beschreibungen, Karten-Anforderung, Schutz vor Bildfehlern (im Radio erprobt in Test 5: Haken eingebaut, aber die CarPlay-Verbindung brach ab; Ursache nicht belegt)

Anlass: in Test 3 und 4 kam kein Bild an, weil der Haken nicht eingebaut wurde; dazu der Auftrag, Bildfehler („Artefakte") bei längerer Fahrt so weit auszuschließen, wie es am Rechner geht. Einzelheiten: [`../CHANGELOG.md`](../CHANGELOG.md), [`BILDQUALITAET.md`](BILDQUALITAET.md), [`DIAGNOSE.md`](DIAGNOSE.md).

- **Haken in zwei Schichten:** Schicht 1 schreibt nur den GOT-Eintrag des Sprungstücks (Daten, keine Rechte auf Bibliothekscode nötig; gegen die Firmware-Datei geprüft). Schicht 2 (Code-Patch, jetzt ohne RWX) wird nur für einen Haken versucht, den Schicht 1 abgelehnt hat. Jeder Schritt hinterlässt Zahlen mit `errno` und vorher eine Ereigniszeile.
- **Drei Beschreibungen der zweiten Anzeige (Schema A, B, C):** der Wechsel erfolgt bei jedem Anschluss (C → B → A), solange das Telefon den Strom 111 nicht verlangt; hat es ihn verlangt, bleibt dieses Schema.
- **Karten-Anforderung:** `showUI` und danach `forceKeyFrame`, aus einem Faden nach dem Aufbau der Sitzung.
- **Schutz vor Bildfehlern:** der Speicher zwischen CarPlay-Teil und Videoteil zeigt Verluste an (Version 2); der Videoteil verwirft Folgebilder bis zum nächsten Schlüsselbild und fordert eines an (sofort, dann nach 1, 2, 4, 8 s, höchstens 12 Versuche); nach 5 s ohne Schlüsselbild bekommt das Werk die Karte zurück; bei voller Warteschlange wird das Bild in Arbeit zu Ende geschrieben (kein halb abgeschnittenes Bild); zu große Bilder werden verworfen, gezählt und ein Schlüsselbild wird angefordert.
- **Auswertung der Bildqualität** (`diagnose.cjs`, Schritte q1 bis q11): Profil, Größe, Bildrate und Datenmenge im Vergleich zum Werksstrom, Abstand der Schlüsselbilder, Lücken, Verluste und Wiedergutmachung, Überlauf.
- **Geprüft nur am Rechner:** Host-Tests des Hakens (112 Prüfungen, auch gegen die echte `libAirPlay.so` der Firmware), der Steuerung (68), des Videoteils im `NavigationServer` (71, und 7 ohne Uhr), der Zielprüfung (18), der Beschreibungen (49); 10 Prüfprogramme des Videoteils (darunter ein Stresstest des Speichers); 98 Node-Tests (davon 35 der Diagnose, 22 der H.264-Leseroutine); die Übersetzung für ARM mit `-Werror` und die Prüfung der eingeführten Symbole.
- **Im Radio (Test 5):** der GOT-Eintrag war schreibbar, alle vier Haken wurden eingebaut, es gab keine Boot-Probleme. Alles dahinter (Schema, Strom 111, Karten-Anforderung, Sender, Bild im Kombi) blieb **ohne Beleg**, weil die Verbindung abbrach und die Zähler jenes Laufs verloren gingen (siehe Test 5 oben).
- **Nicht geprüft (im Radio):** ob das Telefon den Strom 111 verlangt, ob `showUI` und `forceKeyFrame` ankommen, ob das iPhone Schlüsselbilder auf Anforderung liefert (drahtlose Adapter ignorieren sie teils), ob das Kombi `5NA 920 791 B` das Bild annimmt und ob es bei längerer Fahrt sauber bleibt.
- **Wichtig für Tester:** den ganzen Ordner `mst2d-carplay-aid` (beider Karten) zurückschicken; für die Bildqualität mindestens 30 Minuten Fahrt mit laufender Karte, mindestens 3 Anschluss-Zyklen (jeder Anschluss wechselt das Schema), Fotos von Fehlern (Blöcke, Streifen, Einfrieren, Grünstich) mit ungefährer Zeit.

## Neu in beta.18: Werks-CarPlay zuerst, Stufen mit dauerhaftem Journal, Beweise überstehen den Neustart (nur am Rechner geprüft, in keinem Radio gelaufen)

Anlass: in Test 5 brach die CarPlay-Verbindung ab, und es gab keine Beweise, weil die Zähler im Arbeitsspeicher lagen. Regel für beta.18: **das Werks-CarPlay geht immer zuerst.** Der Eingriff wird in Stufen zugeschaltet; jede Stufe muss erst eine echte Verbindung überstehen, bevor die nächste kommt; was schiefgeht, schaltet sich selbst zurück; und jede Entscheidung steht in einer Datei, die einen Neustart übersteht. Einzelheiten: [`SCHUTZ.md`](SCHUTZ.md), [`DIAGNOSE.md`](DIAGNOSE.md), [`../CHANGELOG.md`](../CHANGELOG.md).

- **Stufen** (Journal `/persistence/mst2-eu-ap.dat`, 19 Byte mit Prüfwert, geschrieben mit `fsync` und Rücklesen): **0** = Haken eingebaut, aber nur Beobachten (das Werk antwortet, wir zählen); **1** = Schema A für die zweite Anzeige (Strom 111, `showUI`, `forceKeyFrame`); **2** = Stufe 1 und die Start-Nachricht 0x5200; **3** = Stufe 2 und Karten-Optionen in der Anforderung (`showETA`, `showSpeedLimit`, `maneuverLayout`); **X** = Haken nicht eingebaut (Zustand wie beta.16). **Eine frische Installation beginnt bei Stufe 0.**
- **Ein Versuch ist eine Verbindung des Telefons** (vom ersten `/info` oder `SETUP` bis zum Abbau der Sitzung). Hielt sie mindestens 15 s, gilt sie als gut: die Fehlpunkte werden gelöscht, die **nächste** Verbindung läuft eine Stufe höher (bis Stufe 3). Endete sie früher, oder findet der nächste Start des Prozesses einen „offenen" Versuch (Absturz, Reset, Strom weg), gibt das einen Fehlpunkt. Bei **2 Fehlpunkten in Folge** geht es eine Stufe nach unten (0 → X), und diese Stufe ist die neue Obergrenze. Eine Stufe gilt immer erst für die **nächste** Verbindung. **Zwei kurze Verbindungen** (unter 15 s, zum Beispiel der Stecker zu früh gezogen) zählen deshalb wie zwei Fehlschläge; dann hilft `mst2-eu-rearm` (siehe unten).
- **Ohne lesbares und beschreibbares Journal beim Start werden die Haken gar nicht eingebaut:** das Radio fährt dann Werks-CarPlay (Protokollzeile „the attempt journal cannot be read and written").
- **Schema A ist Standard,** der Wechsel C → B → A entfällt. Schema A hängt die Einträge an die Werkliste an, statt sie zu ersetzen. Der Sender 0x5200 läuft erst ab Stufe 2.
- **Höchstens 25 Bilder je Sekunde** für die zweite Anzeige in allen Schemata (vorher 30 in A und C).
- **Beweise überstehen den Neustart:** Journal und Protokoll `/persistence/mst2-eu-ap.log` (Zeilen `s<Starts> t=<ms> L<Stufe> Text [Zahl]`, höchstens 12 000 Byte je Datei, ab 6 000 Byte beim Prozessstart nach `.log.1` gedreht) liegen in `/persistence`. Der Logger der SD-Karte kopiert beide (`journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt`) und sichert bei einem Absturz die **Kerndateien aus `/persistence/coredumps`** (begrenzt: 16 MB je Datei, 64 MB gesamt, höchstens 20 Dateien; Hinweise in `abstuerze.txt`). Das ist nur Lesen und Kopieren.
- **Auswertung:** `node tools/diagnose.cjs` zeigt eine allgemeine Zeile „Stufen der CarPlay-Haken (Journal)" (Stufe, Obergrenze, Fehlpunkte, Starts, gute, schlechte und offene Versuche, Dauer der letzten Verbindung).
- **Installation und Deinstallation:** die Installation entfernt ein altes Stufen-Journal (das Protokoll bleibt), die Deinstallation entfernt Journal und beide Protokolldateien; die Datei `mst2-eu-rearm` setzt das Journal ebenfalls zurück (die Haken beginnen wieder bei Stufe 0).
- **Geprüft nur am Rechner:** Host-Tests (Journal, Protokoll und Verbindungslogik: 107 Prüfungen, darunter vier feste Vektoren, jede einzelne Bytefälschung und Längen von 0 bis 22; Haken 112, Steuerung 68, Zielprüfung 18, Videoteil 71 und 7 ohne Uhr); 103 Node-Tests (davon 38 der Diagnose); die Übersetzung für ARM mit `-Werror` und die Prüfung der eingeführten Symbole; Probeläufe der SD-Karten (mksh und dash, drei Umgebungen) und des Installers.
- **Nicht geprüft (im Radio):** das gesamte beta.18-Verhalten: ob das Journal im Prozess `airplay` so geschrieben und gelesen wird, ob die Stufen sich wie geplant hochschalten, ob Stufe 0 ohne Abbruch durchläuft, ob Schema A (Stufe 1) und die Optionen (Stufe 3) das iPhone nicht stören, und ob überhaupt ein Bild im Kombi erscheint. Ein Absturz beim ersten Aufruf eines Hakens lässt sich am Rechner nicht ausschließen; die Stufen begrenzen den Schaden auf höchstens zwei abgebrochene Verbindungen, danach läuft das Werks-CarPlay.
- **Wichtig für Tester:** den ganzen Ordner `mst2d-carplay-aid` (beider Karten) zurückschicken. Ablauf: iPhone anschließen, CarPlay **mindestens 1 Minute** halten (ab 15 s zählt die Verbindung als gut), Stecker ab, wieder an; **mehrmals wiederholen** (nach etwa drei guten Verbindungen ist Stufe 3 erreicht, die vierte läuft auf Stufe 3). Fotos von Fehlern mit ungefährer Zeit.

## Was wir **nicht** wissen

- **Ob ein Bild vom iPhone im Kombi erscheint und bei längerer Fahrt sauber bleibt.** Es ist bisher nie eines erschienen. In Test 5 (beta.17) saßen die Haken, aber die Verbindung brach ab; alles dahinter ist im Radio ungeprüft.
- **Warum die CarPlay-Verbindung in Test 5 abbrach.** Die Vermutungen stehen oben (Test 5); belegt ist keine, die Zähler jenes Laufs gingen verloren. beta.18 hält die Beweise in `/persistence`.
- **Ob die Stufen von beta.18 im Radio so arbeiten wie am Rechner:** der Prozess `airplay` hat das Journal im Radio noch nie geschrieben (das Boot-Journal aus beta.14 funktioniert dort, ist aber ein anderer Teil).
- **Warum das Radio in Test 1 und 2 mit iPhone ausging** (nach etwa 1,5 bis 6 Minuten). In Test 3 bis 5 blieb es stabil. Dazwischen liegen die CRC-neutrale Installation und der Boot-Schutz; ob sie der Grund sind, ist nicht belegt (ein Test ohne diese Änderungen fehlt). Das Protokoll des iPhone-Teils (`iap2.log`) lag damals im Arbeitsspeicher und war nach dem Neustart weg; inzwischen wird es mitgesichert.
- Ob der Notfall-Update-Bildschirm auch dauerhaft stehen bleiben kann. In Test 1 und 2 war das Radio nach einem Neustart wieder normal; der Bootloader war jeweils intakt.
- Ob es ohne unsere Änderungen mit demselben Kabel und Telefon funktioniert (Original-Zustand mit demselben iPhone); die Kontrolle nach der Deinstallation von Test 5 steht aus.
- Ob das Kombi `5NA 920 791 B` einen Strom wie unseren annimmt: in Test 3 bis 5 wurde nie einer gesendet.
- Warum der Einbau des Hakens in beta.16 scheiterte: ungeklärt (beta.17 baut über den GOT-Eintrag ein, und das klappte).

## Nächste Schritte

1. **Offene Fragen aus Test 5 klären** (Kontrolle nach der Deinstallation mit demselben iPhone und Kabel; wie viele Verbindungen es insgesamt waren und ob CarPlay bei einer späteren erschien; ob Karte 1 bis zum Ende steckte).
2. **beta.18 im Fahrzeug** (Karte 1 installieren; Ablauf in der Anleitung des Pakets): zuerst die Navigation des Radios mit Ziel und Karte im Kombi (Mitschnitt), dann das iPhone anschließen, CarPlay mit Apple Karten starten und **jede Verbindung mindestens 1 Minute halten** (ab 15 s gilt sie als gut), trennen, wieder anschließen; **mehrmals wiederholen**. Erscheint ein Bild: das Kombi mindestens 30 Minuten beobachten.
3. Den Ordner `mst2d-carplay-aid` beider Karten zurückschicken (er enthält jetzt auch Journal, Protokolle und gegebenenfalls Kerndateien); `node tools/diagnose.cjs` nennt den ersten Fehlschritt, die Stufen und die Bildqualitäts-Schritte q1 bis q11.
4. Nur wenn die Standarddatei `mst2-eu-ts.conf` kein Bild bringt oder Bildfehler zeigt: **auf Anweisung** die zweite Datei aus `OPTIONAL_ALT_TS_CONF/` verwenden ([`VIDEOPROFIL.md`](VIDEOPROFIL.md)).
5. Erst nach einem Lauf mit Bild im Kombi: die Bildrate weiter angehen (`mapsRefreshRate` über die Identifikation, regelmäßige Schlüsselbilder; nur beschrieben, nicht gebaut: [`BILDQUALITAET.md`](BILDQUALITAET.md)).
6. Weitere Möglichkeiten, die wir gefunden haben, kommen erst in späteren Versionen, schrittweise und nur, wenn die Stufen im Radio halten.
7. Die frühere Stufen-Prüfung (Bibliotheken einzeln zuschalten) ist **entfernt**; sie veränderte `runHMI.sh` in jeder Stufe und war damit nicht mehr aussagekräftig. Die Stufen von beta.18 sind etwas anderes (sie betreffen das Verhalten der Haken, nicht die Installation).

## Fehler in unseren Werkzeugen, die die Tests aufgedeckt haben (behoben)

| Fehler | Folge | Behoben |
|---|---|---|
| Der Installer nutzte `dirname`, `cksum`, `id`, `tail`, `uptime`, `expr`, die dem Radio beim SD-Start fehlen | Abbruch vor jeder Änderung (rotes Bild) | Beta 2 (`installer/tools.sh`) |
| Die Vorabprüfung verlangte `rmdir` als zwingend | Abbruch vor jeder Änderung | Beta 3 |
| `RTLD_DEFAULT`/`RTLD_NEXT` waren 0/-1 statt -2/-3, Ergebnis von `dlsym` ohne Prüfung aufgerufen | Absturz des `NavigationServer` beim Start | Beta 5 (`include/dcc_resolve.h`) |
| Das Radio blendet nach dem SD-Skript selbst ein grünes Statusbild ein, das stehen bleibt | Bei dauerhaft steckender Karte war das Radio verdeckt | Beta 6 (Bild wird im Protokoll-Betrieb nach 10 s entfernt) |
| Der Logger sicherte `/dev/shmem/iap2.log` nicht | Die Ursache des Ausfalls beim iPhone-Anschluss ist nicht belegbar | Beta 6 (sichert alle `*.log` und `*.txt` im Arbeitsspeicher) |
| `sloginfo` zeigt nur die ersten etwa 80 Zeilen (Start) | Spätere Ereignisse stehen nicht im Systemlog | festgestellt; der Logger nutzt zusätzlich Prozessliste und `iap2.log` |

---

<a id="english"></a>

# Vehicle tests (English)

Status: 2026-12-08. All statements come from logs that the radios wrote to the SD card during the tests (and, where marked, from statements of the tester). No serial numbers, no VIN, no location data.

**In short, honestly (state of beta.18):** installation, boot protection, counter files, capture of the factory stream and uninstall worked in three radio tests (beta.15, beta.16, beta.17). In beta.17 the CarPlay hooks were installed for the first time (all four, through the GOT slot); after that **the CarPlay connection broke off** ("App-Connect: the connection was aborted"). **Why is not proven:** the counters of that run lived in RAM and were lost. **A picture from the iPhone has never yet appeared in the cluster.** beta.18 follows the rule "factory CarPlay always works first": the changes are switched on in levels, every level has to survive a real connection first, and the evidence is kept permanently. Everything that is new in beta.18 is **checked on a computer only** and has **not run in any radio**. That a picture arrives "perfectly" cannot be guaranteed by anyone without a vehicle test ([`BILDQUALITAET.md`](BILDQUALITAET.md)).

## Test 3 and test 4 (remote tester, beta.15 and beta.16; radio MU 0879, 12.3" cluster)

The first tests with the diagnosis from beta.15. **Measured** = stands in the counter files; **statement** = said by the tester.

| | Test 3 (beta.15, 2026-12-07) | Test 4 (beta.16, 2026-12-08) |
|---|---|---|
| Installation, boot protection (journal) | green; journal confirmed (phase O) [measured] | green; journal confirmed (phase O), 0 starts without confirmation [measured] |
| Radio with iPhone and CarPlay | stable: counters up to about 24 minutes without a restart [measured]; by the tester's statement no drop-out and no emergency screen (the earlier drop-outs after about 1.5 to 6 minutes with an iPhone did not occur) | stable: run with counters about 14 to 15 minutes, no restart [measured] |
| Capture of the factory stream (the radio navigation's map in the cluster) | yes, 620 lines, about 15 minutes of map time [measured] | yes, 595 lines, same structure [measured] |
| CarPlay hook installed | **no**: the check of the target failed without naming a reason [measured] | **no**: the check of the target passed (`hook_resolve_code=0`), the **installation** failed ("function start differs") [measured] |
| Picture from the iPhone in the cluster | no (no picture was read) | no; statement: "Nothing showing in the cluster" |
| Route guidance (text, arrows) from the iPhone | did not arrive (`route_messages_applied=0`) [measured] | did not arrive (`route_messages_applied=0`, no route-guidance message in the iAP2 log) [measured] |
| Uninstall | green, final check passed [measured] | green, final check passed [measured] |

What the two tests showed:

1. **Stable with an iPhone.** In both tests the radio stayed stable with all parts and with an iPhone. Whether the checksum assumption (CRC-neutral installation, [`INTEGRITAET.md`](INTEGRITAET.md)) is the reason stays open: a test without this change was not made.
2. **The radio opens `isoTX` itself** when its own navigation shows the map in the cluster (`iso_opens=3`, worker thread started, clock present). So the video part inside the `NavigationServer` works in the right process; a run without the radio's navigation was not made.
3. **The factory stream is measured:** 800 × 480, H.264 Baseline, level 3.1, about 3 Mbit/s, PTS equal to the clock (details: [`VIDEOPROFIL.md`](VIDEOPROFIL.md), [`BILDQUALITAET.md`](BILDQUALITAET.md)).
4. **First failing step in both tests: the installation of the CarPlay hook.** Without it no picture arrives from the iPhone, and without a picture everything behind it (memory, video part, cluster) was never triggered, so it was not checked either.
5. The video of the tester from test 4 was not readable; nothing can be concluded from the video.

## Test 5 (remote tester, beta.17, 2026-12-08; radio MU 0879, 12.3" cluster)

The first run of the CarPlay hooks in a real radio. **Measured** = stands in files of the cards; **video / statement** = from the tester's video (26 s) or from what the tester said.

| | Test 5 (beta.17) |
|---|---|
| Installation | green: check and installation returned 0, backup on the radio and on the card complete [measured] |
| Boot protection (journal) | trial start confirmed, nothing switched off [measured] |
| The radio's own navigation in the cluster | works fine [statement] |
| CarPlay hooks installed | **yes, all four** (info, setup, teardown, platform control) through the GOT slot, mask 15, no code patch needed [measured]; in beta.16 the installation had failed |
| CarPlay connection | the radio recognises the iPhone as CarPlay capable and shows "connection via Apple CarPlay", then "App-Connect: the connection was aborted"; the iPhone stays on its home screen [video] |
| Picture from the iPhone in the cluster | no; statement: "Nothing showing in the cluster" |
| Counters and events of this run | **not available:** the permanent logger of card 1 ended after about 35 s (cycle 5 of 800); the counters lived in RAM and were gone at the next start [measured] |
| Uninstall | green, final check passed [measured] |

What the test showed, and what it did not:

1. **Installing through the GOT slot works in the radio.** All four hooks were in place, without boot problems [measured].
2. **It was the first run of the CarPlay behaviour at all.** In beta.15 and beta.16 the hooks never ran (`hook_enabled=0`); there is no earlier run to compare with.
3. **The connection broke off; the reason is not proven.** Suspicions, all unchecked: (a) the changed answer to `/info` (beta.17 offered schema C on the first connection after every start, which replaces the whole feature list by two entries) makes the iPhone refuse; (b) a defect in the hook itself (the `airplay` process crashing on its first call); (c) the additional hooks (teardown, platform control) or the 0x5200 sender; (d) something external (cable, iPhone, state of the radio; against this speaks that beta.15 and beta.16 connected on the same day).
4. **The iPod side is an unlikely cause:** it already ran in beta.16 (identification accepted, "Carplay available: Yes", about 15 minutes stable).
5. **Open:** whether CarPlay did appear in the radio on a later connection (what was said about it is unclear), and whether the iPhone connects normally again after the uninstall with the same cable.
6. **Consequence for beta.18:** schema A instead of the rotation C → B → A, the sender only on a higher level, an attempt journal in `/persistence`, and evidence that survives a restart (next section "New in beta.18").

## Summary of the first two tests

| | Test 1 (beta 4) | Test 2 (beta 6) |
|---|---|---|
| Vehicle | Tester, radio MU 0879 with a 12.3" AID (part numbers not given) | Vehicle of the project owner |
| Check (file sizes, `runHMI.sh` variant) | passed (standard variant) | passed (the radio's NavIgnore variant) |
| Installation (backup on the radio **and** SD card) | green, files as expected | green, files as expected |
| Radio starts afterwards | yes, **but** the navigation program crashed at startup (`run fault … signal 11 … ip 0`) | yes, **no** crash at startup (one run) |
| Connect iPhone by cable | the radio drops out after a short time, then the blue "EMERGENCY UPDATE" screen | the radio drops out after about 1.5 minutes, then the blue "EMERGENCY UPDATE" screen |
| CarPlay / map in the cluster | did not appear | did not appear |
| Uninstall | green; originals back byte for byte (backup on the radio = backup on the card) | green; final check passed (all four files stock, nothing of this project left in `/extbin/apps`); the NavIgnore `runHMI.sh` came back byte for byte; everything removed was copied to the card first |
| Radio afterwards | normal again after a restart | normal again after a restart |

## What test 2 shows in the log (permanent logger, every 5 s)

1. Start with the installed version: **no** `run fault`, no crash file. The `NavigationServer` crash found in test 1 (wrong `RTLD_*` values, see `docs/AENDERUNGEN.md`, beta 5) did not occur again. One run is not proof.
2. About 3:35 minutes after the start: iPhone connected. `mm-ipod`, `io-usb-dcd` and `mdnsd` start, our hook reports "EU RGI component offered". `CarPlay` and `NavigationServer` keep running with unchanged process numbers.
3. About 1:30 minutes later: `mm-ipod`, `io-usb-dcd` and `mdnsd` are gone again, the USB driver `io-usb` restarts.
4. About 40 seconds later the log stops: the radio switched off or reset. There is no crash file.

## New in beta.7: a possible cause of the drop-out, guard added (not yet checked in a car)

Reading the driver `ipod-drvr-iap2.so` (P0879D) and a related project (TechniSat/Preh, `perkthefox/mst2-cluster-nav`) suggested a plausible explanation. Established statically (disassembly):

- In `link_handle_payload` (0x169b0) the driver increments a counter at `device+0xb0` on every **IdentificationRejected** message. From the **7th rejection** on it logs and calls `exit(-1)`, so `mm-ipod` quits. The counter is never reset.
- `ident_info_reject_recv` (0x10d68) knows only parameter IDs 6 to 24. If our extra component (group 30) is rejected, the driver does **not** switch it off, and it is offered again on every repeat.

**Not established:** whether the iPhone really rejects the component, and whether that explains the drop-out after about 1.5 minutes. The logs so far only say "EU RGI component offered"; `iap2.log` lives in RAM and is gone after the restart.

**Guard:** the hook reads the counter and offers the component only while it is 0. Its log (`/dev/shmem/mst2-eu-rgi.log`) is now appended to and names the counter ("rejections so far: N"). A logic test with faked driver functions (`native/delphi-qnx/host_test.sh`) checks the behaviour; it says nothing about what a real iPhone or the real driver does.

## New in beta.8: the start message 0x5200 is now sent (not yet checked in a car)

The comparison with the TechniSat project `perkthefox/mst2-cluster-nav` showed a gap: the iPhone sends route guidance (0x5201/0x5202/0x5204) only **after the car has sent `StartRouteGuidanceUpdate` (0x5200)**. Up to beta.7 the message was built but never sent; the Delphi driver does not send it by itself.

- New: `libmst2_eu_airplay.so` (runs in the `CarPlay` process) starts a sender. It uses `libiap2client.so.1` (`iap2_connect`, `iap2_raw_msg_send`, `iap2_disconnect`, already loaded in `CarPlay`) and sends a 12-byte frame to `/dev/ipod0`. That is the path from the firmware; that exactly this string is passed at the call sites was not resolved down to the address.
- It sends only when the iPhone hook offered its component (`/dev/shmem/mst2-eu-rgi-ready` = `offered`; `omitted` after a rejection, `pending` before the first identification), ten times every 2 s and then every 30 s, and stops once the first route message appears in `iap2.log` (mark `/dev/shmem/mst2-eu-rgi-seen` = `1`). A file `/dev/shmem/mst2-eu-rgi-nosend` switches it off.
- Active in the bisect stages with `m` **and** `c` (`nmc`); without `m` the component is never offered, so nothing is sent.
- Checked only with faked functions (`native/delphi-qnx/host_test.sh`): timing, frame, retry, stop. What a real iPhone, `mm-ipod` or the real `libiap2client.so` do is open. Sending may change the behaviour on connect, which is why the staged bisect order stays.
- To read in the car: hook log (`0x5200 sent …` or an error line), the `…-seen` mark, hits for `msgid=5201` in `iap2.log`.

## New in beta.9: AirPlay description of the second display as "schema B", switchable (not yet checked in a car)

The comparison with `perkthefox/mst2-cluster-nav` showed that our `/info` answer to the iPhone is built differently from the project that ran on the same AirPlay plug-in (SDK 210.81) in a car: there `extendedFeatures` (ours: `enabledFeatures`), plus `displayPanels`, and the main display gets `uid` and `initialVideoStreams`.

- The default stays **schema A** (as before). **Schema B** is switched on only when the RAM file `/dev/shmem/mst2-eu-rgi-infoschema` starts with `b`. It is read at every `/info` and SETUP; without the file schema A applies again.
- Schema B: `/info` with `extendedFeatures` = `altScreen`, `viewAreas`; `displays` and `displayPanels` with the main display (all stock keys plus `uid`, `initialVideoStreams`) and the cluster display (no `type`, with `properties`, `drawUIOutsideSafeArea`, `maxFPS` 25); `enabledFeatures` in the SETUP answer only on the first control SETUP. If there is not exactly one stock display with a `uuid`, `/info` is left unchanged.
- The safe area and sizes are our previous values, not perkthefox's; they depend on the cluster.
- Switch on: bisect stage `nmcb` (after `nmc`, sets the file in the start where it is active, `MODUS.txt` shows `nmcb`) or over Telnet `schalter.sh info-b` (no restart, from the next iPhone connection; `info-a` switches back).
- Checked only with a faked Core Foundation (`native/delphi-qnx/host_test.sh`): shape of the dictionary, guards against unexpected input. Whether the iPhone accepts schema B and requests stream 111 is open; with perkthefox itself one user's iPhone does not request it despite this schema (issue 2). A wrong `/info` answer could also disturb the normal CarPlay picture, which is why it is only the last stage.

## New in beta.10: two errors in the video path fixed that only a real H.264 stream showed (not yet checked in a car)

Both were found offline: a real H.264 stream (x264, High 3.1, 1010×376) was run through our code and checked with `ffprobe`/`ffmpeg`.

- **PMT in the MPEG-TS:** our packer wrote `0x100` as video and PCR PID into the program map table (PMT), but the video packets use `0x11`. A receiver reading the PMT would have found no video. The PMT now names the PID of the packets. The test `ts_test` fails with the old code.
- **avcC with extension:** `dcc_avc_configure` rejected every avcC record that carries the four extension bytes at the end for High profiles (100, 110, 122, 144; `fd f8 f8 00`, as written by x264 and ffmpeg). They are accepted now, other trailing data stays refused. Whether the iPhone encoder sends them is open.

Afterwards: AVCC → Annex-B → MPEG-TS for 100 pictures; `ffmpeg` decodes without errors, the picture checksums equal the reference decode of the MP4 file, PTS increasing, High 3.1, 1010×376, PID 0x11. This checks our code only, not whether the radio or the cluster accepts the stream. The check tools are private under `tools/ts_probe/` (not in the repository, they need ffmpeg).

## New in beta.11: stability, threads start with the first phone, and a self-protection (not yet checked in a car)

The project `perkthefox/mst2-cluster-nav` (TechniSat) reports that its unit reset right after boot because a background thread started before the unit's memory allocator was ready, and protects itself with several switches. This was rebuilt here as far as possible without a writable flash area on the radio.

- **No threads in the initialisation function any more.** The worker thread of the NavigationServer library (`n`) starts with the first open of the `isoTX` device, the 0x5200 sender in the `CarPlay` process (`c`) with the first `/info` or SETUP, the relay in `mm-ipod` (`m`) with the first identification. Before, all three (relay and worker since the fork, the sender since beta.8) started when the library was loaded.
- **Kill switch.** A file `mst2-eu-disable` in the root of the SD card (or in `/dev/shmem`) makes every part pass through: no change to `mm-ipod`, no component, no sender, no video feed. The parts check the file at their decision points, without a restart.
- **Crash marks.** Each part writes `1` to `/dev/shmem/mst2-eu-busy-<part>` at its start and `0` at a clean end (DT_FINI; for `mm-ipod` after the first identification). A start that finds `1` means the last start died: a strike. Three strikes in a row switch the part off until the radio starts again (`/dev/shmem/mst2-eu-off-<part>`). A clean end resets the strikes. The log (`mst2-eu-rgi.log`) names the reason.
- **Limits:** the marks live in RAM. They protect against a part that keeps dying within one start, **not** against a reset of the whole radio (beta.14 adds a journal on `/persistence` for that, see below and [`SCHUTZ.md`](SCHUTZ.md)). Whether QNX calls `DT_FINI` on a normal process end is unchecked; if not, a normal end counts as a strike and a part is switched off after three starts in the same boot.
- **Not included:** the wrapper around the iAP2 receive entry (the driver may report "Device timed out" during route guidance); that needs its own analysis of the Delphi driver.
- Checked with a faked file system (`native/delphi-qnx/host_test.sh`): kill switch in three places, strikes, reset, independence of the parts. Not checked: the behaviour in the radio.

## New in beta.12: installation CRC-neutral, the way the community scripts do it (tried in a radio in tests 3 and 4: installation green, radio stable)

Reason: the project `tetesh/mst2-delphi-mod` (Android Auto in the AID of the same train, tested in a vehicle) describes that the `SystemManager` of the MU 0879 builds CRC32 chains over fixed files, among them `/etc/procman_core.cfg` and `/extbin/apps/hmi/HMI/runHMI.sh`. Two files give the same result for every starting value exactly when **length and CRC32 are equal**. The community scripts (Congo/Duke, NavIgnore) therefore keep both: whitespace is shortened and four correction bytes sit behind a comment. Our own measurement confirms it: the NavIgnore `runHMI.sh` on a radio has 12222 bytes and CRC32 `46C6D4CA`, like the original.

- **Violated so far:** our installation turned `runHMI.sh` into 12276 bytes (CRC `95451AB3`) and `procman_core.cfg` into 6709 bytes (CRC `6FE93C8E`; original 6444 bytes and `3F65E978`).
- **Now:** both files are shipped **prebuilt** (`tools/crc-neutral.cjs`, `tools/build-stage.cjs`) with **the same length and CRC32 as the original**; the standard and the NavIgnore variant of `runHMI.sh` separately. The installer only copies and checks length and SHA-256 against `stage.conf`; it no longer rewrites `runHMI.sh` on the radio. Functionally only the jar in the boot class path and the three start lines in `procman_core.cfg` change; otherwise decoration lines and blank lines (`runHMI.sh`) or alignment spaces (`procman_core.cfg`) are shortened, and the file ends with a comment line `#crc-neutral …` holding four printable correction bytes.
- **Uninstall:** the originals (and the known NavIgnore variant) are an own copy in the uninstall package; the restore is byte-identical.
- **Stage tests removed:** there is no bisect card any more. Card 1 installs and records, card 2 uninstalls.
- **Checked:** node tests (`test/crc-neutral.test.cjs`, 40 tests in total), rehearsals with `mksh` and `dash` in a container (CRC contract of the installed files, byte-identical uninstall, also of the community variant). **Not checked:** the behaviour in the radio. Whether the resets about 5.5 to 6 minutes after start (see test 2) really come from the deviation is an **assumption**; the decisive test is install, **no iPhone**, wait at least 10 minutes. Whether the process parser tolerates the shortened spaces in `procman_core.cfg` is not tried in a radio (the community scripts shorten the same way).

## New in beta.13: capture of the factory stream, read-only (tried in a radio in tests 3 and 4: the capture was made)

Reason: we do not know the structure of the video stream the radio's navigation sends to the cluster for **this** radio and **this** cluster. A project tested with a different cluster (`5NA 920 790 D`) gives numbers that do not transfer automatically. Our own stream (different PID for the PMT table, clock in the video packet, PTS only) was an assumption.

- **New:** the video part writes the **structure** of the factory stream into `/dev/shmem/mst2-eu-factory-ts.log` (a file in RAM, at most 90,000 bytes; the permanent logger copies it to the card as `hook_mst2-eu-factory-ts.log`). **No picture data.** Format and limits: [`MITSCHNITT.md`](MITSCHNITT.md).
- **Trigger in the car:** only when the radio's navigation shows its map in the cluster (enter a destination, start guidance, map view in the cluster, at least 6 minutes, **no iPhone**). Without factory navigation or without a map view the file stays absent; that is a result too.
- **Checked:** host test with an artificial transport stream (PAT, PMT, PCR, H.264 with AUD/SPS/PPS/IDR, null packets): counting, PTS/DTS, PCR value, SPS/PPS bytes, counter errors, offset start, `writev` with two buffers, data without sync bytes, limits, repeated calls, cut-off lines; random test with 40,000 writes against buffers that end at a protected page. The libraries are built and checked with `readelf` (no new imports). **Not checked:** the behaviour in the radio, whether the factory stream runs through `write`/`writev` at all, the effect on the `NavigationServer`.

## New in beta.14: protection against boot loops and foreign processes (tried in a radio in tests 3 and 4: journal written and confirmed)

Reason: `perkthefox/mst2-cluster-nav` had to withdraw its version 1.1.0 (units in a permanent reset right after the install) and added a persistent boot counter in 1.1.1. Our protection marks from beta.11 live in RAM and do not survive a reset, so we would not recognise a boot loop. In detail: [`SCHUTZ.md`](SCHUTZ.md).

- **Trial run and journal:** a 15-byte file `/persistence/mst2-eu-boot.dat` counts boots without confirmation. After the install 2 such boots are allowed, the 3rd switches **every part off** (once confirmed: 3 allowed, the 4th switches off). A boot is confirmed when the HMI part or the video part has been running for 120 seconds in a row. The journal is written (`fsync`, read-back) **before** any part acts.
- **Own process only:** each part works only in the program it was built for (a `dlsym` check for a symbol only that program defines). Child processes that inherit the preload are ignored. That they exist is a suspicion.
- **Installer:** checks before any change that `/persistence` is writable (otherwise abort; exception: a file `schutz-optional.txt` on the card). Install and uninstall remove an old journal. Re-arming without a reinstall: a file `mst2-eu-rearm` in `mst2d-carplay-aid/` on the card.
- **New in the log:** lines `guard boot: …` and `guard <part>: not the program this part is made for …` in `hook_mst2-eu-rgi.log`, the journal as `journal_boot.txt` in the run folder.
- **Checked on a computer only:** host tests with a mock file system (over 50 checks on the journal, random failures), a Java test with the same check-value vectors, rehearsals of the installer and the SD cards (mksh and dash, three environments).
- **Not checked (in a radio):** whether `/persistence` is writable at run time, whether the journal survives a reset, whether `dlsym` answers as expected inside `NavigationServer`, whether the confirmation in the HMI runs. False tripping is possible (several short boots under 2 minutes).
- **Important for testers:** please report every deviation, for example if the installer aborts because of `/persistence` (then change **nothing**, send the output) or if the project has switched itself off (`hook_mst2-eu-rgi.log`, `journal_boot.txt`).

## New in beta.15: clear diagnosis and a factory-like video stream (tried in a radio in tests 3 and 4: counter files came into being; the video stream was never used because no picture arrived)

Reason: a car test could only say "does not work" so far, and our video stream was an assumption. In detail: [`DIAGNOSE.md`](DIAGNOSE.md) and [`VIDEOPROFIL.md`](VIDEOPROFIL.md).

- **Counters and events** in `hook_mst2-eu-stage-<part>.txt` and `hook_mst2-eu-stage-events.log` (per run folder); `node tools/diagnose.cjs <folder>` names, on a computer, the **first step that did not work**, and recognises a restart of the radio (a following run).
- **Video stream like the factory's** (profile W, default): constant rate, own clock PID, PAT/PMT in the first block, PTS/DTS from the arrival; the earlier profile U stays selectable. The settings file `mst2-eu-ts.conf` (folder `mst2d-carplay-aid` of the card) changes every number; `diagnose.cjs --write-conf` generates it from the capture (test D).
- **New test E (only if B and C stayed stable):** first start the **radio's own navigation** with a destination and the map view in the cluster (so that the radio opens the map device), then connect the iPhone, start a route in Apple Maps and watch the cluster for 5 minutes: factory map, map from the iPhone, black, frozen or restart?
- **Checked on a computer only:** 306 checks of the stream (ASAN/UBSAN, `ffprobe`), the video part itself in a host test (47 checks), Java test, 59 Node tests, parser of the settings file, rehearsals of the installer and the SD cards.
- **Not checked (in a radio):** whether the counter files come into being and are copied in time, whether the radio opens `isoTX` without the factory navigation, whether the cluster `5NA 920 791 B` accepts the stream, whether the 13 ms pacing holds in the radio, whether the iPhone sends key frames without being asked (beta.15 requests none).
- **Important for testers:** send back the whole folder `mst2d-carplay-aid` (of both cards); the tool does the evaluation.

## New in beta.16: reason of the hook check and a factory-like stream (tried in a radio in test 4: check passed, install did not, no picture)

Reason: test 3 (beta.15) failed at the first step without naming the reason, and the factory stream had now been measured.

- **The check of the target names the reason** (codes 1 to 6 in `hook_resolve_*`, `hook_cf_missing`, `hook_attempts`, event log); the functions are looked up in three ways (global, main program, named library); before that the part checks that it runs in the right program; no thread in the start code. **In the radio (test 4):** the check passed (`hook_resolve_via=1`, `hook_resolve_code=0`); **the installation of the hook failed** ("function start differs"). Why was not measured.
- **Settings file `mst2-eu-ts.conf`** with the numbers of the factory stream (26 packets every 13 ms, lead 0, PAT/PMT byte for byte from the factory). Whether the gate read the file cannot be seen without a session.

## New in beta.17: hooks through the GOT slot, three descriptions, map request, protection against picture errors (tried in a radio in test 5: hooks installed, but the CarPlay connection broke off; cause not proven)

Reason: in tests 3 and 4 no picture arrived because the hook was not installed; plus the task to rule out picture errors ("artefacts") on longer drives as far as a computer can. Details: [`../CHANGELOG.md`](../CHANGELOG.md), [`BILDQUALITAET.md`](BILDQUALITAET.md), [`DIAGNOSE.md`](DIAGNOSE.md).

- **Hooks in two layers:** layer 1 writes only the GOT slot of the jump stub (data, no rights on library code needed; checked against the firmware file). Layer 2 (code patch, now without RWX) is tried only for a hook that layer 1 refused. Every step leaves numbers with `errno` and an event line before it.
- **Three descriptions of the second display (schema A, B, C):** the choice changes on every connect (C → B → A) as long as the phone does not ask for stream 111; once it has asked, that schema stays.
- **Map request:** `showUI` and then `forceKeyFrame`, from a thread after the session has been set up.
- **Protection against picture errors:** the memory between the CarPlay part and the video part reports losses (version 2); the video part drops the following delta frames until the next key frame and asks for one (at once, then after 1, 2, 4, 8 s, at most 12 tries); after 5 s without a key frame the factory gets the map back; with a full queue the picture in flight is finished (no picture cut in half); oversize pictures are dropped, counted and a key frame is requested.
- **Picture quality evaluation** (`diagnose.cjs`, steps q1 to q11): profile, size, frame rate and data rate compared with the factory stream, distance of key frames, gaps, losses and recovery, overflow.
- **Checked on a computer only:** host tests of the hook (112 checks, also against the real `libAirPlay.so` of the firmware), the control (68), the video part inside the `NavigationServer` (71, and 7 without a clock), the target check (18), the descriptions (49); 10 test programs of the video part (among them a stress test of the memory); 98 Node tests (35 of the diagnosis, 22 of the H.264 reader); the build for ARM with `-Werror` and the check of the imported symbols.
- **In the radio (test 5):** the GOT slot was writable, all four hooks were installed, there were no boot problems. Everything behind it (schema, stream 111, map request, sender, picture in the cluster) stayed **without evidence**, because the connection broke off and the counters of that run were lost.
- **Not checked (in a radio):** whether the phone asks for stream 111, whether `showUI` and `forceKeyFrame` arrive, whether the iPhone delivers key frames on request (wireless adapters partly ignore them), whether the cluster `5NA 920 791 B` accepts the picture and whether it stays clean on longer drives.
- **Important for testers:** send back the whole folder `mst2d-carplay-aid` (of both cards); for picture quality at least 30 minutes of driving with the map running, at least 3 connect cycles (every connect changes the schema), photos of errors (blocks, stripes, freezing, green tint) with an approximate time.

## New in beta.18: factory CarPlay first, levels with a permanent journal, evidence that survives a restart (checked on a computer only, has not run in any radio)

Reason: in test 5 the CarPlay connection broke off and there was no evidence, because the counters lived in RAM. Rule for beta.18: **factory CarPlay always works first.** The change is switched on in levels; every level has to survive a real connection before the next one comes; whatever goes wrong switches itself back; and every decision is written to a file that survives a restart. Details: [`SCHUTZ.md`](SCHUTZ.md), [`DIAGNOSE.md`](DIAGNOSE.md), [`../CHANGELOG.md`](../CHANGELOG.md).

- **Levels** (journal `/persistence/mst2-eu-ap.dat`, 19 bytes with a check value, written with `fsync` and read back): **0** = hooks installed, but only watching (the factory answers, we count); **1** = schema A for the second display (stream 111, `showUI`, `forceKeyFrame`); **2** = level 1 and the start message 0x5200; **3** = level 2 and map options in the request (`showETA`, `showSpeedLimit`, `maneuverLayout`); **X** = hooks not installed (the state of beta.16). **A fresh installation starts at level 0.**
- **An attempt is one connection of the phone** (from the first `/info` or `SETUP` to the teardown of the session). If it lasted at least 15 s it counts as good: the strikes are cleared and the **next** connection runs one level higher (up to level 3). If it ended sooner, or the next start of the process finds an "open" attempt (crash, reset, power lost), that is one strike. With **2 strikes in a row** the level goes one down (0 → X), and that level is the new ceiling. A level always applies to the **next** connection only. **Two short connections** (under 15 s, for example the plug pulled too early) therefore count like two failures; then `mst2-eu-rearm` helps (see below).
- **Without a journal that can be read and written at the start, the hooks are not installed at all:** the radio then runs factory CarPlay (log line "the attempt journal cannot be read and written").
- **Schema A is the default,** the rotation C → B → A is gone. Schema A appends its entries to the factory list instead of replacing it. The 0x5200 sender runs from level 2 on.
- **At most 25 frames per second** for the second display in all schemas (30 before in A and C).
- **Evidence survives a restart:** the journal and the log `/persistence/mst2-eu-ap.log` (lines `s<starts> t=<ms> L<level> text [number]`, at most 12,000 bytes per file, rotated to `.log.1` at process start from 6,000 bytes) live in `/persistence`. The SD logger copies both (`journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt`) and, after a crash, saves the **core files from `/persistence/coredumps`** (limited: 16 MB per file, 64 MB in total, at most 20 files; notes in `abstuerze.txt`). This is reading and copying only.
- **Evaluation:** `node tools/diagnose.cjs` shows a general row "Levels of the CarPlay hooks (journal)" (level, ceiling, strikes, starts, good, bad and open attempts, duration of the last connection).
- **Installation and uninstall:** the installation removes an old level journal (the log stays), the uninstall removes the journal and both log files; the file `mst2-eu-rearm` resets the journal too (the hooks start at level 0 again).
- **Checked on a computer only:** host tests (journal, log and connection logic: 107 checks, among them four fixed vectors, every single falsified byte and lengths 0 to 22; hook 112, control 68, target check 18, video part 71 and 7 without a clock); 103 Node tests (38 of them of the diagnosis); the build for ARM with `-Werror` and the check of the imported symbols; rehearsals of the SD cards (mksh and dash, three environments) and of the installer.
- **Not checked (in a radio):** the whole beta.18 behaviour: whether the journal is written and read like this inside the `airplay` process, whether the levels climb as planned, whether level 0 runs through without an abort, whether schema A (level 1) and the options (level 3) leave the iPhone alone, and whether a picture appears in the cluster at all. A crash on the first call of a hook cannot be ruled out on a computer; the levels limit the damage to at most two aborted connections, after that factory CarPlay runs.
- **Important for testers:** send back the whole folder `mst2d-carplay-aid` (of both cards). Procedure: connect the iPhone, keep CarPlay up for **at least 1 minute** (from 15 s the connection counts as good), unplug, plug in again; **repeat several times** (after about three good connections level 3 is reached, the fourth runs at level 3). Photos of errors with an approximate time.

## What we do **not** know

- **Whether a picture from the iPhone appears in the cluster and stays clean on longer drives.** None has ever appeared. In test 5 (beta.17) the hooks were in place but the connection broke off; everything behind it is unchecked in a radio.
- **Why the CarPlay connection broke off in test 5.** The suspicions are listed above (test 5); none is proven, the counters of that run were lost. beta.18 keeps the evidence in `/persistence`.
- **Whether the levels of beta.18 work in the radio the way they do on a computer:** the `airplay` process has never written the journal in a radio (the boot journal from beta.14 works there, but it is a different part).
- **Why the radio dropped out with an iPhone in tests 1 and 2** (after about 1.5 to 6 minutes). In tests 3 to 5 it stayed stable. In between come the CRC-neutral installation and the boot protection; whether they are the reason is not shown (a test without these changes is missing). The log of the iPhone part (`iap2.log`) lived in RAM then and was gone after the restart; it is saved along now.
- Whether the emergency-update screen can also stay permanently. In tests 1 and 2 the radio was normal again after a restart; the bootloader was intact each time.
- Whether it works without our changes with the same cable and phone (stock state with the same iPhone); the check after the uninstall of test 5 is still outstanding.
- Whether the cluster `5NA 920 791 B` accepts a stream like ours: in tests 3 to 5 none was ever sent.
- Why the installation of the hook failed in beta.16: not clarified (beta.17 installs through the GOT slot, and that worked).

## Next steps

1. **Clear up the open questions of test 5** (the check after the uninstall with the same iPhone and cable; how many connections there were in total and whether CarPlay appeared on a later one; whether card 1 stayed in until the end).
2. **beta.18 in a vehicle** (install card 1; procedure in the instructions of the package): first the radio's navigation with a destination and the map in the cluster (capture), then connect the iPhone, start CarPlay with Apple Maps and **keep every connection up for at least 1 minute** (from 15 s it counts as good), unplug, plug in again; **repeat several times**. If a picture appears: watch the cluster for at least 30 minutes.
3. Send back the folder `mst2d-carplay-aid` of both cards (it now also holds the journal, the logs and, if any, core files); `node tools/diagnose.cjs` names the first failing step, the levels and the picture-quality steps q1 to q11.
4. Only if the standard file `mst2-eu-ts.conf` brings no picture or shows picture errors: **on instruction** use the second file from `OPTIONAL_ALT_TS_CONF/` ([`VIDEOPROFIL.md`](VIDEOPROFIL.md)).
5. Only after a run with a picture in the cluster: take on the frame rate further (`mapsRefreshRate` through the identification, regular key frames; described only, not built: [`BILDQUALITAET.md`](BILDQUALITAET.md)).
6. Further possibilities that we have found come only in later versions, step by step, and only if the levels hold in the radio.
7. The earlier stage-by-stage test (enabling the libraries one at a time) is **removed**; it changed `runHMI.sh` in every stage and was therefore no longer conclusive. The levels of beta.18 are something else (they concern the behaviour of the hooks, not the installation).

## Errors in our own tools that the tests uncovered (fixed)

| Error | Consequence | Fixed |
|---|---|---|
| The installer used `dirname`, `cksum`, `id`, `tail`, `uptime`, `expr`, which the radio lacks when the SD script runs | abort before any change (red screen) | beta 2 (`installer/tools.sh`) |
| The up-front check required `rmdir` | abort before any change | beta 3 |
| `RTLD_DEFAULT`/`RTLD_NEXT` were 0/-1 instead of -2/-3, the `dlsym` result was called unchecked | `NavigationServer` crash at startup | beta 5 (`include/dcc_resolve.h`) |
| After the SD script the radio itself shows a green status image that stays | with the card left in, the radio was covered | beta 6 (image removed after 10 s in log mode) |
| The logger did not save `/dev/shmem/iap2.log` | the cause of the drop-out on iPhone connection cannot be shown | beta 6 (saves all `*.log` and `*.txt` in RAM) |
| `sloginfo` shows only the first ~80 lines (startup) | later events are not in the system log | noted; the logger additionally uses the process list and `iap2.log` |
