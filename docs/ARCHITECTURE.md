# Architecture (beta.38)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

The mod adds three things to the stock software of `MST2_EU_VW_P0879D`: the CarPlay **map picture** in the cluster, the **factory arrows** fed by the iPhone, and the **track text**. Every part sits as a small library or bundle inside a stock program; no stock program is replaced.

## The paths at a glance

```mermaid
flowchart LR
    phone["iPhone<br/>(CarPlay by cable)"]

    subgraph radio["Radio MST2_EU_VW_P0879D"]
        direction LR
        subgraph cp["Program CarPlay"]
            airplay["libmst2_eu_airplay.so<br/>reads the map stream (stream 111),<br/>offers the cluster's picture size,<br/>asks the phone for route guidance"]
        end
        subgraph nav["Program NavigationServer"]
            gate["libmst2_eu_video_gate.so<br/>takes the latest picture"]
            dec["mst2-eu-decoder<br/>(own program, H.264 decoder)"]
            enc["Factory encoder<br/>(input buffer)"]
            direct["Picture directly<br/>(menu switch, off by default)"]
        end
        subgraph ipod["Program mm-ipod"]
            relay["libmst2_eu_ipod.so<br/>decodes the route guidance messages"]
        end
        subgraph hmi["HMI (Java)"]
            bundle["mst2-eu-rgi-hmi.jar<br/>arrows, track text, menu"]
            navapi["Factory navigation display"]
        end
        most["Factory video stream<br/>over MOST"]
    end

    cluster["Cluster<br/>AID 1 or AID 2"]

    phone -- "map picture" --> airplay
    airplay -- "shared memory" --> gate
    gate --> dec --> enc --> most
    gate -. "same size as the cluster window" .-> direct -.-> most
    most -- "map window" --> cluster

    phone -- "route guidance" --> relay
    relay -- "state file" --> bundle --> navapi
    navapi -- "arrows, distance, street, arrival time" --> cluster

    phone -- "now playing" --> bundle
```

Solid lines are the default. The dotted line is the menu switch "Picture directly".

## Map picture

1. **CarPlay program** (`libmst2_eu_airplay.so`): tells the iPhone the size of the cluster window, reads the second CarPlay screen (stream 111) and puts the latest picture into a shared memory slot.
2. **NavigationServer** (`libmst2_eu_video_gate.so`): hands the picture to the decoder program `mst2-eu-decoder` (FFmpeg, H.264 only, not in this repository). A watcher restarts the decoder if it stops.
3. **Factory encoder** (`src/ve_feed.c`): the decoded picture is written into the input buffer of the radio's own encoder. Encoder, timing and stream stay the factory's.
4. **Fallback:** without a fresh phone picture, with an unknown buffer size or without the hook, nothing is written and the factory map stays.

**Picture directly** (menu switch): the phone's stream is carried unchanged in the factory stream. Faster and less load, used only when the stream has exactly the size of the cluster window; otherwise the decoder takes that connection.

**Which cluster:** the size of the encoder's input buffer tells it (576,000 bytes = AID 1, 800×480; 577,536 bytes = AID 2, 1010×376). The result is kept in `/persistence/mst2-eu-aid`.

## Factory arrows

1. The CarPlay part asks the iPhone to send route guidance (message 0x5200).
2. `libmst2_eu_launch.so` (on the program MediaHandler) brings `libmst2_eu_ipod.so` into `mm-ipod`. It reads only the route guidance messages (group 0x52); everything else stays with the stock software.
3. The decoded state goes into `/dev/shmem/mst2-eu-rgi.state`.
4. The HMI bundle reads it and hands arrow, distance, street and arrival time to the display of the factory navigation, which sends them to the cluster.

This needs the start path `kette` (the default of the target file). Details: [`PFEILE.md`](PFEILE.md).

## Track text and menu

The HMI bundle reads `/pps/iap2/nowplaying` and shows title, artist and album in the cluster. The tile "CarPlay AID" in the radio menu stores its choices in `/persistence/mst2-eu-menu.conf`. Menu source: [`third_party/tetesh-mod-menu/`](../third_party/tetesh-mod-menu/) (own licence).

## Safety

- **Target lock:** the builder and the installer compare every radio file with [`targets/MST2_EU_VW_P0879D.json`](../targets). Each hook also checks address and first instructions before it changes anything. A mismatch is a hard stop.
- **Boot protection:** a small journal on `/persistence` counts starts that were not confirmed and switches every part off after too many. The CarPlay hooks are switched on in levels, factory CarPlay always works first. Details: [`SCHUTZ.md`](SCHUTZ.md).
- **Switches:** every part can be switched off by a file. List: [`SCHALTER.md`](SCHALTER.md).
- **Debug data** are written only when the file `mst2-eu-debug` lies on the SD card. Reading them: [`DIAGNOSE.md`](DIAGNOSE.md).

## What is changed on the radio

| File | Change |
|---|---|
| `/etc/procman_core.cfg` | our libraries are loaded with NavigationServer, CarPlay and MediaHandler; same length and CRC32 as the original |
| `/extbin/apps/hmi/HMI/runHMI.sh` | our jar on the class path; same length and CRC32 as the original |
| `/extbin/apps/hmi/HMI/config/bundles.properties` | our bundle is started |
| `/extbin/apps/cfg/iap2.cfg` | route guidance and now-playing switched on |

Our own files: `/extbin/apps/mst2-eu-carplay-maps`; backup on the radio: `/extbin/apps/mst2-eu-carplay-maps-backup`; small state files under `/persistence/mst2-eu-*`. The uninstaller restores the four originals and removes all of it.

