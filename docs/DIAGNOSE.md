# Reading the logs: `tools/diagnose.cjs` (beta.45)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

## Getting logs

Debug data are collected **only** when an empty file `mst2-eu-debug` lies in the top folder of the SD card and the card is inserted before the radio is switched on. The file alone does not put anything on the card: the parts collect in the memory of the radio. There are three ways to get the data onto the card:

1. **Menu:** CarPlay AID > "Save logs to card". It writes a folder `logs-from-menu/run-N`. From 0.5.1.13 on it holds `mst2-eu-version.txt` with the installed version. Not available while the boot protection has switched the parts off (the menu is gone then).
2. **Tester card:** the SD card of the tester package carries a logging script that copies everything into run folders `sd_lauf<N>_<id>` inside `mst2d-carplay-aid` at every start, also when the protection has tripped. The card installs only once: at every later start it changes nothing on the radio and only writes logs, so it can stay in for the whole test. This script is not part of this repository; a card built from the repository alone has no logger.
3. **By hand** from a shell on the radio (read and copy only): `cp /persistence/mst2-eu-* /dev/shmem/mst2-eu-* <folder on the card>/`

**What is in a log folder, and what is not (from beta.45).** A log folder is made so that it can be passed on. It holds numbers and fixed words: no picture data, no position of the car, no street or destination names, no name of the phone, no VIN.

- The working file of the arrows (`mst2-eu-rgi.state`) holds street names inside the radio while a route runs. In every copy the three lines `street=`, `after=` and `say=` are left out. A copy made by hand (way 3) is not filtered: delete this file from the folder before you pass it on.
- The system log of the radio is copied without its position lines (the GPS sentences the radio sends to the phone) and without any line that carries a 17-character token shaped like a VIN.
- The tester card does not copy the radio's own connection log (`iap2.log`: position, name of the phone) and no memory images of crashed programs (`*.core`); it only notes that they exist.
- Still in the folder, on purpose: the software train of the radio, the version of this package, which cluster size was recognised, the clock of the radio, the list of running programs.
- Only for the owner of the car: with the file `mst2-eu-debug-full` in the top folder of the tester card the connection log, the unfiltered system log and the memory images are copied as well. Such a folder is private. Never post it.
- **Older folders:** a log folder made with a card up to beta.44 can hold street names, positions, the name of the phone and memory images. Please delete old folders and archives, do not pass them on, and remove the attachment if you added one to an issue.

## The tool

```sh
node tools/diagnose.cjs <folder> [<folder> ...] [--lang de|en|both] [--json]
```

`<folder>` is a run folder, the folder `mst2d-carplay-aid` from the card, or a folder saved from the menu (`logs-from-menu`; read from beta.44 on, before that the tool did not find these). The tool only reads. Needs Node.js 22 or newer.

For every run it prints tables of steps with **PASS** (proven), **FAIL** (proven not to have worked), **UNKNOWN** (no data) and **SKIP** (not reached):

| Section | Question |
|---|---|
| Protection | has the boot protection tripped, was the start confirmed? Read this first. |
| General | did the radio run, are the counters present? |
| Route guidance / Arrows | start request sent, iPhone answered, relay, HMI published? |
| Map picture | hooks in place, phone offered the stream, pictures arrive, written towards the cluster? |
| Picture quality | what the iPhone sends and whether it arrives cleanly |
| Cluster display | takeover of the factory stream, messages between the parts |
| Measurement over time | processor load, pictures per second and delay, every two minutes (from beta.44) |

Under each failing step stands what the counter says and what to look at next. Whether the cluster really shows the map is only seen by a person, so a photo belongs to every report.

## The most useful counters

| File (copy in the run folder) | Counter | Meaning |
|---|---|---|
| `hook_mst2-eu-stage-gate.txt` | `feed_buffer_bytes`, `feed_window_kind` | recognised cluster |
| | `feed_way_now` | 0 = factory encoder, 1 = picture directly |
| | `direct_size_refused` | direct way refused because the size did not fit |
| `hook_mst2-eu-stage-airplay.txt` | `display_cluster_kind`, `display_direct` | what was offered to the phone |
| `hook_mst2-eu-stage-rgisend.txt` | `tx_5200_total` | start requests for route guidance |
| `hook_mst2-eu-stage-hmi.txt` | published / errors | what the HMI bundle handed on |
| `hook_mst2-eu-stage-events.log` | - | all events in the order they happened |
| `journal_boot.txt` | - | journal of the boot protection |

