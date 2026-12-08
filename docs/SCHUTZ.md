# Schutz vor Boot-Schleifen und fremden Prozessen (ab beta.14), Stufen der CarPlay-Haken (ab beta.18)

**Deutsch zuerst – English version below: [English](#english).**

**Ehrlicher Stand:** Der Boot-Schutz (beta.14) ist im Radio erprobt: in den Tests 3 bis 5 war `/persistence` beschreibbar, das Journal wurde geschrieben (mit `fsync` und Rücklesen), bestätigt und
bei den folgenden Starts wiedergefunden. Dass er **auslöst**, wenn es nötig wäre, ist **nur am Rechner geprüft** (Host-Tests mit nachgebautem Dateisystem, Probeläufe des Installers auf einem Nachbau des Dateibaums).
Die **Stufen der CarPlay-Haken (ab beta.18, Abschnitt weiter unten) sind nur am Rechner geprüft** und in keinem Radio gelaufen. Alles ist so gebaut, dass es im Zweifel **nichts** tut (das Radio
läuft dann mit Werks-CarPlay) und nie eine zusätzliche Fehlerquelle für das Radio wird. Die Deinstallationskarte bleibt der Weg zurück.

## Wozu

Ein Fehler in einem unserer Teile kann das Radio zum Neustart bringen. Die Hooks werden bei **jedem** Start des Radios geladen, ein Fehler, der früh im Start
auftritt, wiederholt sich dann unbegrenzt (eine „Boot-Schleife"). Die Schutzmarken aus beta.11 (`dcc_guard.h`) liegen im Arbeitsspeicher und sind nach einem Reset
weg; der Kill-Switch auf der SD-Karte hilft nur, wenn das Radio weit genug kommt. Das Projekt `perkthefox/mst2-cluster-nav` (TechniSat) musste seine Version 1.1.0
zurückziehen, weil Einheiten direkt nach der Installation in einen Dauer-Reset gingen; seine Version 1.1.1 zählt die Starts dauerhaft und nimmt die Bibliotheken
nach mehreren Starts ohne Laufzeit aus dem Start. Wir übernehmen die **Idee**, keinen Code.

## Der Probelauf und das Journal

- **Journal:** eine Datei `/persistence/mst2-eu-boot.dat` mit **15 Byte Text** (zum Beispiel `J1 P 01 - 3F2A`): Format, Phase, Zahl der Starts ohne Bestätigung, Grund,
  Prüfwert. Es ist die **einzige** Datei des Boot-Schutzes außerhalb des Arbeitsspeichers (die Stufen der CarPlay-Haken ab beta.18 haben eigene Dateien, siehe unten). `/persistence` ist die beschreibbare Partition des Radios (qnx6, eMMC);
  `/ffs` wurde bewusst **nicht** genommen, weil dort startkritische Dateien liegen.
- **Phasen:**
  - **P (Probelauf):** nach der Installation (oder wenn das Journal fehlt oder beschädigt ist). Bis zu **2** Starts ohne Bestätigung sind erlaubt, der **3.** löst aus.
  - **O (bestätigt):** ein Start dieser Installation hat lange genug durchgehalten. Bis zu **3** Starts ohne Bestätigung sind erlaubt, der **4.** löst aus.
  - **T (ausgelöst):** zu viele Starts hintereinander ohne Bestätigung. **Alle Teile bleiben aus**, bis neu installiert oder das Journal entfernt wird.
- **Bestätigung:** der Teil läuft seit **120 Sekunden** am Stück (gezählt ab seinem eigenen Start, nicht ab dem Einschalten). Zuerst bestätigt der HMI-Teil (Java, ein Durchlauf alle 250 ms), als zweiten Weg der
  Arbeits-Faden des Videoteils. Die Bestätigung schreibt `O 00` ins Journal.
- **Ablauf in jedem Start:** der **erste** Teil, der im Start losläuft (in welchem Prozess auch immer), nimmt eine Sperrdatei im Arbeitsspeicher, liest das Journal, zählt den
  Start und schreibt ihn (mit `fsync` und Rücklesen) **bevor irgendein Teil etwas tut**. Alle anderen Teile lesen nur das Ergebnis (`/dev/shmem/mst2-eu-boot-state`)
  und warten höchstens 1,5 s auf den entscheidenden Teil; kommt keine Antwort, bleiben sie aus dem Weg.
- **Auslösen:** das Journal bekommt Phase `T`, es entsteht `/dev/shmem/mst2-eu-disable` (derselbe Schalter wie der Kill-Switch). Schon laufende Teile treten bei der
  nächsten Entscheidung zurück, der HMI-Teil tut nichts mehr. Das Radio läuft dann wie ohne das Projekt; die installierten Dateien bleiben aber liegen, bis zur Deinstallation.
- **Ohne brauchbares Journal** (Partition nicht beschreibbar, Rücklesen scheitert): die Teile laufen wie vor beta.14 (nur Arbeitsspeicher-Marken und SD-Kill-Switch) und
  `/dev/shmem/mst2-eu-boot-nojournal` sagt das. Ein Start wird dann **nie** bestätigt oder ausgelöst.

Beispiel: Installation → Start 1 (P, 1) hängt → Start 2 (P, 2) hängt → Start 3 (P, 3 > 2) löst aus: das Radio startet mit dem dritten Start **ohne** unsere Teile.
Bleibt dagegen ein Start 2 Minuten oben, steht danach `O 00` im Journal.

## Nur im eigenen Prozess

Ein Kindprozess erbt `LD_PRELOAD` seines Elternprozesses, unsere Bibliothek wird dort mitgeladen. Beta.14 prüft deshalb **zuerst**, ob der Prozess der ist, für den der Teil
gebaut wurde: jeder Teil fragt per `dlopen(NULL)` und `dlsym`, ob das Programm ein Symbol besitzt, das **kein anderes Programm der Firmware** definiert (gegen alle 397 ausführbaren
Dateien und Bibliotheken der Ziel-Firmware geprüft):

| Teil | Programm | Symbol (gekürzt) |
|---|---|---|
| Video | `NavigationServer` | `_ZTV24EV_GetNavSWVersionNumber` |
| CarPlay | `CarPlay` | `_Z22Callback_SessionFailed…` |
| Start | `MediaHandler` | `_ZN19PersistenceSqFacade10mpInstanceE` (teilt die ganze App-Familie, geladen wird nur dort) |
| iPod | `mm-ipod` | `ipod_main` |

In jedem anderen Prozess tut der Teil nichts und lässt jede Marke in Ruhe. Kann die Abfrage selbst nicht arbeiten (`dlopen(NULL)` scheitert oder `dlsym(…, "open")` findet nichts), gilt der
Prozess als der richtige (Verhalten wie vorher). Ausweg: eine Datei `mst2-eu-any-process` im Hauptordner der SD-Karte schaltet die Prüfung ab.
Dass es solche Kindprozesse gibt und sie früher falsche Strikes auslösten, ist **ein Verdacht**, kein Befund (in keinem Tester-Protokoll belegt).

## Was angefasst wird

| Was | Wo | Wann |
|---|---|---|
| Journal (15 Byte) | `/persistence/mst2-eu-boot.dat` | je Start 1 Schreibvorgang, bei der Bestätigung noch einer; vom Installer und Deinstaller **entfernt** |
| Stufen-Journal (19 Byte, ab beta.18) | `/persistence/mst2-eu-ap.dat` | je Start des Prozesses 1 Schreibvorgang, je Verbindung des Telefons 2 (`fsync`, Rücklesen); vom Installer und Deinstaller **entfernt** |
| Stufen-Protokoll (Text, ab beta.18) | `/persistence/mst2-eu-ap.log`, `…log.1` | angehängt, höchstens 12 000 Byte je Datei; vom Deinstaller **entfernt** (der Installer lässt es stehen) |
| Probedatei | `/persistence/.mst2-write-test` | nur im Installer, sofort wieder gelöscht |
| Arbeitsspeicher | `/dev/shmem/mst2-eu-boot-lock`, `-state`, `-nojournal`, `mst2-eu-disable` | je Start |

Sonst nichts, auch nicht in `/ffs`. Der Installer prüft **vor jeder Änderung**, ob `/persistence` vorhanden **und** beschreibbar ist, und bricht sonst ab (nichts geändert, keine
Sicherung angelegt). Ausnahme: liegt im Ordner `mst2d-carplay-aid` der Karte eine Datei `schutz-optional.txt`, geht die Installation **mit Warnung und ohne Boot-Schleifen-Schutz** weiter.

## Wieder scharf schalten

- **Neu installieren** (der Installer entfernt ein altes Journal; vorher deinstallieren, wenn noch installiert) oder
- die Datei `mst2-eu-rearm` in den Ordner `mst2d-carplay-aid` der Karte legen und den Start mit der Karte „install" (oder einer anderen Aktion) wiederholen: das Skript entfernt das
  Journal **und das Stufen-Journal** (das Stufen-Protokoll bleibt) und benennt die Datei um (`mst2-eu-rearm.erledigt_…`). Der nächste Start ist wieder ein Probelauf, und die CarPlay-Haken beginnen wieder bei Stufe 0.

## Stufen der CarPlay-Haken (ab beta.18)

**Anlass:** in beta.17 wirkten die CarPlay-Haken zum ersten Mal in einem Radio, und die CarPlay-Verbindung brach ab ([`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md), Test 5). Der Boot-Schutz oben hilft dagegen nicht: das Radio
startet dabei nicht neu, nur die Verbindung des Telefons scheitert, und nichts sagte dem nächsten Start, dass der letzte Versuch schiefging. Regel seitdem: **das Werks-CarPlay geht immer zuerst.** Unser Eingriff
wird in Stufen zugeschaltet, und jede Stufe muss erst eine echte Verbindung überstehen.

| Stufe | Was die Haken tun |
|---|---|
| **0** | eingebaut, aber nur Beobachten: jede Antwort bleibt die des Werks, es werden nur Zahlen aufgezeichnet |
| **1** | Beschreibung der zweiten Anzeige nach Schema A (an die Werkliste angehängt), Strom 111 wird empfangen, `showUI` und `forceKeyFrame` werden gesendet |
| **2** | wie 1, dazu die Start-Nachricht 0x5200 (iAP2) aus einem eigenen Faden |
| **3** | wie 2, dazu die Karten-Optionen in der Anforderung (`showETA`, `showSpeedLimit`, `maneuverLayout`) |
| **X** | aus: die Haken werden gar nicht eingebaut (Zustand wie beta.16) |

- **Journal:** `/persistence/mst2-eu-ap.dat`, **19 Byte Text**, zum Beispiel `A1 1 3 0 0 07 6FD2`: Format, Stufe der **nächsten** Verbindung, Obergrenze, Fehlpunkte, offen (1 = ein Versuch läuft und ist nicht beurteilt), Zahl der Starts mit Haken,
  Prüfwert (16 Bit; jede Abweichung an irgendeiner Stelle wird abgelehnt). Geschrieben mit `fsync` und Rücklesen.
- **Ein Versuch ist eine Verbindung des Telefons:** sie beginnt mit dem ersten `/info` oder `SETUP` (das Journal sagt „offen", **bevor** eine Antwort verändert wird) und endet mit dem Abbau der ganzen Sitzung.
  - **gut:** die Verbindung hielt mindestens **15 Sekunden** (oder endete danach): die Fehlpunkte werden gelöscht, die nächste Verbindung läuft eine Stufe höher, solange die Obergrenze (Voreinstellung 3) nicht erreicht ist.
  - **schlecht:** das Telefon beendete die Verbindung früher: ein Fehlpunkt.
  - **offen:** ein Prozess startet und findet „offen" im Journal: der letzte Versuch ist nie zu Ende gegangen (Absturz, Reset, Strom weg): ein Fehlpunkt.
  - **zwei Fehlpunkte in Folge** nehmen die Stufe um eins zurück (0 geht auf X), und diese Stufe wird die neue Obergrenze. Nichts geht von allein wieder hoch außer nach einem guten Versuch; eine Neuinstallation fängt wieder bei Stufe 0 an.
  - **Eine Stufe gilt immer erst für die nächste Verbindung,** nie mitten in einer.
- **Eine frische Installation beginnt bei Stufe 0:** die erste Verbindung ändert nichts und beobachtet nur. Jede gute Verbindung bringt die nächste eine Stufe höher; so gehört ein Fehler immer zu genau einer Stufe.
- **Ohne brauchbares Journal beim Start** (nicht lesbar **und** nicht beschreibbar) werden die Haken **gar nicht eingebaut**; das Radio fährt Werks-CarPlay (Protokollzeile „the attempt journal cannot be read and written"). Fällt das Journal erst
  mitten im Lauf aus, bleibt die laufende Verbindung auf Stufe 0 (nichts ändert sich) und das Aufzeichnen hört auf.
- **Zwei kurze Verbindungen** (unter 15 s, zum Beispiel der Stecker zu früh gezogen) zählen wie zwei Fehlschläge und schalten die Haken ab. Das ist gewollt (lieber einmal zu früh aus), aber für Tester wichtig: jede Verbindung mindestens 1 Minute halten.
- **Protokoll:** `/persistence/mst2-eu-ap.log`, Zeilen der Form `s07 t=123456 L1 Text 42`: Zahl der Starts, Zeit des Radios in ms (0 im Startcode), Stufe laut Journal, Ereignis. Nur angehängt und von uns nie gelesen; ab 6 000 Byte beim Start eines
  Prozesses nach `….log.1` umbenannt, bei 12 000 Byte je Datei wird nichts mehr geschrieben (die frühen Zeilen sind die interessanten); wichtige Zeilen werden mit `fsync` gesichert, damit sie einen Reset überstehen.
- **Beweise:** der Dauer-Logger der SD-Karte kopiert das Journal und beide Protokolldateien (`journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt`) und sichert bei einem Absturz die **Kerndateien aus `/persistence/coredumps`**
  (begrenzt: 16 MB je Datei, 64 MB gesamt, höchstens 20 Dateien, doppelte werden erkannt; Hinweise in `abstuerze.txt`; nur Lesen und Kopieren, nichts wird im Radio gelöscht). `node tools/diagnose.cjs` zeigt die Zeile
  „Stufen der CarPlay-Haken (Journal)".
- **Was die Stufen nicht fangen:** einen Absturz des Prozesses `airplay` beim allerersten Aufruf eines Hakens sieht erst der nächste Start („offen" im Journal); der Schaden ist auf höchstens zwei abgebrochene Verbindungen begrenzt. Eine
  Boot-Schleife, die daraus entstünde, erfasst der Boot-Schutz oben, der Kill-Switch und die Deinstallationskarte bleiben unabhängig davon.
- **Nicht im Radio geprüft:** alles hier. Ob das Journal im Prozess `airplay` so geschrieben und gelesen wird, ob die Zeit-Annahmen stimmen (15 s), ob Stufe 0 wirklich nichts verändert, ob die Stufen sich wie geplant bewegen.
  Der Weg zurück bleibt die Deinstallationskarte.
- **Geprüft (nur Rechner):** `native/delphi-qnx/test/ap_host.c` (107 Prüfungen: Aufbau und Lesen des Satzes mit vier festen Vektoren, jede einzelne Bytefälschung an allen 19 Stellen, Längen von 0 bis 22, Stufenleiter, Fehlpunkte,
  offene Versuche, Zeitüberlauf der Uhr, Drehung und Grenzen des Protokolls, Ausfälle des Dateisystems), Diagnose-Tests mit denselben Vektoren, Probeläufe des Installers und der SD-Karten (Wieder-scharf-schalten, Logger, Sicherung der Kerndateien, Deinstallation).

## Was im Protokoll steht

Im Arbeitsspeicher `/dev/shmem/mst2-eu-rgi.log` (der Dauer-Logger kopiert ihn als `hook_mst2-eu-rgi.log`), Zeilen der Form `guard <Teil>: …`:
`trial boot counted` / `boot counted` (Start gezählt), `boot confirmed (stayed up)` (bestätigt), `too many boots in a row that did not stay up: breaker tripped, every part off` (ausgelöst),
`breaker tripped earlier: every part stays off`, `no usable journal: …` (Journal nicht brauchbar), `not the program this part is made for (child process): pass-through`.
Der Dauer-Logger kopiert außerdem das Journal selbst als `journal_boot.txt` in den Lauf-Ordner.

## Grenzen und was nicht geprüft ist

- **Nicht im Radio geprüft:** Beschreibbarkeit von `/persistence` zur Laufzeit, Dauer von `fsync` im Ladevorgang, dass das Journal einen Reset übersteht, dass `dlopen(NULL)`/`dlsym` im
  `NavigationServer` wie gedacht antworten, dass die Bestätigungsschleife im HMI wirklich läuft. Jede dieser Annahmen kann falsch sein.
- **Ein Fehler vor dem ersten Journalschreiben** (im Lader, bevor unser Code läuft) wird **nicht** erkannt. Dagegen hilft nur die Deinstallationskarte.
- **Falsche Auslösung ist möglich:** mehrere kurze Starts hintereinander (jeweils unter 2 Minuten: Zündung ein und gleich wieder aus) zählen als nicht bestätigt. Im Probelauf lösen schon
  drei davon aus. Dann läuft das Radio wie ohne das Projekt (sicher, aber ohne Funktion); wieder scharf schalten wie oben. Das ist gewollt: lieber einmal zu früh aus als eine Schleife.
- **Startet weder der HMI-Teil noch der Videoteil** (zum Beispiel weil das Java-Bundle nicht geladen wird), wird nie bestätigt und das Projekt schaltet sich nach 3 Starts ab. Auch das ist gewollt und im Protokoll zu sehen.
- Der Schutz verhindert keinen Fehler, er **begrenzt die Folgen**: höchstens 2 (Probelauf) beziehungsweise 3 (bestätigt) fehlgeschlagene Starts.
- Ob der Schutz bei dem früheren Ausfall (Radio fiel mit angeschlossenem iPhone nach einigen Minuten aus) hilft, ist offen: dort lief das Radio ja zuerst mehr als 2 Minuten und wäre bestätigt gewesen.

## Geprüft (nur Rechner)

- `native/delphi-qnx/test/boot_host.c` (über 50 Prüfungen mit nachgebautem Dateisystem, auch Fehlerfälle), `guard_host.c`, Java-Test `hmi/test/…/Check.java` mit denselben Prüfwert-Vektoren wie die C-Seite.
- Probelauf `tools/rehearse-install.sh` (mksh und dash, drei Umgebungen): altes Journal wird entfernt, fehlender oder schreibgeschützter Speicher bricht vor jeder Änderung ab, `schutz-optional.txt` lässt
  mit Warnung weitermachen, Deinstallation entfernt das Journal, Gerät danach byteidentisch wie vorher.

---

<a id="english"></a>

# Protection against boot loops and foreign processes (from beta.14), levels of the CarPlay hooks (from beta.18)

**Honest status:** the boot protection (beta.14) has been tried in a radio: in tests 3 to 5 `/persistence` was writable, the journal was written (with `fsync` and read-back), confirmed and found again at the
following boots. That it **trips** when it would have to is **checked on a computer only** (host tests with a mock file system, installer rehearsals on a mock file tree). The **levels of the CarPlay hooks (from beta.18,
section further down) are checked on a computer only** and have not run in any radio. Everything is built so that, when in doubt, it does **nothing** (the radio then runs factory CarPlay) and never becomes an
additional source of faults. The uninstall card stays the way back.

## Why

A fault in one of our parts can make the radio restart. The hooks are loaded on **every** boot, so a fault hit early in a boot repeats forever (a "boot loop"). The protection marks of beta.11
(`dcc_guard.h`) live in RAM and are gone after a reset; the SD kill switch only helps when the radio gets far enough. The project `perkthefox/mst2-cluster-nav` (TechniSat) had to withdraw its
version 1.1.0 because units went into a permanent reset right after installing; its version 1.1.1 counts boots persistently and removes the libraries from the boot after several boots without
uptime. We take the **idea**, no code.

## The trial run and the journal

- **Journal:** a file `/persistence/mst2-eu-boot.dat` with **15 bytes of text** (for example `J1 P 01 - 3F2A`): format, phase, number of boots without confirmation, reason, check value. It is the
  **only** file of the boot protection outside RAM (the levels of the CarPlay hooks from beta.18 have files of their own, see below). `/persistence` is the radio's writable partition (qnx6, eMMC); `/ffs` was deliberately **not** used because boot-critical files live there.
- **Phases:**
  - **P (trial run):** after an install (or when the journal is missing or damaged). Up to **2** boots without confirmation are allowed, the **3rd** trips.
  - **O (confirmed):** a boot of this install stayed up long enough. Up to **3** boots without confirmation are allowed, the **4th** trips.
  - **T (tripped):** too many boots in a row without confirmation. **Every part stays off** until the install is renewed or the journal is removed.
- **Confirmation:** the part has been running for **120 seconds** in a row (counted from its own start, not from power-on). The HMI part (Java, one pass every 250 ms) confirms first, the video part's worker thread is the second way. Confirming writes `O 00` to the journal.
- **Sequence in every boot:** the **first** part to start (in whatever process) takes a lock file in RAM, reads the journal, counts this boot and writes it (with `fsync` and read-back) **before any part acts**.
  All other parts only read the result (`/dev/shmem/mst2-eu-boot-state`) and wait at most 1.5 s for the deciding part; with no answer they stay out of the way.
- **Tripping:** the journal gets phase `T`, and `/dev/shmem/mst2-eu-disable` is created (the same switch as the kill switch). Parts already running stand down at their next decision, the HMI part does nothing.
  The radio then runs as without the project; the installed files stay until the uninstall.
- **Without a usable journal** (partition not writable, read-back fails): the parts run as before beta.14 (RAM marks and the SD kill switch only) and `/dev/shmem/mst2-eu-boot-nojournal` says so.
  A boot is then **never** confirmed or tripped.

Example: install → boot 1 (P, 1) hangs → boot 2 (P, 2) hangs → boot 3 (P, 3 > 2) trips: the radio starts the third time **without** our parts. If a boot stays up for 2 minutes instead, `O 00` is in the journal afterwards.

## Own process only

A child process inherits `LD_PRELOAD` from its parent, so our library is loaded there too. Beta.14 therefore checks **first** whether the process is the one the part was built for: each part asks via
`dlopen(NULL)` and `dlsym` whether the program has a symbol that **no other program of the firmware** defines (checked against all 397 executables and libraries of the target firmware). See the table
in the German part. In any other process the part does nothing and leaves every mark alone. If the lookup itself cannot work (`dlopen(NULL)` fails or `dlsym(…, "open")` finds nothing), the process counts as the
right one (behaviour as before). Escape: a file `mst2-eu-any-process` in the main folder of the SD card turns the check off. That such child processes exist and used to cause false strikes is **a suspicion**, not a finding
(not shown in any tester log).

## What is touched

The journal (15 bytes, `/persistence/mst2-eu-boot.dat`; one write per boot plus one on confirmation; **removed** by the installer and the uninstaller), the level journal (19 bytes, `/persistence/mst2-eu-ap.dat`, from beta.18;
one write per process start and two per phone connection, with `fsync` and read-back; **removed** by the installer and the uninstaller), the level log (text, `/persistence/mst2-eu-ap.log` and `….log.1`, from beta.18; appended, at most 12,000 bytes per file;
**removed** by the uninstaller, the installer leaves it), a probe file `/persistence/.mst2-write-test` (installer only, deleted at once) and RAM files (`/dev/shmem/mst2-eu-boot-lock`, `-state`, `-nojournal`, `mst2-eu-disable`).
Nothing else, nothing in `/ffs`. The installer checks **before any change** that `/persistence` exists **and** is
writable and aborts otherwise (nothing changed, no backup made). Exception: with a file `schutz-optional.txt` in the card's `mst2d-carplay-aid` folder the installation goes on **with a warning and without the boot-loop protection**.

## Re-arming

**Reinstall** (the installer removes an old journal; uninstall first if still installed) or put a file `mst2-eu-rearm` into the card's `mst2d-carplay-aid` folder and repeat a boot with the SD script: it removes the journal **and the level journal** (the level log stays) and renames
the file (`mst2-eu-rearm.erledigt_…`). The next boot is a trial run again, and the CarPlay hooks start at level 0 again.

## Levels of the CarPlay hooks (from beta.18)

**Reason:** in beta.17 the CarPlay hooks acted in a radio for the first time, and the CarPlay connection broke off ([`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md), test 5). The boot protection above does not help there: the radio does not
restart, only the phone's connection fails, and nothing told the next start that the last attempt went wrong. The rule since then: **factory CarPlay always works first.** Our change is switched on in levels, and every level has
to survive a real connection first.

| Level | What the hooks do |
|---|---|
| **0** | installed, but only watching: every answer stays the factory's, only numbers are recorded |
| **1** | description of the second display as schema A (appended to the factory list), stream 111 is received, `showUI` and `forceKeyFrame` are sent |
| **2** | as 1, plus the start message 0x5200 (iAP2) from a thread of its own |
| **3** | as 2, plus the map options in the request (`showETA`, `showSpeedLimit`, `maneuverLayout`) |
| **X** | off: the hooks are not installed at all (the state of beta.16) |

- **Journal:** `/persistence/mst2-eu-ap.dat`, **19 bytes of text**, for example `A1 1 3 0 0 07 6FD2`: format, level of the **next** connection, ceiling, strikes, open (1 = an attempt is running and not yet judged), number of starts with hooks,
  check value (16 bit; a deviation at any position is refused). Written with `fsync` and read-back.
- **An attempt is one connection of the phone:** it begins with the first `/info` or `SETUP` (the journal says "open" **before** any answer is changed) and ends with the teardown of the whole session.
  - **good:** the connection stayed up at least **15 seconds** (or ended after that): the strikes are cleared and the next connection runs one level higher, as long as the ceiling (default 3) is not reached.
  - **bad:** the phone ended the connection sooner: one strike.
  - **open:** a process starts and finds "open" in the journal: the last attempt never ended (crash, reset, power lost): one strike.
  - **two strikes in a row** take the level one down (0 goes to X), and that level becomes the new ceiling. Nothing goes back up by itself except after a good attempt; a reinstall starts at level 0 again.
  - **A level always applies to the next connection,** never in the middle of one.
- **A fresh installation starts at level 0:** the first connection changes nothing and only watches. Every good connection takes the next one a level up, so a failure always belongs to exactly one level.
- **Without a usable journal at the start** (neither readable **nor** writable) the hooks are **not installed at all**; the radio runs factory CarPlay (log line "the attempt journal cannot be read and written"). If the journal fails only in
  the middle of a run, the running connection stays at level 0 (nothing changes) and recording stops.
- **Two short connections** (under 15 s, for example the plug pulled too early) count like two failures and switch the hooks off. That is intended (better off once too early), but important for testers: keep every connection up for at least 1 minute.
- **Log:** `/persistence/mst2-eu-ap.log`, lines of the form `s07 t=123456 L1 text 42`: number of starts, the radio's time in ms (0 in the start code), level according to the journal, event. Only appended and never read by us; renamed to `….log.1`
  at the start of a process once it exceeds 6,000 bytes; nothing more is written at 12,000 bytes per file (the early lines are the interesting ones); key lines are flushed with `fsync` so that they survive a reset.
- **Evidence:** the permanent logger of the SD card copies the journal and both log files (`journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt`) and, after a crash, saves the **core files from `/persistence/coredumps`**
  (limited: 16 MB per file, 64 MB in total, at most 20 files, duplicates are recognised; notes in `abstuerze.txt`; reading and copying only, nothing is deleted on the radio). `node tools/diagnose.cjs` shows the row
  "Levels of the CarPlay hooks (journal)".
- **What the levels do not catch:** a crash of the `airplay` process on the very first call of a hook is only seen by the next start ("open" in the journal); the damage is limited to at most two aborted connections. A boot loop that
  could come out of it is caught by the boot protection above; the kill switch and the uninstall card stay independent of all this.
- **Not checked in a radio:** everything here. Whether the journal is written and read like this inside the `airplay` process, whether the time assumption (15 s) holds, whether level 0 really changes nothing, whether the levels move as planned.
  The way back stays the uninstall card.
- **Checked (computer only):** `native/delphi-qnx/test/ap_host.c` (107 checks: building and reading the record with four fixed vectors, every single falsified byte at all 19 positions, lengths 0 to 22, the ladder, strikes, open attempts,
  wrap of the clock, rotation and limits of the log, failures of the file system), diagnosis tests with the same vectors, rehearsals of the installer and the SD cards (re-arming, logger, saving of the core files, uninstall).

## What the log shows

In RAM `/dev/shmem/mst2-eu-rgi.log` (the permanent logger copies it as `hook_mst2-eu-rgi.log`), lines `guard <part>: …`: `trial boot counted` / `boot counted`, `boot confirmed (stayed up)`,
`too many boots in a row that did not stay up: breaker tripped, every part off`, `breaker tripped earlier: every part stays off`, `no usable journal: …`, `not the program this part is made for (child process): pass-through`.
The permanent logger also copies the journal itself as `journal_boot.txt` into the run folder.

## Limits and what is not checked

- **Not checked on the radio:** whether `/persistence` is writable at run time, how long `fsync` takes during library loading, that the journal survives a reset, that `dlopen(NULL)`/`dlsym` answer as intended inside
  `NavigationServer`, that the HMI confirmation loop really runs. Any of these assumptions can be wrong.
- **A fault before the first journal write** (in the loader, before our code runs) is **not** caught. Only the uninstall card helps there.
- **False tripping is possible:** several short boots in a row (each under 2 minutes: ignition on and off again) count as unconfirmed; in the trial run three of them already trip. The radio then runs as without the project
  (safe, but without the function); re-arm as above. That is intended: better off once too early than a loop.
- **If neither the HMI part nor the video part runs** (for example because the Java bundle is not loaded), a boot is never confirmed and the project switches itself off after 3 boots. Also intended, and visible in the log.
- The protection does not prevent a fault, it **limits the consequences**: at most 2 (trial) or 3 (confirmed) failed boots.
- Whether it helps with the earlier failure (the radio dropped out after some minutes with an iPhone connected) is open: there the radio ran longer than 2 minutes first and would have been confirmed.

## Checked (computer only)

`native/delphi-qnx/test/boot_host.c` (over 50 checks with a mock file system, including failure cases), `guard_host.c`, the Java test `hmi/test/…/Check.java` with the same check-value vectors as the C side. Installer rehearsal
`tools/rehearse-install.sh` (mksh and dash, three environments): an old journal is removed, missing or read-only storage aborts before any change, `schutz-optional.txt` lets it go on with a warning, the uninstall removes the
journal and leaves the unit byte-identical to before.
