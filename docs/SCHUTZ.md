# Protection against boot loops (beta.51)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

Our parts are loaded at every start of the radio. A fault early in a start would repeat forever. Two protections prevent that.

## Boot protection

- A small journal `/persistence/mst2-eu-boot.dat` (15 bytes) counts starts that were **not confirmed**.
- A start is confirmed when the radio has been up for **2 minutes**.
- **After an installation (trial run):** two unconfirmed starts are allowed, the third switches all parts off.
- **After the first confirmation:** twelve unconfirmed starts are allowed, the thirteenth switches all parts off. (Up to beta.40: three. A plug-in hybrid that wakes the radio for a moment while it is parked reached that without any fault, see [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7).)
- **From beta.43: a short start counts only when something crashed.** When a program dies, the radio itself leaves a crash file (`/persistence/coredumps/<program>.core`). At every start the protection looks whether the start before left such a file for one of the programs our parts run in. If not, that start simply ended (ignition off, a short wake-up while charging) and is taken back from the count. This happens at most nine times in a row without a confirmed start; after that every start counts again, so a fault that leaves no crash file is still stopped (at the latest with start 22). A real crash loop is stopped as before, with the thirteenth start. The trial run after an installation is unchanged.
- Switched off means: the radio runs as without the project. Nothing is broken, the files stay until the uninstall.
- A short normal start (ignition off before the 2 minutes are over) is recognised and not counted, at most nine times in a row.
- **Fixed in beta.51:** a confirmed start now really frees these nine again. Up to beta.50 a start that was first taken back (the radio reported "off" in its first seconds) and then stayed up left its mark in the journal, so after nine such drives the nine were used up for good and every short start counted. A car that wakes its radio again and again while it charges could then switch the parts off after 13 wake-ups without any fault.
- **Still a limit:** a row of more than 21 short starts without one start of 2 minutes in between (a long charge with a wake-up every ten minutes) can still switch the parts off. Installing again with card 1 switches them on again.
- **For the driver:** after installing let the first start run for at least 2 minutes, and avoid several very short starts in a row.

## Levels of the CarPlay hooks

Factory CarPlay always works first. Each phone connection is an attempt; two failed attempts take our changes back one level, down to "off". Journal: `/persistence/mst2-eu-ap.dat`.

## When the protection has tripped

It never lifts by itself. Two ways back:

1. Uninstall and install again, or
2. put an empty file `mst2-eu-rearm` into the folder `mst2d-carplay-aid` of the card and start the radio once with the card (SD card of the tester package).

Please send the log folder first, so that the cause can be found. With the debug file on the card, `tools/diagnose.cjs` shows "PROTECTION TRIPPED" in its first rows.

## Kill switch

A file `mst2-eu-disable` in the top folder of the SD card (or `/persistence/mst2-eu-off`) switches every part off from the start. See [`SCHALTER.md`](SCHALTER.md).

## Own process only

Every library checks first that it runs in the program it was built for, and does nothing anywhere else.

## Limits

The boot protection ran in vehicle tests and tripped once in a tester's own build (beta.34 with fork parts); the uninstall worked afterwards. Re-arming with the file `mst2-eu-rearm` has not been seen in a car. A fault before our first part runs cannot be caught by it, which is why the installer keeps the two startup files at the original length and CRC32 ([`INTEGRITAET.md`](INTEGRITAET.md)).

---

<a id="deutsch"></a>

# Schutz vor Boot-Schleifen (beta.51)

Unsere Teile werden bei jedem Start des Radios geladen. Ein Fehler früh im Start würde sich endlos wiederholen. Zwei Schutzmechanismen verhindern das.

## Boot-Schutz

