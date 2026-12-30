# Reading the logs: `tools/diagnose.cjs` (beta.38)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

## Getting logs

Debug data are collected **only** when an empty file `mst2-eu-debug` lies in the top folder of the SD card and the card is inserted before the radio is switched on. The file alone does not put anything on the card: the parts collect in the memory of the radio. There are three ways to get the data onto the card:

1. **Menu:** CarPlay AID > "Save logs to card". It writes a folder `logs-from-menu/run-N`. Not available while the boot protection has switched the parts off (the menu is gone then).
2. **Tester card:** the SD card of the tester package carries a logging script that copies everything into run folders `sd_lauf<N>_<id>` inside `mst2d-carplay-aid` at every start, also when the protection has tripped. This script is not part of this repository; a card built from the repository alone has no logger.
3. **By hand** from a shell on the radio (read and copy only): `cp /persistence/mst2-eu-* /dev/shmem/mst2-eu-* <folder on the card>/`

Only numbers and fixed words are written: no picture data, no positions, no names.

## The tool

```sh
node tools/diagnose.cjs <folder> [<folder> ...] [--lang de|en|both] [--json]
```

`<folder>` is a run folder or the folder `mst2d-carplay-aid` from the card. The tool only reads. Needs Node.js 22 or newer.

For every run it prints tables of steps with **PASS** (proven), **FAIL** (proven not to have worked), **UNKNOWN** (no data) and **SKIP** (not reached):

| Section | Question |
|---|---|
| Protection | has the boot protection tripped, was the start confirmed? Read this first. |
| General | did the radio run, are the counters present? |
| Route guidance / Arrows | start request sent, iPhone answered, relay, HMI published? |
| Map picture | hooks in place, phone offered the stream, pictures arrive, written towards the cluster? |
| Picture quality | what the iPhone sends and whether it arrives cleanly |
| Cluster display | takeover of the factory stream, messages between the parts |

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

---

<a id="deutsch"></a>

# Protokolle lesen: `tools/diagnose.cjs` (beta.38)

## Protokolle bekommen

Debug-Daten werden **nur** gesammelt, wenn eine leere Datei `mst2-eu-debug` im obersten Ordner der SD-Karte liegt und die Karte steckt, bevor das Radio eingeschaltet wird. Die Datei allein bringt nichts auf die Karte: Die Teile sammeln im Speicher des Radios. Es gibt drei Wege, die Daten auf die Karte zu bekommen:

1. **Menü:** CarPlay AID > „Protokolle auf Karte". Es entsteht ein Ordner `logs-from-menu/run-N`. Nicht möglich, solange der Boot-Schutz die Teile abgeschaltet hat (dann fehlt das Menü).
2. **Tester-Karte:** Die SD-Karte des Tester-Pakets trägt ein Protokoll-Skript, das bei jedem Start alles in Lauf-Ordner `sd_lauf<N>_<Kennung>` im Ordner `mst2d-carplay-aid` kopiert, auch wenn der Schutz ausgelöst hat. Dieses Skript gehört nicht zu diesem Repository; eine Karte, die nur aus dem Repository gebaut ist, hat keinen Logger.
3. **Von Hand** in einer Shell auf dem Radio (nur lesen und kopieren): `cp /persistence/mst2-eu-* /dev/shmem/mst2-eu-* <Ordner auf der Karte>/`

Geschrieben werden nur Zahlen und feste Wörter: keine Bilddaten, keine Positionen, keine Namen.

## Das Werkzeug

```sh
node tools/diagnose.cjs <Ordner> [<Ordner> ...] [--lang de|en|both] [--json]
```

`<Ordner>` ist ein Lauf-Ordner oder der Ordner `mst2d-carplay-aid` von der Karte. Das Werkzeug liest nur. Braucht Node.js 22 oder neuer.

Für jeden Lauf gibt es Tabellen mit Schritten: **PASS** (belegt), **FAIL** (belegt nicht gegangen), **UNKNOWN** (keine Daten), **SKIP** (nicht erreicht):

| Abschnitt | Frage |
|---|---|
| Schutz | hat der Boot-Schutz ausgelöst, wurde der Start bestätigt? Zuerst lesen. |
| Allgemein | lief das Radio, sind die Zähler da? |
| Routenführung / Pfeile | Startanfrage gesendet, iPhone geantwortet, Relais, HMI veröffentlicht? |
| Kartenbild | Haken sitzen, Telefon bietet den Strom an, Bilder kommen, Richtung Kombi geschrieben? |
| Bildqualität | was das iPhone sendet und ob es sauber ankommt |
| Kombi-Anzeige | Übernahme des Werksstroms, Meldungen zwischen den Teilen |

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
