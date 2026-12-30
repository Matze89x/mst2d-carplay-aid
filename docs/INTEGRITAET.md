# Checksums of the system manager: the CRC contract (as of beta.12)

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

> **In short:** the radio (`MST2_EU_VW_P0879D`, MU 0879) computes checksums over some startup files, among them `/etc/procman_core.cfg` and
> `/extbin/apps/hmi/HMI/runHMI.sh`. If one is replaced by a file with a **different length or CRC32**, the result changes. Since beta.12 this
> project ships both files prepared so that **length and CRC32 equal the original**. Whether that removes the drop-outs when the iPhone is connected
> is an **assumption**, **not checked in a vehicle**.

## What is documented (source: tetesh)

The project [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) (Android Auto in the cluster, same software train, reported by that
project to be tested in a vehicle, **a different cluster** from the one intended here) describes in its documentation ("MU0879: CRC32 and SystemManager integrity checks"):

- The radio's `SystemManager` computes CRC32 chains over two fixed file lists.
  SWDL: `/etc/rc`, `/etc/procman_core.cfg`, `/ffs/sbin/InstallationManager`, `/ffs/sbin/APUpdate`.
  Apps: `AudioManager`, `/ifs2/SWaP`, `SystemManager`, `ConsoleManager`, `OnlineCoreServices.esd`, `OnlineServices.esd`, `/extbin/apps/hmi/HMI/runHMI.sh`.
- Each file enters with the result of the previous one as its starting value. A replacement therefore gives the same result for **every** starting value
  exactly when **length and CRC32 are equal**.
- What the radio does on a mismatch is **not established** there (reset cause or exact emergency timer left open).

## What we measured ourselves

| File | Original | `runHMI.sh` with NavIgnore (community) | our files up to beta.11 |
|---|---|---|---|
| `runHMI.sh` | 12222 bytes, CRC32 `46C6D4CA` | 12222 bytes, CRC32 `46C6D4CA` | 12276 bytes, CRC32 `95451AB3` |
| `procman_core.cfg` | 6444 bytes, CRC32 `3F65E978` | – | 6709 bytes, CRC32 `6FE93C8E` |

The community scripts (Congo/Duke, NavIgnore) keep length **and** CRC32: whitespace is shortened, the length gained pays for the change, and four
correction bytes sit behind a comment at the end of the file. Up to beta.11 our installer did **not** do this.

## What we do not know

- **Whether the deviation caused the drop-outs.** In the vehicle tests (see [`FAHRZEUGTESTS.md`](archive/FAHRZEUGTESTS.md)) the radio reset about 5.5 to 6 minutes after
  start; that fits a timer from the start rather than necessarily the iPhone. This is a **guess from the timing**, not evidence.
  **Decisive test:** install beta.12, connect **no iPhone**, wait at least 12 minutes (procedure in [`TESTEN.md`](TESTEN.md)).
- Whether the radio's process parser tolerates the shortened spaces in `procman_core.cfg`. The community scripts shorten the same way.
- Whether further files (`/etc/rc`, programs) matter. We do not change them.

## How beta.12 does it

1. At **build** time (not on the radio) the changed file is produced: functionally only what we need (the jar in the boot class path, or the three start
   lines); decoration lines and blank lines (`runHMI.sh`) or alignment spaces outside quotes (`procman_core.cfg`) are shortened until the original length is reachable.
2. The file ends with a comment line `#crc-neutral …` holding four **printable** correction bytes that bring the CRC32 to the original's value
   (source: [`tools/crc-neutral.cjs`](../tools/crc-neutral.cjs), tests: [`test/crc-neutral.test.cjs`](../test/crc-neutral.test.cjs)).
3. The build checks length and CRC32 against the original; the installer checks the prepared file's length against the file on the radio and its SHA-256
   against `stage.conf`, and only copies. Nothing is computed on the radio (it has no `cksum` or `sha256sum`).

## Check it yourself (on a computer, with a copy of the file)

```sh
wc -c < runHMI.sh
python3 -c "import sys,zlib;print('%08X'%zlib.crc32(open(sys.argv[1],'rb').read()))" runHMI.sh
```

Length and value must equal the original (see the table above).

## Origin and licence

The insight (which files, that length and CRC32 count) comes from tetesh's public documentation. That project is under a mixed licence with
non-commercial terms (see its `LICENSE.md`); **we copied neither code nor text.** The implementation here (own code, MIT) rests on the standard
technique of choosing four bytes so that a CRC32 hits a target value. More about related projects: [`QUELLEN.md`](QUELLEN.md).

---

<a id="deutsch"></a>

# Prüfsummen der Systemverwaltung: der CRC-Vertrag (Stand beta.12)

> **Kurz:** Das Radio (`MST2_EU_VW_P0879D`, MU 0879) bildet Prüfsummen über einige Startdateien, darunter `/etc/procman_core.cfg` und
> `/extbin/apps/hmi/HMI/runHMI.sh`. Ersetzt man eine davon durch eine Datei mit **anderer Länge oder anderem CRC32**, ändert sich das Ergebnis.
> Seit beta.12 liefert dieses Projekt beide Dateien so vorbereitet, dass **Länge und CRC32 dem Original entsprechen**. Ob das die
> Ausfälle beim Anschließen des iPhones beseitigt, ist eine **Annahme**, **im Fahrzeug nicht geprüft**.

