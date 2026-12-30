# Video profile of the own stream (reserve)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

Since beta.28 the map picture goes through the **factory encoder**, so the radio's own stream format is used and no profile has to be chosen. This page concerns only the reserve way in which our video part writes its own transport stream (switch `/dev/shmem/mst2-eu-carrier.off`).

- **Profile W (default of that way):** a paced stream at a constant rate, close to the factory stream (a block of 34 packets every 13 ms).
- **Profile U:** the earlier form, each picture written as it arrives.
- The numbers can be changed with a file `mst2-eu-ts.conf` in the folder `mst2d-carplay-aid` of the SD card.

Source: `native/video/src/dcc_tsf.c`, `native/video/include/dcc_tsf.h`.

---

<a id="deutsch"></a>

# Videoprofil des eigenen Stroms (Reserve)

Seit beta.28 läuft das Kartenbild über den **Werks-Encoder**, damit gilt das Stromformat des Radios, und es muss kein Profil gewählt werden. Diese Seite betrifft nur den Reserveweg, bei dem unser Videoteil seinen eigenen Transportstrom schreibt (Schalter `/dev/shmem/mst2-eu-carrier.off`).

- **Profil W (Standard dieses Wegs):** ein getakteter Strom mit fester Rate, nah am Werksstrom (ein Block aus 34 Paketen alle 13 ms).
- **Profil U:** die frühere Form, jedes Bild wird geschrieben, sobald es ankommt.
- Die Werte lassen sich mit einer Datei `mst2-eu-ts.conf` im Ordner `mst2d-carplay-aid` der SD-Karte ändern.

Quelle: `native/video/src/dcc_tsf.c`, `native/video/include/dcc_tsf.h`.
