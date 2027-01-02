# Updating and uninstalling

> **The line 0.5.x starts with 0.5.0 Public Beta.** There is no update from the older line (up to beta.51) to 0.5.x: uninstall with card 2 first, then install.

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

From 0.5.0 Public Beta on the package can be **updated without uninstalling**, and it can **always be removed completely**, whatever version is installed. Everything on this page is rehearsed on a computer with the real packages before every release. **The update from 0.5.0 to 0.5.1 is confirmed in one car** ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258)); further reports are welcome in [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7).

## Which way is mine?

| Installed on the radio | You want | What to do |
|---|---|---|
| nothing | install | card 1 (install) |
| 0.5.0 Public Beta or later | a newer version | card 1 of the **newer** package: it updates by itself |
| beta.51 or older | a newer version | card 2 (uninstall) first, then card 1 of the newer package |
| any version | remove it | card 2 (uninstall) |
| the same version as the card | – | nothing happens, the card only writes its log |

The installer decides this by itself. A case it does not know is refused and **nothing is changed**.

## What an update does, step by step

1. **Check, change nothing.** Is the installed version in the list of this package (`UPDATE_FROM` in `stage.conf`)? Is it the same software train (P0879D or P0883D)? Is the backup of the four original files on the radio complete and from this train? Are the four system files in the state our package left them in? Is every file on the card complete?
2. **Put the new files next to the old ones** and compare each with the card. Until here the installed version runs untouched; if a file cannot be written, the update stops and nothing was replaced.
3. **Switch all parts off** with the off switch (`/persistence/mst2-eu-off`) and note that an update is running.
4. **Swap** the files (a rename inside the same folder).
5. **Fresh start:** the journals of the boot protection are removed, so the next start is a trial run again, exactly as after an installation.
6. **Switch the parts on again** and remove the note.

What stays as it is: your **settings from the menu** and the option files in our folder.

## The backup of the original files is never overwritten

The four original files of the radio were saved on the radio before the very first installation. They are what every uninstall goes back to, so an update treats them like this:

- The update **only reads** that backup. No step writes, moves or deletes anything in it. A test reads the installer line by line for that.
- Before anything is changed, the backup is checked against the software train of the package. If it is missing or does not fit, the update is refused.
- Before the swap, a **second copy** of the four files is put on the card that carries the update (folder `backup_vom_radio` in the run folder of the card, or `sd-backup/` when the installer is run by hand). If the card cannot take it, the update goes on and says so.
- After the swap and **before the parts are switched on again**, the backup is compared with its state from before. If it differs, the update stops with red and the parts stay off.
- A fresh installation refuses to run when a backup folder is already on the radio, so it cannot write over an older backup either.

## Does it make anything slower?

No. The checks run only when a card with another version is in the slot. A normal start, with or without the card, does none of them. The update itself writes about 3 MB once and compares files byte by byte or by size; no long checksum run over the system is needed. How many seconds it takes on a radio has not been measured yet.

## If the power fails during an update

The parts stay switched off, so the radio runs as from the factory. Leave the card in and start the radio again: the update is completed. If that does not work, card 2 removes everything. A card tries an update three times at most; after that it only writes its log, so a fault does not show red at every start.

## Jumps between versions

A package updates only from the versions it names. 0.5.1 names 0.5.0 and the work states 0.5.1.1, 0.5.1.2 … that lie on `main` before it (work states are no downloads, but who built one can update from it). A later package names every version from 0.5.0 up to the one before it, so a jump over several versions (for example 0.5.0 to 0.5.3) is one step, not a chain. Every named jump to a release is rehearsed with the real older package: install the old one with its own installer, update, compare every file, uninstall, compare the radio before and after.

## Uninstalling: nothing remains

- The uninstaller takes the four original files from the **backup on the radio**. It does not need the card the package was installed from. If that backup is missing or damaged, it uses the copies on card 2.
- All sources are checked **before** anything is changed. Every file is written next to its target, verified, then moved into place.
- Removed are: our whole folder, the backup folder, and in the persistence storage **every file whose name starts with `mst2-eu-`** – also files that only a later version creates. So an older card 2 also removes a newer version completely.
- At the end it checks: the four files are the originals, nothing of this project is left. Green only if all of that is true.
- **Card 2 fits every version from 0.5.0 on, in both directions.** Card 2 of 0.5.1 removes an installed 0.5.0 (also one that was never updated), card 2 of 0.5.0 removes an installed 0.5.1. This is a fixed rule for all later versions: every card 2 from 0.5.0 on must remove every version from 0.5.0 on, and a version is released only when that was rehearsed with the real packages (radio afterwards bit for bit as before). So one card 2 is enough; you do not have to keep the card 2 that belongs to your version.
- **Going back to an older version** (for example from 0.5.2 to 0.5.1): uninstall with card 2, then install the older version with its card 1 like a new installation. Card 1 of an older version on a radio with a newer one is refused and changes nothing; a package only updates upwards. Rehearsed on a computer with the real packages.

