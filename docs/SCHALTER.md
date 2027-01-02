# Switches and files (beta.38)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

Nothing here is needed to drive: without any file everything runs in its default setting. All switches are files. Normally the menu in the radio (tile "CarPlay AID") sets them for you.

## Where files live

| Place | Property |
|---|---|
| `/dev/shmem/` | RAM, gone after every switch-off |
| `/persistence/` | stays; journals of the protection, the menu settings, the recognised cluster |
| `/extbin/apps/mst2-eu-carplay-maps/` | stays; the installed parts |
| SD card (top folder) | read at every start while the card is inserted |

## The switches you may need

| File | Effect | Without the file |
|---|---|---|
| SD card: `mst2-eu-debug` | debug data are written (counters, event log, traces). Must be on the card before the radio is switched on. | no debug data at all |
| SD card: `mst2-eu-disable` | **kill switch:** all parts stand down from the start | parts work |
| `/persistence/mst2-eu-off` | the same kill switch, stays after switch-off, needs no card | parts work |
| `/dev/shmem/mst2-eu-disable` | the same kill switch until the next switch-off; also set by the boot protection when it trips | parts work |
| `/dev/shmem/mst2-eu-feat-direct` | "Picture directly": the phone's stream is carried unchanged in the factory stream (menu page "Advanced") | factory encoder |
| `/dev/shmem/mst2-eu-feat-arrows` | first character `0`: factory arrows off | arrows on |
| `/dev/shmem/mst2-eu-feat-turnto` | first character `c`: show the current street first | street the turn leads into |
| `/dev/shmem/mst2-eu-feat-nowplaying` | first character `0`: no title/artist/album in the cluster | on |
| `/dev/shmem/mst2-eu-feat-cover` | first character `0`: no cover art | on |
| `/dev/shmem/mst2-eu-feat-night` | map colours (no menu row since 0.5.2.17; the menu removes this file at every start, so it only serves fault finding by hand): `day`, `night`, `auto`, `car` (from beta.50: the car's day/night design read directly, file `mst2-eu-night.car`; from 0.5.1.13 `auto` uses that value too, so both do the same) | `auto` |
| `/dev/shmem/mst2-eu-feat-top` | upper edge of the area for the phone's sign and displays (menu "Upper map edge", from beta.49): `auto`, or a picture row as a number (the menu offers `0` to `160` in steps of 20) | `auto` |
| `/dev/shmem/mst2-eu-feat-bottom` | lower edge of the same area (menu "Lower map edge", from 0.5.1.10): `auto`, or the number of picture rows kept free at the bottom (the menu offers 0 to 160 in steps of 20). Without a file or with `auto`: the area ends at row 378 on the 12.3 inch cluster and at 300 on the 10.25 inch one. Not applied when fewer than 120 rows would be left. Counts from the next connection. |
| `/dev/shmem/mst2-eu-feat-side` | where the phone puts its turn card, arrival time and sign (menu "Display position", from 0.5.2.4): first character `l` = left half, `p` = centre, `r` = right half of the band between the dials. Without a file or with `auto` nothing changes. Not applied when a display file names its own safe area. Counts from the next connection on. |
| `/dev/shmem/mst2-eu-feat-views` | 12.3 inch: the phone's displays follow the two views of the cluster (menu "Follow the cluster view (test)", from 0.5.2.16): first character `0` = off, everything as before. Without a file or with anything else: on. Acts only when the cluster names its view, and from the next connection on. |
| `/dev/shmem/mst2-eu-feat-mainscale` | display scaling of the radio's own screen (menu row "Scaling (%)" under the heading "Radio screen (iOS 26+)", from 0.5.2.3): `110`, `115`, `120` or `125`. Without a file, with `100` or with any other content nothing is touched. The size in millimetres told to the phone is multiplied, the pixels stay; only iOS 26 and later react. Counts from the next connection on. |
| `/dev/shmem/mst2-eu-menu.off` | the tile "CarPlay AID" is removed from the main menu | tile shown |
| SD card folder `mst2d-carplay-aid/`: `mst2-eu-rearm` | lifts a tripped protection at the next run of the card (SD card of the tester package) | - |
| SD card folder `mst2d-carplay-aid/`: `mst2-eu-display.conf` | own display numbers for the phone (pixels, millimetres, frame rate) | numbers follow the recognised cluster |

The menu stores its choices in `/persistence/mst2-eu-menu.conf` and puts them back into RAM at every start.

## Picture ways

- **Factory encoder (default):** the phone picture is decoded and written into the input buffer of the factory encoder.
- **Picture directly:** least load, fastest. It falls back to the decoder by itself when the picture breaks off six times within a minute, or when the phone's stream does not have exactly the size of the cluster window (800×480 or 1010×376).

## Cluster recognition

No switch. The size of the factory encoder's input buffer decides: 576,000 bytes = AID 1 (800×480), 577,536 bytes = AID 2 (1010×376). Any other size: nothing is written. Result: `/persistence/mst2-eu-aid` (`1` or `2`).

## Start path (build setting)

`tools/build-stage.cjs --start-path=kette|bildtest`. The target file sets **`kette`**: the library on MediaHandler and the `[ident]` section in `iap2.cfg` are active, which the factory arrows need. `bildtest` leaves MediaHandler untouched and gives the map without arrows; it is only built when asked for by name (from 0.5.1.4 a target file without the entry gives `kette`). The value is recorded in `stage.conf` (`STARTPATH`).

Source of all names: `native/delphi-qnx/include`, `native/delphi-qnx/src`, `hmi/src`, `installer/`.

---

<a id="deutsch"></a>

# Schalter und Dateien (beta.38)

Zum Fahren ist nichts davon nötig: ohne jede Datei läuft alles in der Grundeinstellung. Alle Schalter sind Dateien. Im Normalfall setzt sie das Menü im Radio (Kachel „CarPlay AID").

## Wo Dateien liegen

| Ort | Eigenschaft |
|---|---|
| `/dev/shmem/` | Arbeitsspeicher, nach jedem Ausschalten weg |
| `/persistence/` | bleibt; Journale des Schutzes, Menü-Einstellungen, erkanntes Kombi |
| `/extbin/apps/mst2-eu-carplay-maps/` | bleibt; die installierten Teile |
| SD-Karte (oberster Ordner) | wird bei jedem Start gelesen, solange die Karte steckt |

## Die Schalter, die man brauchen kann

| Datei | Wirkung | Ohne die Datei |
|---|---|---|
| SD-Karte: `mst2-eu-debug` | Debug-Daten werden geschrieben (Zähler, Ereignisse, Spuren). Muss auf der Karte liegen, bevor das Radio eingeschaltet wird. | gar keine Debug-Daten |
| SD-Karte: `mst2-eu-disable` | **Notschalter:** alle Teile bleiben vom Start an aus | Teile arbeiten |
| `/persistence/mst2-eu-off` | derselbe Notschalter, bleibt nach dem Ausschalten, braucht keine Karte | Teile arbeiten |
| `/dev/shmem/mst2-eu-disable` | derselbe Notschalter bis zum nächsten Ausschalten; setzt auch der Boot-Schutz, wenn er auslöst | Teile arbeiten |
| `/dev/shmem/mst2-eu-feat-direct` | „Bild direkt": der Strom des Telefons wird unverändert im Werksstrom getragen (Menüseite „Erweitert") | Werks-Encoder |
| `/dev/shmem/mst2-eu-feat-arrows` | erstes Zeichen `0`: Werks-Pfeile aus | Pfeile an |
| `/dev/shmem/mst2-eu-feat-turnto` | erstes Zeichen `c`: zuerst die aktuelle Straße zeigen | Straße, in die abgebogen wird |
| `/dev/shmem/mst2-eu-feat-nowplaying` | erstes Zeichen `0`: kein Titel/Interpret/Album im Kombi | an |
| `/dev/shmem/mst2-eu-feat-cover` | erstes Zeichen `0`: kein Cover | an |
| `/dev/shmem/mst2-eu-feat-night` | Kartenfarben (seit 0.5.2.17 keine Menüzeile mehr; das Menü entfernt diese Datei bei jedem Start, sie dient nur noch der Fehlersuche von Hand): `day`, `night`, `auto`, `car` (ab beta.50: das Tag-/Nacht-Design des Autos direkt gelesen, Datei `mst2-eu-night.car`; ab 0.5.1.13 nimmt auch `auto` diesen Wert, beide tun dasselbe) | `auto` |
| `/dev/shmem/mst2-eu-feat-top` | Oberkante des Bereichs für Schild und Anzeigen des Telefons (Menü „Oberer Kartenrand", ab beta.49): `auto` oder eine Bildzeile als Zahl (das Menü bietet `0` bis `160` in 20er-Schritten) | `auto` |
| `/dev/shmem/mst2-eu-feat-bottom` | Unterkante desselben Bereichs (Menü „Unterer Kartenrand", ab 0.5.1.10): `auto` oder die Zahl der Bildzeilen, die unten frei bleiben (das Menü bietet 0 bis 160 in 20er-Schritten). Ohne Datei oder mit `auto`: am 12,3-Zoll-Kombi endet der Bereich bei Zeile 378, am 10,25-Zoll-Kombi bei 300. Wird nicht angewendet, wenn weniger als 120 Zeilen blieben. Wirkt bei der nächsten Verbindung. |
| `/dev/shmem/mst2-eu-feat-side` | wohin das Telefon Abbiegekarte, Ankunftszeit und Schild setzt (Menü „Lage der Anzeigen", ab 0.5.2.4): erstes Zeichen `l` = linke Hälfte, `p` = Mitte, `r` = rechte Hälfte des Streifens zwischen den Rundinstrumenten. Ohne Datei oder mit `auto` ändert sich nichts. Wird nicht angewendet, wenn eine Anzeige-Datei einen eigenen Bereich nennt. Wirkt ab der nächsten Verbindung. |
| `/dev/shmem/mst2-eu-feat-views` | 12,3 Zoll: die Anzeigen des Telefons folgen den zwei Ansichten des Kombis (Menü „Kombi-Ansicht folgen (Test)“, ab 0.5.2.16): erstes Zeichen `0` = aus, alles wie vorher. Ohne Datei oder mit etwas anderem: an. Wirkt nur, wenn das Kombi seine Ansicht nennt, und ab der nächsten Verbindung. |
| `/dev/shmem/mst2-eu-feat-mainscale` | Anzeige-Skalierung des Radio-Bildschirms (Menüzeile „Skalierung (%)" unter der Überschrift „Radio-Bildschirm (iOS 26+)", ab 0.5.2.3): `110`, `115`, `120` oder `125`. Ohne Datei, mit `100` oder mit anderem Inhalt wird nichts angefasst. Die dem Telefon genannte Größe in Millimetern wird malgenommen, die Pixel bleiben; nur iOS 26 und neuer reagieren. Wirkt ab der nächsten Verbindung. |
| `/dev/shmem/mst2-eu-menu.off` | die Kachel „CarPlay AID" verschwindet aus dem Hauptmenü | Kachel sichtbar |
| SD-Karten-Ordner `mst2d-carplay-aid/`: `mst2-eu-rearm` | hebt einen ausgelösten Schutz beim nächsten Lauf der Karte auf (SD-Karte des Tester-Pakets) | - |
| SD-Karten-Ordner `mst2d-carplay-aid/`: `mst2-eu-display.conf` | eigene Anzeigewerte für das Telefon (Pixel, Millimeter, Bildrate) | Werte folgen dem erkannten Kombi |

Das Menü speichert seine Auswahl in `/persistence/mst2-eu-menu.conf` und stellt sie bei jedem Start wieder her.

## Bildwege

- **Werks-Encoder (Standard):** das Telefonbild wird dekodiert und in den Eingabepuffer des Werks-Encoders geschrieben.
- **Bild direkt:** geringste Last, am schnellsten. Geht von selbst auf den Decoder zurück, wenn das Bild sechsmal in einer Minute abreißt oder der Strom des Telefons nicht genau die Größe des Kombi-Fensters hat (800×480 oder 1010×376).

## Kombi-Erkennung

Kein Schalter. Die Größe des Encoder-Eingabepuffers entscheidet: 576.000 Byte = AID 1 (800×480), 577.536 Byte = AID 2 (1010×376). Jede andere Größe: es wird nichts geschrieben. Ergebnis: `/persistence/mst2-eu-aid` (`1` oder `2`).

## Startpfad (Bau-Einstellung)

`tools/build-stage.cjs --start-path=kette|bildtest`. Die Zieldatei setzt **`kette`**: die Bibliothek am MediaHandler und der Abschnitt `[ident]` in `iap2.cfg` sind aktiv, das brauchen die Werks-Pfeile. `bildtest` lässt den MediaHandler unberührt und liefert die Karte ohne Pfeile; er wird nur noch gebaut, wenn man ihn beim Namen nennt (ab 0.5.1.4 ergibt eine Zieldatei ohne den Eintrag `kette`). Der Wert steht in `stage.conf` (`STARTPATH`).

Quelle aller Namen: `native/delphi-qnx/include`, `native/delphi-qnx/src`, `hmi/src`, `installer/`.