## Was dokumentiert ist (Quelle: tetesh)

Das Projekt [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) (Android Auto im Kombi, gleicher Software-Zug, nach Angabe des
Projekts im Fahrzeug erprobt, **anderes Kombi** als hier vorgesehen) beschreibt in seiner Dokumentation („MU0879: CRC32 and SystemManager integrity checks"):

- Die `SystemManager` des Radios berechnet CRC32-Ketten über zwei feste Dateilisten.
  SWDL: `/etc/rc`, `/etc/procman_core.cfg`, `/ffs/sbin/InstallationManager`, `/ffs/sbin/APUpdate`.
  Apps: `AudioManager`, `/ifs2/SWaP`, `SystemManager`, `ConsoleManager`, `OnlineCoreServices.esd`, `OnlineServices.esd`, `/extbin/apps/hmi/HMI/runHMI.sh`.
- Jede Datei geht mit dem Ergebnis der vorigen als Startwert ein. Zwei Dateien liefern deshalb für **jeden** Startwert dasselbe Ergebnis genau dann,
  wenn **Länge und CRC32 gleich** sind.
- Was das Radio bei einer Abweichung tut, ist dort **nicht festgestellt** („reset cause or exact emergency timer" offen).

## Was wir selbst gemessen haben

| Datei | Original | `runHMI.sh` mit NavIgnore (Community) | unsere Dateien bis beta.11 |
|---|---|---|---|
| `runHMI.sh` | 12222 Byte, CRC32 `46C6D4CA` | 12222 Byte, CRC32 `46C6D4CA` | 12276 Byte, CRC32 `95451AB3` |
| `procman_core.cfg` | 6444 Byte, CRC32 `3F65E978` | – | 6709 Byte, CRC32 `6FE93C8E` |

Die Community-Skripte (Congo/Duke, NavIgnore) halten Länge **und** CRC32 ein: Leerraum wird gekürzt, die gewonnene Länge füllt die Änderung, und vier
Korrekturbytes stehen hinter einem Kommentar am Dateiende. Bis beta.11 hat unser Installer das **nicht** getan.

## Was wir nicht wissen

- **Ob die Abweichung die Ausfälle verursacht hat.** In den Fahrzeugtests (siehe [`FAHRZEUGTESTS.md`](archive/FAHRZEUGTESTS.md)) setzte sich das Radio etwa 5,5 bis 6 Minuten
  nach dem Start zurück; das passt zu einem Zeitgeber ab Start und nicht zwingend zum iPhone. Das ist eine **Vermutung aus dem Zeitverlauf**, kein Beleg.
  **Entscheidender Test:** beta.12 installieren, **kein iPhone** anschließen, mindestens 12 Minuten warten (Ablauf in [`TESTEN.md`](TESTEN.md)).
- Ob der Prozess-Parser des Radios die gekürzten Leerzeichen in `procman_core.cfg` verträgt. Die Community-Skripte kürzen ebenso.
- Ob weitere Dateien (`/etc/rc`, Programme) betroffen sind. Wir ändern sie nicht.

## Wie beta.12 es macht

1. Beim **Bau** (nicht auf dem Radio) wird die geänderte Datei erzeugt: funktional nur das, was wir brauchen (das Jar im Boot-Klassenpfad bzw. die drei
   Startzeilen); Zierlinien und Leerzeilen (`runHMI.sh`) oder Ausrichtungs-Leerzeichen außerhalb von Anführungszeichen (`procman_core.cfg`) werden gekürzt,
   bis die Länge des Originals erreichbar ist.
2. Am Ende steht eine Kommentarzeile `#crc-neutral …` mit vier **druckbaren** Korrekturbytes, die den CRC32 auf den Wert des Originals bringen
   (Quelltext: [`tools/crc-neutral.cjs`](../tools/crc-neutral.cjs), Tests: [`test/crc-neutral.test.cjs`](../test/crc-neutral.test.cjs)).
3. Der Bau prüft Länge und CRC32 gegen das Original; der Installer prüft die Länge der vorbereiteten Datei gegen die Datei auf dem Radio und die SHA-256
   gegen `stage.conf`, und kopiert nur. Nichts wird auf dem Radio berechnet (dort fehlen `cksum` und `sha256sum`).

## Selbst nachprüfen (auf einem Rechner, mit einer Kopie der Datei)

```sh
wc -c < runHMI.sh
python3 -c "import sys,zlib;print('%08X'%zlib.crc32(open(sys.argv[1],'rb').read()))" runHMI.sh
```

Länge und Wert müssen mit dem Original übereinstimmen (siehe Tabelle oben).

## Herkunft und Lizenz

Die Erkenntnis (welche Dateien, dass Länge und CRC32 zählen) stammt aus der öffentlichen Dokumentation von tetesh. Dessen Projekt steht unter einer
gemischten Lizenz mit nicht kommerziellen Bedingungen (siehe dortige `LICENSE.md`); **wir haben weder Code noch Text übernommen.** Die Umsetzung hier
(eigener Code, MIT) beruht auf dem Standardverfahren, vier Bytes so zu wählen, dass ein CRC32 einen Zielwert trifft. Mehr zu verwandten Projekten: [`QUELLEN.md`](QUELLEN.md).