## Limits

- At its start the radio often has no program to compute checksums. Then files are compared by size, and the software train by the version line in `runHMI.sh` read as plain text.
- From the older line (up to beta.51) there is no update: uninstall with card 2, then install.
- An update never goes to another software train and never to an older version.

---

<a id="deutsch"></a>
# Aktualisieren und Deinstallieren

> **Die Linie 0.5.x beginnt mit 0.5.0 Public Beta.** Von der älteren Linie (bis beta.51) gibt es kein Update auf 0.5.x: erst mit Karte 2 deinstallieren, dann installieren.

Ab 0.5.0 Public Beta lässt sich das Paket **ohne Deinstallation aktualisieren**, und es lässt sich **immer vollständig entfernen**, gleich welche Version installiert ist. Alles auf dieser Seite wird vor jeder Veröffentlichung am Rechner mit den echten Paketen geprobt. **Das Update von 0.5.0 auf 0.5.1 ist in einem Auto bestätigt** ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258)); weitere Berichte sind in [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7) willkommen.

## Welcher Weg ist meiner?

| Auf dem Radio installiert | Du willst | Was zu tun ist |
|---|---|---|
| nichts | installieren | Karte 1 (Installation) |
| 0.5.0 Public Beta oder neuer | eine neuere Version | Karte 1 des **neueren** Pakets: Sie aktualisiert von selbst |
| beta.51 oder älter | eine neuere Version | erst Karte 2 (Deinstallation), dann Karte 1 des neueren Pakets |
| irgendeine Version | entfernen | Karte 2 (Deinstallation) |
| dieselbe Version wie auf der Karte | – | es passiert nichts, die Karte schreibt nur ihr Protokoll |

Der Installer entscheidet das selbst. Einen Fall, den er nicht kennt, lehnt er ab und **ändert nichts**.

## Was ein Update tut, Schritt für Schritt

1. **Prüfen, nichts ändern.** Steht die installierte Version in der Liste dieses Pakets (`UPDATE_FROM` in `stage.conf`)? Ist es derselbe Softwarestand (P0879D oder P0883D)? Ist die Sicherung der vier Originaldateien auf dem Radio vollständig und von diesem Stand? Sind die vier Systemdateien so, wie unser Paket sie hinterlassen hat? Ist jede Datei auf der Karte vollständig?
2. **Die neuen Dateien neben die alten legen** und jede mit der Karte vergleichen. Bis hier läuft die installierte Version unberührt weiter; lässt sich eine Datei nicht schreiben, endet das Update, und nichts wurde ersetzt.
3. **Alle Teile ausschalten** über den Aus-Schalter (`/persistence/mst2-eu-off`) und vermerken, dass ein Update läuft.
4. **Tauschen** (ein Umbenennen im selben Ordner).
5. **Frischer Start:** Die Journale des Boot-Schutzes werden entfernt. Der nächste Start ist wieder ein Probelauf, genau wie nach einer Installation.
6. **Die Teile wieder einschalten** und den Vermerk entfernen.

Was bleibt, wie es ist: deine **Einstellungen aus dem Menü** und die Optionsdateien in unserem Ordner.

## Die Sicherung der Originaldateien wird nie überschrieben

Die vier Originaldateien des Radios wurden vor der allerersten Installation auf dem Radio gesichert. Auf sie geht jede Deinstallation zurück. Ein Update behandelt sie deshalb so:

- Das Update **liest** diese Sicherung nur. Kein Schritt schreibt, verschiebt oder löscht etwas darin. Ein Test liest den Installer dafür Zeile für Zeile.
- Bevor etwas geändert wird, wird die Sicherung gegen den Softwarestand des Pakets geprüft. Fehlt sie oder passt sie nicht, wird das Update abgelehnt.
- Vor dem Tausch kommt eine **zweite Kopie** der vier Dateien auf die Karte, die das Update trägt (Ordner `backup_vom_radio` im Lauf-Ordner der Karte, oder `sd-backup/`, wenn der Installer von Hand läuft). Kann die Karte sie nicht aufnehmen, läuft das Update weiter und sagt das.
- Nach dem Tausch und **bevor die Teile wieder eingeschaltet werden**, wird die Sicherung mit ihrem Zustand von vorher verglichen. Weicht sie ab, endet das Update mit Rot, und die Teile bleiben aus.
- Eine neue Installation läuft nicht, wenn schon ein Sicherungsordner auf dem Radio liegt. Auch sie kann also keine ältere Sicherung überschreiben.

