# Picture quality and frame rate (beta.38)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

## What decides the picture

1. **The iPhone** decides what it sends. We tell it the size of the cluster window (800×480 or 1010×376) and a frame rate; it follows the size and may send fewer pictures.
2. **The way through the radio:** factory encoder (default) or "Picture directly" (menu switch).
3. **The cluster** decodes the factory stream and draws the map window.

## Measured in cars

All from [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), 10.25 inch cluster unless said otherwise.

| Way | Drive | New pictures/s | Seen |
|---|---|---|---|
| Factory encoder | C, 666 s | 11.2 | no crash, longest gap 2.8 s |
| Factory encoder | D1, 1450 s | 9.8 | longest gap 0.4 s |
| Factory encoder | D3, 309 s | 10.1 | longest gap 0.37 s |
| Factory encoder | 12.3 inch, beta.28 (old decoder) | about 6 | hung once, one restart |
| Picture directly | F, 607 s | 15.3 in the last 10 s | no gaps |
| Picture directly | G, 425 s, standing | 14.6 in the last 10 s | colour test, not a normal drive |

The factory encoder is called about 12.6 times a second in the radio, so the default way cannot pass on more.

## Settings without an own choice

| Cluster | Factory encoder | Picture directly |
|---|---|---|
| 12.3 inch (AID 1) | 12 pictures/s offered (0.5.0: 20; measured in two cars, see the changelog of 0.5.1.8) | 20 (not confirmed in a car) |
| 10.25 inch (AID 2) | 12 | 15 |

## What protects the picture

- A picture of the wrong size is never shown: the direct way checks the stream size, otherwise the decoder fits the picture to the window.
- Without a fresh phone picture the factory map is left untouched.
- The decoder runs as a program of its own; when it stops, a watcher restarts it and the radio keeps running.
- When the picture breaks off six times within a minute, the direct way goes back to the decoder.

## Not known yet

Picture faults (blocks, stripes, stutter) cannot be measured from the counters; a photo or short video with the minute of the drive helps. Latency against the radio screen has not been measured.

---

<a id="deutsch"></a>

# Bildqualität und Bildrate (beta.38)

## Was das Bild bestimmt

1. **Das iPhone** entscheidet, was es sendet. Wir nennen ihm die Größe des Kombi-Fensters (800×480 oder 1010×376) und eine Bildrate; an die Größe hält es sich, Bilder darf es weniger senden.
2. **Der Weg durchs Radio:** Werks-Encoder (Standard) oder „Bild direkt" (Menüschalter).
3. **Das Kombi** dekodiert den Werksstrom und zeichnet das Kartenfenster.

## In Autos gemessen

Alles aus [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), 10,25-Zoll-Kombi, wenn nichts anderes dasteht.

| Weg | Fahrt | Neue Bilder/s | Beobachtet |
|---|---|---|---|
| Werks-Encoder | C, 666 s | 11,2 | kein Absturz, längste Lücke 2,8 s |
| Werks-Encoder | D1, 1450 s | 9,8 | längste Lücke 0,4 s |
| Werks-Encoder | D3, 309 s | 10,1 | längste Lücke 0,37 s |
| Werks-Encoder | 12,3 Zoll, beta.28 (alter Decoder) | etwa 6 | einmal gehangen, ein Neustart |
| Bild direkt | F, 607 s | 15,3 in den letzten 10 s | keine Lücken |
| Bild direkt | G, 425 s, im Stand | 14,6 in den letzten 10 s | Farbtest, keine normale Fahrt |

Der Werks-Encoder wird im Radio etwa 12,6-mal pro Sekunde aufgerufen, mehr kann der Standardweg nicht weitergeben.

## Einstellungen ohne eigene Wahl

| Kombi | Werks-Encoder | Bild direkt |
|---|---|---|
| 12,3 Zoll (AID 1) | 12 Bilder/s angeboten (0.5.0: 20; gemessen in zwei Autos, siehe Änderungsprotokoll zu 0.5.1.8) | 20 (im Auto nicht bestätigt) |
| 10,25 Zoll (AID 2) | 12 | 15 |

## Was das Bild schützt

- Ein Bild falscher Größe wird nie gezeigt: der direkte Weg prüft die Stromgröße, sonst passt der Decoder das Bild ans Fenster an.
- Ohne frisches Telefonbild bleibt die Werkskarte unberührt.
- Der Decoder läuft als eigenes Programm; bleibt er stehen, startet ihn ein Wächter neu, und das Radio läuft weiter.
- Reißt das Bild sechsmal in einer Minute ab, geht der direkte Weg auf den Decoder zurück.

## Noch nicht bekannt

Bildfehler (Klötzchen, Streifen, Ruckeln) lassen sich aus den Zählern nicht messen; ein Foto oder kurzes Video mit der Minute der Fahrt hilft. Die Verzögerung gegenüber dem Radiobildschirm ist nicht gemessen.