## Measurement over time (from beta.44)

With the debug file the HMI part also writes `mst2-eu-clusterview.log` (from 0.5.1.11; card logger: `hook_mst2-eu-clusterview.log`): the view of the instrument cluster as the radio's cluster service names it (0 unknown, 1 normal, 2 large), one line per change, numbers only. From 0.5.1.12 the same number is handed to the CarPlay part (`mst2-eu-clusterview.car`), which asks the phone for the wider area for its cards while the 12.3 inch cluster shows its wide view (events `updateViewArea sent` / `answered`, counters `view_area_*`). If the file holds only the line `asked`, the car does not deliver the value and nothing is sent. From 0.5.2.16 this part runs on every radio (menu switch "Follow the cluster view (test)", on as delivered; the file `mst2-eu-viewtest` is no longer needed); the record is still written with the debug file only.

With the debug file the video part also writes `mst2-eu-measure.log` (card logger: `hook_mst2-eu-measure.log`). It holds three kinds of lines. Each kind comes every two minutes, and the three are taken 40 seconds apart, so that no measurement runs while another one is taken.

| Line | What it holds for its two minutes |
|---|---|
| `cpu` | processor time of the NavigationServer (the factory's work plus our video part), of the decoder program, and the idle time of both cores. A value that could not be read is `-`; from 0.5.1.2 the line then ends with `why=` and a number (1 = the radio does not offer `ClockId`, 2 = not `ClockTime`, 4 = `ClockId` refused, 8 = `ClockTime` refused; the numbers add up) |
| `pictures` | units from the iPhone, pictures decoded, new pictures at the encoder, frames the encoder made, longest gap, time the decoder worked |
| `delay` | time from the iPhone picture taken by the video part to the buffer of the factory encoder: count, sum, largest value |

The tool turns them into a section "Measurement over time" with averages, the weakest two minutes and a small table, so one sees when something dropped. Limits, said plainly:

- The delay is our own share only. What the factory encoder, the line to the cluster and the cluster add cannot be seen from the radio; only a video of the cluster shows that.
- The processor time of our part inside CarPlay is not in it, and there is no reading of the graphics processor: we know no reliable place where the radio gives it out.
- The first line of each kind comes two minutes after the debug file was found. The file lies in the memory of the radio, ends at 128 KB (about ten hours) and is gone when the radio is switched off.
- Without the debug file nothing of this is read or written. The cost with it: a few numbers read and one short line written every 40 seconds. Not yet run on a radio.

---

<a id="deutsch"></a>

# Protokolle lesen: `tools/diagnose.cjs` (beta.45)

## Protokolle bekommen

Debug-Daten werden **nur** gesammelt, wenn eine leere Datei `mst2-eu-debug` im obersten Ordner der SD-Karte liegt und die Karte steckt, bevor das Radio eingeschaltet wird. Die Datei allein bringt nichts auf die Karte: Die Teile sammeln im Speicher des Radios. Es gibt drei Wege, die Daten auf die Karte zu bekommen:

1. **Menü:** CarPlay AID > „Protokolle auf Karte". Es entsteht ein Ordner `logs-from-menu/run-N`. Ab 0.5.1.13 liegt darin `mst2-eu-version.txt` mit der installierten Version. Nicht möglich, solange der Boot-Schutz die Teile abgeschaltet hat (dann fehlt das Menü).
2. **Tester-Karte:** Die SD-Karte des Tester-Pakets trägt ein Protokoll-Skript, das bei jedem Start alles in Lauf-Ordner `sd_lauf<N>_<Kennung>` im Ordner `mst2d-carplay-aid` kopiert, auch wenn der Schutz ausgelöst hat. Die Karte installiert nur einmal: Bei jedem weiteren Start ändert sie nichts am Radio und schreibt nur Protokolle, sie kann also für den ganzen Test stecken bleiben. Dieses Skript gehört nicht zu diesem Repository; eine Karte, die nur aus dem Repository gebaut ist, hat keinen Logger.
3. **Von Hand** in einer Shell auf dem Radio (nur lesen und kopieren): `cp /persistence/mst2-eu-* /dev/shmem/mst2-eu-* <Ordner auf der Karte>/`

**Was in einem Protokoll-Ordner steht und was nicht (ab beta.45).** Ein Protokoll-Ordner ist so gemacht, dass man ihn weitergeben kann. Er enthält Zahlen und feste Wörter: keine Bilddaten, keine Position des Autos, keine Straßen- oder Zielnamen, keinen Namen des Telefons, keine FIN.

- Die Arbeitsdatei der Pfeile (`mst2-eu-rgi.state`) enthält im Radio bei laufender Route Straßennamen. In jeder Kopie fehlen die drei Zeilen `street=`, `after=` und `say=`. Eine Kopie von Hand (Weg 3) ist nicht gefiltert: diese Datei vor dem Weitergeben aus dem Ordner löschen.
- Das Systemprotokoll des Radios wird ohne seine Positionszeilen kopiert (die GPS-Sätze, die das Radio dem Telefon schickt) und ohne jede Zeile mit einer 17 Zeichen langen Folge in der Form einer FIN.
- Die Tester-Karte kopiert das eigene Verbindungsprotokoll des Radios nicht (`iap2.log`: Position, Name des Telefons) und keine Speicherabbilder abgestürzter Programme (`*.core`); sie vermerkt nur, dass es sie gibt.
- Weiterhin im Ordner, mit Absicht: der Softwarestand des Radios, die Version dieses Pakets, welche Kombi-Größe erkannt wurde, die Uhr des Radios, die Liste der laufenden Programme.
- Nur für den Besitzer des Autos: Liegt im obersten Ordner der Tester-Karte die Datei `mst2-eu-debug-full`, werden auch das Verbindungsprotokoll, das ungefilterte Systemprotokoll und die Speicherabbilder kopiert. So ein Ordner ist privat. Niemals veröffentlichen.
- **Ältere Ordner:** Ein Protokoll-Ordner von einer Karte bis beta.44 kann Straßennamen, Positionen, den Namen des Telefons und Speicherabbilder enthalten. Alte Ordner und Archive bitte löschen, nicht weitergeben, und den Anhang entfernen, falls einer an einem Issue hängt.

## Das Werkzeug

```sh
node tools/diagnose.cjs <Ordner> [<Ordner> ...] [--lang de|en|both] [--json]
```

`<Ordner>` ist ein Lauf-Ordner, der Ordner `mst2d-carplay-aid` von der Karte oder ein aus dem Menü gespeicherter Ordner (`logs-from-menu`; wird ab beta.44 gelesen, davor fand das Werkzeug diese nicht). Das Werkzeug liest nur. Braucht Node.js 22 oder neuer.

Für jeden Lauf gibt es Tabellen mit Schritten: **PASS** (belegt), **FAIL** (belegt nicht gegangen), **UNKNOWN** (keine Daten), **SKIP** (nicht erreicht):

| Abschnitt | Frage |
|---|---|
| Schutz | hat der Boot-Schutz ausgelöst, wurde der Start bestätigt? Zuerst lesen. |
| Allgemein | lief das Radio, sind die Zähler da? |
| Routenführung / Pfeile | Startanfrage gesendet, iPhone geantwortet, Relais, HMI veröffentlicht? |
| Kartenbild | Haken sitzen, Telefon bietet den Strom an, Bilder kommen, Richtung Kombi geschrieben? |
| Bildqualität | was das iPhone sendet und ob es sauber ankommt |
| Kombi-Anzeige | Übernahme des Werksstroms, Meldungen zwischen den Teilen |
| Messung im Verlauf | Prozessorlast, Bilder pro Sekunde und Verzögerung, alle zwei Minuten (ab beta.44) |

Unter jedem Fehlschritt steht, was der Zähler sagt und wo man als Nächstes hinsieht. Ob das Kombi die Karte wirklich zeigt, sieht nur ein Mensch; deshalb gehört zu jedem Bericht ein Foto.

## Die nützlichsten Zähler

| Datei (Kopie im Lauf-Ordner) | Zähler | Bedeutung |
|---|---|---|
| `hook_mst2-eu-stage-gate.txt` | `feed_buffer_bytes`, `feed_window_kind` | erkanntes Kombi |
| | `feed_way_now` | 0 = Werks-Encoder, 1 = Bild direkt |
| | `direct_size_refused` | direkter Weg abgelehnt, weil die Größe nicht passte |
| `hook_mst2-eu-stage-airplay.txt` | `display_cluster_kind`, `display_direct` | was dem Telefon angeboten wurde |
| `hook_mst2-eu-stage-rgisend.txt` | `tx_5200_total` | Startanfragen für die Routenführung |
| `hook_mst2-eu-stage-hmi.txt` | veröffentlicht / Fehler | was das HMI-Bündel weitergegeben hat |
| `hook_mst2-eu-stage-events.log` | - | alle Ereignisse in ihrer Reihenfolge |
| `journal_boot.txt` | - | Journal des Boot-Schutzes |

## Messung im Verlauf (ab beta.44)

Mit der Debug-Datei schreibt der HMI-Teil zusätzlich `mst2-eu-clusterview.log` (ab 0.5.1.11; Karten-Protokoll: `hook_mst2-eu-clusterview.log`): die Ansicht des Kombiinstruments, wie der Kombi-Dienst des Radios sie nennt (0 unbekannt, 1 normal, 2 groß), eine Zeile je Änderung, nur Zahlen. Ab 0.5.1.12 geht dieselbe Zahl an den CarPlay-Teil (`mst2-eu-clusterview.car`); er bittet das iPhone um die breitere Fläche für seine Hinweise, solange das 12,3-Zoll-Kombi die breite Ansicht zeigt (Ereignisse `updateViewArea sent` / `answered`, Zähler `view_area_*`). Steht in der Datei nur die Zeile `asked`, liefert das Auto den Wert nicht und es wird nichts gesendet. Ab 0.5.2.16 läuft dieser Teil auf jedem Radio (Menüschalter „Kombi-Ansicht folgen (Test)“, ab Werk an; die Datei `mst2-eu-viewtest` wird nicht mehr gebraucht); das Protokoll wird weiter nur mit der Debug-Datei geschrieben.

Mit der Debug-Datei schreibt der Bildteil zusätzlich `mst2-eu-measure.log` (Karten-Protokoll: `hook_mst2-eu-measure.log`). Darin stehen drei Arten von Zeilen. Jede Art kommt alle zwei Minuten, und die drei liegen 40 Sekunden auseinander, damit keine Messung läuft, während eine andere genommen wird.

| Zeile | Was sie für ihre zwei Minuten enthält |
|---|---|
| `cpu` | Prozessorzeit des NavigationServers (Arbeit des Werks plus unser Bildteil), des Decoder-Programms und die Leerlaufzeit beider Kerne. Ein nicht lesbarer Wert ist `-`; ab 0.5.1.2 endet die Zeile dann mit `why=` und einer Zahl (1 = das Radio bietet `ClockId` nicht an, 2 = `ClockTime` nicht, 4 = `ClockId` hat abgelehnt, 8 = `ClockTime` hat abgelehnt; die Zahlen addieren sich) |
| `pictures` | Einheiten vom iPhone, decodierte Bilder, neue Bilder am Encoder, Bilder des Encoders, längste Lücke, Arbeitszeit des Decoders |
| `delay` | Zeit vom iPhone-Bild im Bildteil bis in den Puffer des Werks-Encoders: Anzahl, Summe, größter Wert |

Das Werkzeug macht daraus einen Abschnitt „Messung im Verlauf“ mit Mittelwerten, den schwächsten zwei Minuten und einer kleinen Tabelle; so sieht man, wann etwas eingebrochen ist. Die Grenzen, klar gesagt:

- Die Verzögerung ist nur unser eigener Anteil. Was Werks-Encoder, Leitung zum Kombi und Kombi dazutun, ist vom Radio aus nicht zu sehen; das zeigt nur ein Video vom Kombi.
- Die Prozessorzeit unseres Teils im CarPlay-Programm ist nicht dabei, und die Last des Grafikprozessors wird nicht gelesen: Wir kennen keine verlässliche Stelle, an der das Radio sie ausgibt.
- Die erste Zeile jeder Art kommt zwei Minuten, nachdem die Debug-Datei gefunden wurde. Die Datei liegt im Speicher des Radios, endet bei 128 KB (etwa zehn Stunden) und ist nach dem Ausschalten weg.
- Ohne Debug-Datei wird davon nichts gelesen und nichts geschrieben. Der Aufwand mit ihr: alle 40 Sekunden ein paar Zahlen lesen und eine kurze Zeile schreiben. Noch auf keinem Radio gelaufen.
