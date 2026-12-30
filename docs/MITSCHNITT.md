# Capture of the factory stream

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

The video part can record **how the factory stream to the cluster is built** (packet ids, time stamps, block size). It only reads, stores headers and no picture data, and writes the text file `/dev/shmem/mst2-eu-factory-ts.log` (copy in the run folder: `hook_mst2-eu-factory-ts.log`).

It is written only with the debug file `mst2-eu-debug` on the SD card. `tools/diagnose.cjs` reads the capture and derives the numbers of this radio and cluster from it.

Source: `native/delphi-qnx/src/factory_capture.c`.

---

<a id="deutsch"></a>

# Mitschnitt des Werksstroms

Der Videoteil kann aufzeichnen, **wie der Werksstrom zum Kombi aufgebaut ist** (Paketkennungen, Zeitstempel, Blockgröße). Er liest nur, speichert Köpfe und keine Bilddaten und schreibt die Textdatei `/dev/shmem/mst2-eu-factory-ts.log` (Kopie im Lauf-Ordner: `hook_mst2-eu-factory-ts.log`).

Geschrieben wird nur mit der Debug-Datei `mst2-eu-debug` auf der SD-Karte. `tools/diagnose.cjs` liest den Mitschnitt und leitet daraus die Werte dieses Radios und Kombis ab.

Quelle: `native/delphi-qnx/src/factory_capture.c`.