- Ein kleines Journal `/persistence/mst2-eu-boot.dat` (15 Byte) zählt Starts, die **nicht bestätigt** wurden.
- Ein Start ist bestätigt, wenn das Radio **2 Minuten** gelaufen ist.
- **Nach einer Installation (Probelauf):** zwei unbestätigte Starts sind erlaubt, der dritte schaltet alle Teile ab.
- **Nach der ersten Bestätigung:** zwölf unbestätigte Starts sind erlaubt, der dreizehnte schaltet alle Teile ab. (Bis beta.40: drei. Ein Plug-in-Hybrid, der das Radio im Stand kurz aufweckt, erreichte das ohne jeden Fehler, siehe [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7).)
- **Ab beta.43: Ein kurzer Start zählt nur, wenn etwas abgestürzt ist.** Stirbt ein Programm, legt das Radio selbst eine Absturzdatei ab (`/persistence/coredumps/<Programm>.core`). Bei jedem Start schaut der Schutz, ob der Start davor so eine Datei für eines der Programme hinterlassen hat, in denen unsere Teile laufen. Wenn nicht, ist dieser Start einfach zu Ende gegangen (Zündung aus, kurzes Aufwachen beim Laden) und wird aus der Zählung zurückgenommen. Das geschieht höchstens neunmal in Folge ohne bestätigten Start; danach zählt wieder jeder Start, damit auch ein Fehler ohne Absturzdatei gestoppt wird (spätestens mit Start 22). Eine echte Absturzschleife wird wie bisher mit dem dreizehnten Start gestoppt. Der Probelauf nach einer Installation ist unverändert.
- Abgeschaltet heißt: das Radio läuft wie ohne das Projekt. Nichts ist kaputt, die Dateien bleiben bis zur Deinstallation.
- Ein kurzer normaler Start (Zündung aus, bevor die 2 Minuten um sind) wird erkannt und nicht gezählt, höchstens neunmal in Folge.
- **Behoben in beta.51:** Ein bestätigter Start gibt diese neun jetzt wirklich wieder frei. Bis beta.50 hinterließ ein Start, der erst zurückgenommen wurde (das Radio meldete in den ersten Sekunden „aus") und dann doch lief, seine Marke im Journal. Nach neun solchen Fahrten waren die neun dauerhaft aufgebraucht und jeder kurze Start zählte. Ein Auto, das sein Radio beim Laden immer wieder aufweckt, konnte die Teile dann nach 13 Weck-Starts ohne jeden Fehler abschalten.
- **Weiterhin eine Grenze:** Eine Reihe von mehr als 21 kurzen Starts ohne einen Start von 2 Minuten dazwischen (langes Laden mit einem Weck-Start alle zehn Minuten) kann die Teile weiterhin abschalten. Neu installieren mit Karte 1 schaltet sie wieder ein.
- **Für den Fahrer:** nach der Installation den ersten Start mindestens 2 Minuten laufen lassen und nicht mehrere sehr kurze Starts hintereinander machen.

## Stufen der CarPlay-Haken

Werks-CarPlay geht immer zuerst. Jede Telefonverbindung ist ein Versuch; zwei missglückte Versuche nehmen unsere Änderungen eine Stufe zurück, bis hin zu „aus". Journal: `/persistence/mst2-eu-ap.dat`.

## Wenn der Schutz ausgelöst hat

Er hebt sich nie von selbst auf. Zwei Wege zurück:

1. Deinstallieren und neu installieren, oder
2. eine leere Datei `mst2-eu-rearm` in den Ordner `mst2d-carplay-aid` der Karte legen und das Radio einmal mit der Karte starten (SD-Karte des Tester-Pakets).

Bitte vorher den Protokollordner schicken, damit die Ursache gefunden wird. Mit der Debug-Datei auf der Karte zeigt `tools/diagnose.cjs` in den ersten Zeilen „PROTECTION TRIPPED".

## Notschalter

Eine Datei `mst2-eu-disable` im obersten Ordner der SD-Karte (oder `/persistence/mst2-eu-off`) schaltet jeden Teil vom Start an ab. Siehe [`SCHALTER.md`](SCHALTER.md).

## Nur im eigenen Programm

Jede Bibliothek prüft zuerst, ob sie in dem Programm läuft, für das sie gebaut ist, und tut woanders nichts.

## Grenzen

Der Boot-Schutz lief in Fahrzeugtests und hat einmal im Eigenbau eines Testers ausgelöst (beta.34 mit Teilen des Forks); die Deinstallation ging danach. Das Aufheben mit der Datei `mst2-eu-rearm` wurde in keinem Auto beobachtet. Einen Fehler, bevor unser erster Teil läuft, kann der Schutz nicht fangen; deshalb hält der Installer die zwei Startdateien auf Länge und CRC32 des Originals ([`INTEGRITAET.md`](INTEGRITAET.md)).
