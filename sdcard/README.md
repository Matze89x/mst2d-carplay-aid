# SD cards / SD-Karten

**English first – Deutsch weiter unten.**

The scripts the radio starts from the two SD cards of the release package. They are here so that everything in the package can be read.

- `delphi_card1.sh.template` – card 1: installs (or updates from 0.5.0 on), then writes logs at every start. It never installs a second time by itself.
- `delphi_card2_uninstall.sh.template` – card 2: checks the radio, puts the four original files back, removes everything of this package.
- `pictures/` – the source of the five screens the cards show (PLEASE WAIT, INSTALLATION COMPLETE, UNINSTALL COMPLETE, STOPPED and, from 0.5.2.1 on, LOGS ONLY). The drawn pictures are in the release package only.

How a card is made from them: `delphi.sh` in the root of the card is the template with `@AKTION@` (`installieren`, `protokoll` or `deinstallieren`) and `@VERSION@` filled in. Beside it lies the folder `mst2d-carplay-aid` with `stage` (P0879D) and `stage-0883` (P0883D), the output of `tools/build-stage.cjs`, and `bilder` with the four pictures. Card 2 carries only `uninstall.sh`, `tools.sh`, `stage.conf`, `mst2-eu-pkgtool` and `delta/*.rev` of each stage.

Open: the script that assembles the cards and the rehearsal of the cards are not in this repository yet. The ready cards are in the package on the [releases page](https://github.com/Matze89x/mst2d-carplay-aid/releases).

# Deutsch

Die Skripte, die das Radio von den zwei SD-Karten des Release-Pakets startet. Sie liegen hier, damit alles im Paket nachlesbar ist.

- `delphi_card1.sh.template` – Karte 1: installiert (oder aktualisiert ab 0.5.0), danach schreibt sie bei jedem Start Protokolle. Von selbst installiert sie nie ein zweites Mal.
- `delphi_card2_uninstall.sh.template` – Karte 2: prüft das Radio, spielt die vier Originaldateien zurück, entfernt alles von diesem Paket.
- `pictures/` – der Quelltext der fünf Bilder, die die Karten zeigen (ab 0.5.2.1 auch LOGS ONLY). Die fertigen Bilder liegen nur im Release-Paket.

So wird daraus eine Karte: `delphi.sh` im Hauptordner der Karte ist die Vorlage mit eingesetztem `@AKTION@` (`installieren`, `protokoll` oder `deinstallieren`) und `@VERSION@`. Daneben liegt der Ordner `mst2d-carplay-aid` mit `stage` (P0879D) und `stage-0883` (P0883D), dem Ergebnis von `tools/build-stage.cjs`, und `bilder` mit den vier Bildern. Karte 2 trägt je Stage nur `uninstall.sh`, `tools.sh`, `stage.conf`, `mst2-eu-pkgtool` und `delta/*.rev`.

Offen: Das Skript, das die Karten zusammenstellt, und die Probe der Karten liegen noch nicht in diesem Repository. Die fertigen Karten stehen im Paket auf der [Release-Seite](https://github.com/Matze89x/mst2d-carplay-aid/releases).
