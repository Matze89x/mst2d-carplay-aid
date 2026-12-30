# For testers (beta.38)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

Testers with exactly this radio are very welcome. Every report moves the project forward.

> At your own risk. The project changes startup files of the radio and can cause a boot loop. Keep the original firmware ready in case nothing works any more.

## Check first

| | Must be |
|---|---|
| Radio | **3Q0 035 864 C**, software `MST2_EU_VW_P0879D`, MU 0879 (version screen). Every other software is refused. |
| Cluster | AID 1 (12.3 inch) or AID 2 (10.25 inch). Driven so far: `5NA 920 791 B`, `3G0 920 795 B`, `2G0 920 790 B`. |
| Access | the radio is already unlocked (MST2 activator by Congo & Duke, not part of this project), or you have a root shell |
| SD card | FAT32, writable |

## The simple way with two SD cards

Step-by-step instructions: [`tester/README_EN.txt`](tester/README_EN.txt), report form: [`tester/REPORT_TEMPLATE.txt`](tester/REPORT_TEMPLATE.txt). The card contents are built from this repository (README, "Build").

1. Put an empty file `mst2-eu-debug` into the top folder of card 1. Without it no logs are written.
2. Car parked, stable power, iPhone unplugged. Insert card 1 and wait for the result.
3. Remove the card and restart the radio by hand. **Let this first start run for at least 2 minutes.**
4. Wait about 10 minutes without an iPhone: does the radio stay up?
5. Connect the iPhone by cable, start CarPlay and a route in Apple Maps. Set the cluster to its map view.
6. When you are done testing, or **before any software update of the radio**, uninstall with card 2.

## What to watch

- Does the map appear in the cluster? Sharp, right size, right colours by day and night?
- Do the factory arrows, distance, street and arrival time appear, and do they follow at turns and roundabouts?
- Title and artist in the cluster?
- After unplugging the iPhone: does the factory map come back?
- Any restart, black window or frozen picture, with the time?
- Both picture ways: default, then the menu switch "Picture directly" (tile "CarPlay AID", page "Picture and speed").

## What to send

- The whole folder `mst2d-carplay-aid` from the card as one ZIP. Delete nothing, tidy up nothing.
- Car, model year, part number, hardware and software version of radio and cluster. **No VIN, no serial numbers.**
- iPhone model, iOS version, map app.
- Photos of the cluster with the clock readable.
- A few sentences on what you did and what happened.

Reports go into an [issue](https://github.com/Matze89x/mst2d-carplay-aid/issues). Partial results help too: arrows without a map, a black map, a frozen picture each point to a different place.

---

<a id="deutsch"></a>

# Für Tester (beta.38)

Tester mit genau diesem Radio sind sehr willkommen. Jeder Bericht bringt das Projekt weiter.

> Auf eigene Gefahr. Das Projekt ändert Startdateien des Radios und kann eine Boot-Schleife auslösen. Die Original-Firmware bereithalten, falls gar nichts mehr geht.

## Zuerst prüfen

| | Muss sein |
|---|---|
| Radio | **3Q0 035 864 C**, Software `MST2_EU_VW_P0879D`, MU 0879 (Versionsbildschirm). Jede andere Software wird abgelehnt. |
| Kombi | AID 1 (12,3 Zoll) oder AID 2 (10,25 Zoll). Bisher gefahren: `5NA 920 791 B`, `3G0 920 795 B`, `2G0 920 790 B`. |
| Zugang | das Radio ist schon freigeschaltet (MST2-Aktivator von Congo & Duke, nicht Teil dieses Projekts), oder es gibt einen Root-Zugang |
| SD-Karte | FAT32, beschreibbar |

## Der einfache Weg mit zwei SD-Karten

Schritt-für-Schritt-Anleitung: [`tester/ANLEITUNG_DE.txt`](tester/ANLEITUNG_DE.txt), Rückmeldebogen: [`tester/REPORT_TEMPLATE.txt`](tester/REPORT_TEMPLATE.txt). Die Karten-Inhalte baut man aus diesem Repository (README, „Bauen").

1. Eine leere Datei `mst2-eu-debug` in den obersten Ordner von Karte 1 legen. Ohne sie entstehen keine Protokolle.
2. Auto steht, stabile Stromversorgung, iPhone abgesteckt. Karte 1 einstecken und das Ergebnis abwarten.
3. Karte entfernen und das Radio von Hand neu starten. **Diesen ersten Start mindestens 2 Minuten laufen lassen.**
4. Etwa 10 Minuten ohne iPhone warten: bleibt das Radio oben?
5. iPhone per Kabel anschließen, CarPlay und eine Route in Apple Karten starten. Das Kombi auf die Kartenansicht stellen.
6. Nach dem Testen oder **vor jedem Software-Update des Radios** mit Karte 2 deinstallieren.

## Worauf achten

- Erscheint die Karte im Kombi? Scharf, richtige Größe, richtige Farben bei Tag und Nacht?
- Erscheinen Werks-Pfeile, Entfernung, Straße und Ankunftszeit, und folgen sie beim Abbiegen und im Kreisverkehr?
- Titel und Interpret im Kombi?
- Nach dem Abstecken des iPhones: kommt die Werkskarte zurück?
- Neustart, schwarzes Fenster oder eingefrorenes Bild, mit Uhrzeit?
- Beide Bildwege: Standard, danach der Menüschalter „Bild direkt" (Kachel „CarPlay AID", Seite „Bild und Tempo").

## Was schicken

- Den ganzen Ordner `mst2d-carplay-aid` von der Karte als ein ZIP. Nichts löschen, nichts aufräumen.
- Auto, Baujahr, Teilenummer, Hardware- und Softwarestand von Radio und Kombi. **Keine Fahrgestellnummer, keine Seriennummern.**
- iPhone-Modell, iOS-Version, Karten-App.
- Fotos vom Kombi mit lesbarer Uhrzeit.
- Ein paar Sätze, was gemacht wurde und was passiert ist.

Berichte gehören in ein [Issue](https://github.com/Matze89x/mst2d-carplay-aid/issues). Auch Teilergebnisse helfen: Pfeile ohne Karte, schwarze Karte, eingefrorenes Bild zeigen jeweils auf eine andere Stelle.