## Wird dadurch etwas langsamer?

Nein. Die Prüfungen laufen nur, wenn eine Karte mit einer anderen Version im Schacht steckt. Ein normaler Start, mit oder ohne Karte, macht keine davon. Das Update selbst schreibt einmal etwa 3 MB und vergleicht Dateien Byte für Byte oder über die Größe; ein langer Prüfsummenlauf über das System ist nicht nötig. Wie viele Sekunden es auf einem Radio dauert, ist noch nicht gemessen.

## Wenn beim Update der Strom ausfällt

Die Teile bleiben ausgeschaltet, das Radio läuft wie ab Werk. Karte stecken lassen und das Radio neu starten: Das Update wird zu Ende geführt. Klappt das nicht, entfernt Karte 2 alles. Eine Karte versucht ein Update höchstens dreimal; danach schreibt sie nur noch ihr Protokoll, damit ein Fehler nicht bei jedem Start Rot zeigt.

## Sprünge zwischen Versionen

Ein Paket aktualisiert nur von den Versionen, die es nennt. 0.5.1 nennt 0.5.0 und die Arbeitsstände 0.5.1.1, 0.5.1.2 …, die vor ihm auf `main` liegen (Arbeitsstände sind kein Download, aber wer einen gebaut hat, kann von ihm aktualisieren). Ein späteres Paket nennt jede Version von 0.5.0 bis zu der vor ihm; ein Sprung über mehrere Versionen (zum Beispiel 0.5.0 auf 0.5.3) ist also ein Schritt, keine Kette. Jeder genannte Sprung auf eine Veröffentlichung wird mit dem echten älteren Paket geprobt: das alte mit seinem eigenen Installer installieren, aktualisieren, jede Datei vergleichen, deinstallieren, das Radio vorher und nachher vergleichen.

## Deinstallieren: Es bleibt nichts zurück

- Der Deinstaller nimmt die vier Originaldateien aus der **Sicherung auf dem Radio**. Er braucht nicht die Karte, von der installiert wurde. Fehlt diese Sicherung oder ist sie beschädigt, nimmt er die Kopien auf Karte 2.
- Alle Quellen werden geprüft, **bevor** etwas geändert wird. Jede Datei wird neben ihr Ziel geschrieben, geprüft und dann an ihre Stelle gesetzt.
- Entfernt werden: unser ganzer Ordner, der Sicherungsordner und im Persistenz-Speicher **jede Datei, deren Name mit `mst2-eu-` beginnt** – auch solche, die erst eine spätere Version anlegt. So entfernt auch eine ältere Karte 2 eine neuere Version vollständig.
- Am Ende wird geprüft: Die vier Dateien sind die Originale, von diesem Projekt ist nichts mehr da. Grün gibt es nur, wenn das alles stimmt.
- **Karte 2 passt zu jeder Version ab 0.5.0, in beide Richtungen.** Karte 2 von 0.5.1 entfernt ein installiertes 0.5.0 (auch eines, das nie aktualisiert wurde), Karte 2 von 0.5.0 entfernt ein installiertes 0.5.1. Das ist eine feste Regel für alle späteren Versionen: Jede Karte 2 ab 0.5.0 muss jede Version ab 0.5.0 entfernen, und eine Version wird nur veröffentlicht, wenn das mit den echten Paketen geprobt wurde (Radio danach Bit für Bit wie vorher). Eine Karte 2 genügt also; man muss nicht die Karte 2 aufheben, die zur eigenen Version gehört.
- **Zurück auf eine ältere Version** (zum Beispiel von 0.5.2 auf 0.5.1): mit Karte 2 deinstallieren, dann die ältere Version mit deren Karte 1 wie eine Neuinstallation aufspielen. Karte 1 einer älteren Version wird auf einem Radio mit einer neueren abgelehnt und ändert nichts; ein Paket aktualisiert nur nach oben. Am Rechner mit den echten Paketen geprobt.

## Grenzen

- Beim Start hat das Radio oft kein Programm für Prüfsummen. Dann werden Dateien über die Größe verglichen und der Softwarestand über die Versionszeile in `runHMI.sh`, als Klartext gelesen.
- Von der älteren Linie (bis beta.51) gibt es kein Update: mit Karte 2 deinstallieren, dann installieren.
- Ein Update geht nie auf einen anderen Softwarestand und nie auf eine ältere Version.
