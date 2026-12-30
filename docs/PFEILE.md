# Factory arrows in the cluster (beta.38)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

The cluster shows the arrow, the distance to the turn, the street and the arrival time of the **factory display**, filled with the route guidance of the iPhone. Reported working in one car with beta.38 (12.3 inch cluster, Apple Maps, [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8215551635)).

## The path of the data

1. **Start request:** the CarPlay part sends message 0x5200 to the iPhone. Without it the iPhone sends no guidance.
2. **iPhone:** answers with 0x5201 (route state, remaining time and distance), 0x5202 (turn: type, direction, streets, distance) and 0x5204 (lanes).
3. **Relay** (`libmst2_eu_ipod.so` in `mm-ipod`): keeps the route, decides whether something is shown and writes `/dev/shmem/mst2-eu-rgi.state`.
4. **HMI bundle:** reads the state every 250 ms and hands symbol, distance, bar, street line and remaining time to the factory navigation interface.
5. **Cluster:** shows what the factory interface gives it.

The map picture is a different path and is not touched by this part.

## Requirement

The package must be built with the start path **`kette`** (default of the target file). With `bildtest` the iPhone is never asked and no arrows appear.

## Behaviour

| Situation | What happens |
|---|---|
| iPhone silent for 45 s | the arrow is hidden; the route stays in memory and returns with the next message |
| Rerouting | the last arrow stays for up to 20 s |
| Arrival | the destination flag is shown for 5 s |
| Route ended | the last arrow stays 3 s, the route is forgotten after 30 s |
| Far before the turn | "follow the road"; the turn symbol appears inside 200 m (town), 400 m or 500 m (fast) |
| CarPlay unplugged | everything is taken back once |
| Five errors in 60 s | only the arrow part switches itself off for this run |

## Switches

`/dev/shmem/mst2-eu-feat-arrows` with first character `0` switches the arrows off. `/dev/shmem/mst2-eu-feat-turnto` with `c` shows the current street first. See [`SCHALTER.md`](SCHALTER.md).

## Open

Lanes, long drives, other map apps than Apple Maps and the 10.25 inch cluster are not confirmed yet. Reports are welcome.

Source: `native/delphi-qnx/src/rgi_start.c`, `relay.c`, `native/rgi`, `hmi/src/mst2/eu/cluster`.

---

<a id="deutsch"></a>

# Werks-Pfeile im Kombi (beta.38)

Das Kombi zeigt Pfeil, Entfernung bis zum Abbiegen, Straße und Ankunftszeit der **Werksanzeige**, gefüllt mit der Routenführung des iPhones. Aus einem Auto mit beta.38 als funktionierend gemeldet (12,3-Zoll-Kombi, Apple Karten, [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8215551635)).

## Der Weg der Daten

1. **Startanfrage:** der CarPlay-Teil sendet die Nachricht 0x5200 an das iPhone. Ohne sie schickt das iPhone keine Führung.
2. **iPhone:** antwortet mit 0x5201 (Routenzustand, Restzeit und -strecke), 0x5202 (Abbiegen: Art, Richtung, Straßen, Entfernung) und 0x5204 (Fahrspuren).
3. **Relais** (`libmst2_eu_ipod.so` in `mm-ipod`): merkt sich die Route, entscheidet, ob etwas gezeigt wird, und schreibt `/dev/shmem/mst2-eu-rgi.state`.
4. **HMI-Bündel:** liest den Zustand alle 250 ms und gibt Symbol, Entfernung, Balken, Straßenzeile und Restzeit an die Schnittstelle der Werksnavigation.
5. **Kombi:** zeigt, was die Werksschnittstelle liefert.

Das Kartenbild ist ein anderer Weg und wird von diesem Teil nicht berührt.

## Voraussetzung

Das Paket muss mit dem Startpfad **`kette`** gebaut sein (Standard der Zieldatei). Mit `bildtest` wird das iPhone nie gefragt, und es erscheinen keine Pfeile.

## Verhalten

| Lage | Was passiert |
|---|---|
| iPhone 45 s still | der Pfeil wird ausgeblendet; die Route bleibt gemerkt und kommt mit der nächsten Nachricht zurück |
| Neuberechnung | der letzte Pfeil bleibt bis zu 20 s |
| Ankunft | die Zielflagge steht 5 s |
| Route beendet | der letzte Pfeil bleibt 3 s, die Route wird nach 30 s vergessen |
| Weit vor dem Abbiegen | „Straße folgen"; das Abbiegesymbol kommt ab 200 m (Stadt), 400 m oder 500 m (schnell) |
| CarPlay abgesteckt | alles wird einmal zurückgenommen |
| Fünf Fehler in 60 s | nur der Pfeil-Teil schaltet sich für diesen Lauf ab |

## Schalter

`/dev/shmem/mst2-eu-feat-arrows` mit erstem Zeichen `0` schaltet die Pfeile aus. `/dev/shmem/mst2-eu-feat-turnto` mit `c` zeigt zuerst die aktuelle Straße. Siehe [`SCHALTER.md`](SCHALTER.md).

## Offen

Fahrspuren, lange Fahrten, andere Karten-Apps als Apple Karten und das 10,25-Zoll-Kombi sind noch nicht bestätigt. Berichte sind willkommen.

Quelle: `native/delphi-qnx/src/rgi_start.c`, `relay.c`, `native/rgi`, `hmi/src/mst2/eu/cluster`.