---

<a id="deutsch"></a>

# Architektur (beta.38)

Die Erweiterung fügt der Originalsoftware von `MST2_EU_VW_P0879D` drei Dinge hinzu: das **Kartenbild** von CarPlay im Kombi, die **Werks-Pfeile**, gespeist vom iPhone, und den **Titeltext**. Jeder Teil sitzt als kleine Bibliothek oder als Bündel in einem Werksprogramm; kein Werksprogramm wird ersetzt.

## Die Wege im Überblick

Die Grafik steht oben im englischen Teil ([The paths at a glance](#the-paths-at-a-glance)). Durchgezogene Linien sind der Standard, die gestrichelte Linie ist der Menüschalter „Bild direkt".

## Kartenbild

1. **Programm CarPlay** (`libmst2_eu_airplay.so`): nennt dem iPhone die Größe des Kombi-Fensters, liest den zweiten CarPlay-Bildschirm (Strom 111) und legt das neueste Bild in einen gemeinsamen Speicher.
2. **NavigationServer** (`libmst2_eu_video_gate.so`): gibt das Bild an das Decoder-Programm `mst2-eu-decoder` (FFmpeg, nur H.264, nicht in diesem Repository). Ein Wächter startet den Decoder neu, wenn er stehen bleibt.
3. **Werks-Encoder** (`src/ve_feed.c`): das dekodierte Bild wird in den Eingabepuffer des radioeigenen Encoders geschrieben. Encoder, Takt und Strom bleiben die des Werks.
4. **Rückfall:** ohne frisches Telefonbild, bei unbekannter Puffergröße oder ohne den Haken wird nichts geschrieben, und die Werkskarte bleibt.

**Bild direkt** (Menüschalter): der Strom des Telefons wird unverändert im Werksstrom getragen. Schneller und weniger Last, aber nur, wenn der Strom genau die Größe des Kombi-Fensters hat; sonst übernimmt für diese Verbindung der Decoder.

**Welches Kombi:** das sagt die Größe des Encoder-Eingabepuffers (576.000 Byte = AID 1, 800×480; 577.536 Byte = AID 2, 1010×376). Das Ergebnis steht in `/persistence/mst2-eu-aid`.

## Werks-Pfeile

1. Der CarPlay-Teil bittet das iPhone, die Routenführung zu senden (Nachricht 0x5200).
2. `libmst2_eu_launch.so` (am Programm MediaHandler) bringt `libmst2_eu_ipod.so` in `mm-ipod`. Sie liest nur die Nachrichten der Routenführung (Gruppe 0x52); alles andere bleibt bei der Werkssoftware.
3. Der dekodierte Zustand steht in `/dev/shmem/mst2-eu-rgi.state`.
4. Das HMI-Bündel liest ihn und gibt Pfeil, Entfernung, Straße und Ankunftszeit an die Anzeige der Werksnavigation, die sie ans Kombi sendet.

Dafür ist der Startpfad `kette` nötig (Standard der Zieldatei). Einzelheiten: [`PFEILE.md`](PFEILE.md).

## Titeltext und Menü

Das HMI-Bündel liest `/pps/iap2/nowplaying` und zeigt Titel, Interpret und Album im Kombi. Die Kachel „CarPlay AID" im Radiomenü speichert ihre Auswahl in `/persistence/mst2-eu-menu.conf`. Quelltext des Menüs: [`third_party/tetesh-mod-menu/`](../third_party/tetesh-mod-menu/) (eigene Lizenz).

## Sicherheit

- **Bindung ans Gerät:** Bauwerkzeug und Installer vergleichen jede Datei des Radios mit [`targets/MST2_EU_VW_P0879D.json`](../targets). Jeder Haken prüft außerdem Adresse und erste Befehle, bevor er etwas ändert. Eine Abweichung ist ein harter Stopp.
- **Boot-Schutz:** ein kleines Journal auf `/persistence` zählt unbestätigte Starts und schaltet nach zu vielen jeden Teil ab. Die CarPlay-Haken werden in Stufen zugeschaltet, Werks-CarPlay geht immer zuerst. Einzelheiten: [`SCHUTZ.md`](SCHUTZ.md).
- **Schalter:** jeder Teil lässt sich über eine Datei abschalten. Liste: [`SCHALTER.md`](SCHALTER.md).
- **Debug-Daten** entstehen nur, wenn die Datei `mst2-eu-debug` auf der SD-Karte liegt. Auswertung: [`DIAGNOSE.md`](DIAGNOSE.md).

## Was am Radio geändert wird

| Datei | Änderung |
|---|---|
| `/etc/procman_core.cfg` | unsere Bibliotheken werden mit NavigationServer, CarPlay und MediaHandler geladen; gleiche Länge und CRC32 wie das Original |
| `/extbin/apps/hmi/HMI/runHMI.sh` | unser Jar im Klassenpfad; gleiche Länge und CRC32 wie das Original |
| `/extbin/apps/hmi/HMI/config/bundles.properties` | unser Bündel wird gestartet |
| `/extbin/apps/cfg/iap2.cfg` | Routenführung und Titelanzeige eingeschaltet |

Unsere eigenen Dateien: `/extbin/apps/mst2-eu-carplay-maps`; Sicherung auf dem Radio: `/extbin/apps/mst2-eu-carplay-maps-backup`; kleine Zustandsdateien unter `/persistence/mst2-eu-*`. Der Deinstaller stellt die vier Originale wieder her und entfernt alles davon.
