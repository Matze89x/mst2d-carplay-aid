# Related projects, sources and what is not here

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

This is an independent community project for **one** unit (`MST2_EU_VW_P0879D`). It stands on the shoulders of others. The table says what we
**learned or took** from whom. Licence entries are those of the respective projects (please read them there); reviewed as of 2026-12-03; the rows for `tehfalcon-vw/mst2-nar-carplay-maps`, `ouyangno54/682-CarPlayKombi` and `KleinDevEur/mst2-eu-carplay-maps` were corrected on 2026-12-12 after a file comparison.

| Project | What it is | Licence (per project) | What we have from it |
|---|---|---|---|
| [`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) | CarPlay route guidance and map video in the cluster, North America (`P0867D`) | MIT | **code taken** (fork, see [`NOTICE`](../NOTICE), [`AENDERUNGEN.md`](archive/AENDERUNGEN.md)); this includes the route guidance decoder in `native/rgi` (`dcc_route.c`, `dcc_log.c`, `dcc_rgi.c`, `dcc_identify.c`), which was **byte-identical** to the fork up to beta.24 and was in part substantially rewritten in beta.25 (details in [`NOTICE`](../NOTICE)) |
| [`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) | basis of the original | MIT | **code taken** (protocol core, analyzer), see [`NOTICE`](../NOTICE) |
| [`perkthefox/mst2-cluster-nav`](https://github.com/perkthefox/mst2-cluster-nav) | route guidance in the cluster for TechniSat MST2 (a different radio from Delphi) | Creative Commons BY-NC-SA 4.0 | **ideas and facts only** (route guidance flow, protection switches, the boot-loop breaker and the own-process check from version 1.1.1, gaps in our code); **no code, no text taken** |
| [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) | Android Auto in the cluster on the same software train; a different cluster, radio without factory navigation | mixed, with non-commercial terms (`LICENSE.md` there) | **ideas and facts only** (the system manager's CRC contract, see [`INTEGRITAET.md`](INTEGRITAET.md); two-stage removal with a journal and check sum; pacing and processing of its video stream, see [`BILDQUALITAET.md`](BILDQUALITAET.md) and [`VIDEOPROFIL.md`](VIDEOPROFIL.md)); **no code, no text taken** |
| [`1mikew/mst2-altscreen-carplay`](https://github.com/1mikew/mst2-altscreen-carplay) | CarPlay map view in the cluster (Virtual Cockpit) for MST2 (TechniSat) | GPL-3.0 | **facts only** (layout of the view-area message, behaviour of `showUI`/`forceKeyFrame`, keys of the second display's description, the hint that writing into library code can fail in the radio); **no code and no text taken**; the corresponding parts from beta.17 (`altctl.c`, `info_schema.c`, `got_hook.c`) are our own code |
| [`luka-dev/mib2q-carplay-rgi`](https://github.com/luka-dev/mib2q-carplay-rgi) | CarPlay map, route guidance and sound in the cluster for Audi **MHI2Q** (a different radio, a different processor) | GPL-3.0 | **facts only** (documentation on the frame rate of the second display, on the vehicle identifier `PPID` and on the phone's outgoing queue; source of the statements in [`BILDQUALITAET.md`](BILDQUALITAET.md), there with the note that they were measured on a lab phone); **no code, no text taken**, nothing of it built in |
| [`ouyangno54/682-CarPlayKombi`](https://github.com/ouyangno54/682-CarPlayKombi) | CarPlay navigation in the cluster, PQ35 cars with MST2 (TechniSat) | MIT (`Copyright (c) 2026 ouyang-labs`) | **facts taken, no source text** (beta.25): reading the iAP2 messages 0x5201/0x5202 from the driver log, the assignment of the maneuver types to the elements of the cluster display (stated there as checked in a car), the distance thresholds and the bar. The rule set and the thresholds of the distance gate (widths 200/400/500 m, speed hysteresis 65/75 km/h, the slow-approach rule, the set of types without a gate) come from the file `CpkNavFeed.java` of that project; the document there (table 2, section 0) holds only the three widths. Table and code are **our own** (`Maneuver.java`, the gate as an own rewrite without code of that file); credit and the MIT permission text in [`NOTICE`](../NOTICE). Whether the assignment also holds for the cluster intended here is **UNPROVEN** (see [`PFEILE.md`](PFEILE.md)) |
| [`ipaifix/mst2-carplay-scale`](https://github.com/ipaifix/mst2-carplay-scale) | display size for CarPlay, MST2 (TechniSat) | MIT | **only the idea of a one-shot trial start ("Trial Boot")**; nothing taken |
| [`tehfalcon-vw/mst2-zr-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-zr-nar-carplay-maps), [`tehfalcon-vw/mst2-pq-nar-phone-nav`](https://github.com/tehfalcon-vw/mst2-pq-nar-phone-nav) | sister projects for other MST2 trains (TechniSat) | CC BY-NC-SA 4.0 / CC BY-NC 4.0 | **ideas only** (trial start); **no code, no text taken** |
| [`KleinDevEur/mst2-eu-carplay-maps`](https://github.com/KleinDevEur/mst2-eu-carplay-maps) | port of the original to a different software train (`P0891D`) | MIT | the route guidance decoder in `native/rgi` was also **byte-identical** to its files up to beta.24 (it comes from the same line as `tehfalcon-vw`); credit in [`NOTICE`](../NOTICE). This project supports **only** `P0879D` |
| Congo & Duke (Telnet unlock / SD script), NavIgnore | access to the radio, dual navigation | not assessed by us | **not included** (see below); the installer only detects whether the known NavIgnore variant of `runHMI.sh` is present |

## What this repository does not contain

- No firmware, no parts of it, no unpacked or decompiled vendor files. The target description ([`targets/`](../targets/MST2_EU_VW_P0879D.json))
  holds only file names, sizes and SHA-256 values with which the installer recognises the right unit.
- No unlock, no credentials, no scripts or files of the community unlocks (Congo/Duke, NavIgnore, Autobackup). The NavIgnore `runHMI.sh` is not here
  either; it is passed in as a separate input at build time and only described by size and SHA-256.
- No code and no text from the projects marked above as "ideas/facts only" (`perkthefox`, `tetesh`, `1mikew`, `luka-dev`, `ipaifix`, `tehfalcon-vw` ZR/PQ). From `682-CarPlayKombi`, **facts** (table values, thresholds) are used, but no source text and no text; the code is our own.
- No vehicle or personal data, no VINs, no logs from vehicles.

## Note on the cluster

tetesh's tested project uses a **different cluster** (part number `5NA 920 790 D`) on a radio **without** factory navigation. Its results do **not**
automatically apply to the AID 1 intended here (`5NA 920 791`) and a radio **with** factory navigation; that project asks for the same caution for every cluster version.
Which cluster versions fit this project is open and is to be settled by tester reports ([`TESTEN.md`](TESTEN.md)).

---

<a id="deutsch"></a>

# Verwandte Projekte, Quellen und was hier nicht liegt

Dieses Projekt ist ein unabhängiges Gemeinschaftsprojekt für **ein** Gerät (`MST2_EU_VW_P0879D`). Es steht auf den Schultern anderer. Die Tabelle nennt,
was wir von wem **gelernt oder übernommen** haben. Lizenzangaben sind die der jeweiligen Projekte (bitte dort nachlesen); Stand der Durchsicht: 2026-12-03; die Zeilen zu `tehfalcon-vw/mst2-nar-carplay-maps`, `ouyangno54/682-CarPlayKombi` und `KleinDevEur/mst2-eu-carplay-maps` wurden am 2026-12-12 nach einem Dateivergleich berichtigt.

| Projekt | Was es ist | Lizenz (laut Projekt) | Was wir davon haben |
|---|---|---|---|
| [`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) | CarPlay-Routenführung und Kartenvideo im Kombi, Nordamerika (`P0867D`) | MIT | **Code übernommen** (Fork, siehe [`NOTICE`](../NOTICE), [`AENDERUNGEN.md`](archive/AENDERUNGEN.md)); darunter der Dekoder der Zielführung in `native/rgi` (`dcc_route.c`, `dcc_log.c`, `dcc_rgi.c`, `dcc_identify.c`), der bis beta.24 **bytegleich** mit dem Fork war und in beta.25 teils wesentlich umgeschrieben wurde (Einzelheiten in [`NOTICE`](../NOTICE)) |
| [`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) | Grundlage des Originals | MIT | **Code übernommen** (Protokollkern, Analysewerkzeug), siehe [`NOTICE`](../NOTICE) |
| [`perkthefox/mst2-cluster-nav`](https://github.com/perkthefox/mst2-cluster-nav) | Routenführung im Kombi für TechniSat-MST2 (anderes Radio als Delphi) | Creative Commons BY-NC-SA 4.0 | **Nur Ideen und Fakten gelesen** (Ablauf der Routenführung, Schutzschalter, Boot-Schleifen-Bremse und Prüfung des eigenen Prozesses ab Version 1.1.1, Lücken in unserem Code); **kein Code, kein Text übernommen** |
| [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) | Android Auto im Kombi auf demselben Software-Zug; anderes Kombi, Radio ohne Werksnavigation | gemischt, mit nicht kommerziellen Bedingungen (`LICENSE.md` dort) | **Nur Ideen und Fakten gelesen** (CRC-Vertrag der Systemverwaltung, siehe [`INTEGRITAET.md`](INTEGRITAET.md); zweistufiger Rückbau mit Journal und Prüfsumme; Takt und Aufbereitung des Videostroms dort, siehe [`BILDQUALITAET.md`](BILDQUALITAET.md) und [`VIDEOPROFIL.md`](VIDEOPROFIL.md)); **kein Code, kein Text übernommen** |
| [`1mikew/mst2-altscreen-carplay`](https://github.com/1mikew/mst2-altscreen-carplay) | CarPlay-Kartenansicht im Kombi (Virtual Cockpit) für MST2 (TechniSat) | GPL-3.0 | **Nur Fakten gelesen** (Aufbau der Anzeigebereich-Nachricht, Verhalten von `showUI`/`forceKeyFrame`, Schlüssel der Beschreibung der zweiten Anzeige, Hinweis, dass das Schreiben in Bibliothekscode im Radio scheitern kann); **kein Code und kein Text übernommen**; die entsprechenden Teile ab beta.17 (`altctl.c`, `info_schema.c`, `got_hook.c`) sind eigener Code |
| [`luka-dev/mib2q-carplay-rgi`](https://github.com/luka-dev/mib2q-carplay-rgi) | CarPlay-Karte, Routenführung und Ton im Kombi für Audi **MHI2Q** (anderes Radio, anderer Prozessor) | GPL-3.0 | **Nur Fakten gelesen** (Dokumentation zur Bildrate der zweiten Anzeige, zur Fahrzeug-Kennung `PPID` und zur ausgehenden Warteschlange des Telefons; Quelle der Aussagen in [`BILDQUALITAET.md`](BILDQUALITAET.md), dort mit dem Hinweis, dass sie an einem Labor-Telefon gemessen sind); **kein Code, kein Text übernommen**, nichts davon eingebaut |
| [`ouyangno54/682-CarPlayKombi`](https://github.com/ouyangno54/682-CarPlayKombi) | CarPlay-Navigation im Kombi, PQ35-Fahrzeuge mit MST2 (TechniSat) | MIT (`Copyright (c) 2026 ouyang-labs`) | **Tatsachen übernommen, kein Quelltext** (beta.25): Auswertung der iAP2-Meldungen 0x5201/0x5202 im Treiberprotokoll, die dort als im Auto geprüft angegebene Zuordnung der Manövertypen zu den Elementen der Kombi-Anzeige, die Entfernungsschwellen und der Balken. Das Regelwerk und die Schwellen des Entfernungstors (Weiten 200/400/500 m, Geschwindigkeits-Hysterese 65/75 km/h, Regel fürs langsame Heranrollen, Menge der Typen ohne Tor) stammen aus der Datei `CpkNavFeed.java` dieses Projekts; das Dokument dort (Tabelle 2, Abschnitt 0) enthält nur die drei Weiten. Tabelle und Code sind **eigen** (`Maneuver.java`, das Tor als eigene Neufassung ohne Code der Datei); Namensnennung und MIT-Erlaubnistext in [`NOTICE`](../NOTICE). Ob die Zuordnung auch für das hier vorgesehene Kombi gilt, ist **UNBELEGT** (siehe [`PFEILE.md`](PFEILE.md)) |
| [`ipaifix/mst2-carplay-scale`](https://github.com/ipaifix/mst2-carplay-scale) | Anzeigegröße für CarPlay, MST2 (TechniSat) | MIT | **Nur die Idee des einmaligen Probestarts („Trial Boot") gelesen**; nichts übernommen |
| [`tehfalcon-vw/mst2-zr-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-zr-nar-carplay-maps), [`tehfalcon-vw/mst2-pq-nar-phone-nav`](https://github.com/tehfalcon-vw/mst2-pq-nar-phone-nav) | Schwesterprojekte für andere MST2-Züge (TechniSat) | CC BY-NC-SA 4.0 beziehungsweise CC BY-NC 4.0 | **Nur Ideen gelesen** (Probestart); **kein Code, kein Text übernommen** |
| [`KleinDevEur/mst2-eu-carplay-maps`](https://github.com/KleinDevEur/mst2-eu-carplay-maps) | Portierung des Originals auf einen anderen Software-Zug (`P0891D`) | MIT | Der Dekoder der Zielführung in `native/rgi` war bis beta.24 auch mit dessen Dateien **bytegleich** (er stammt aus derselben Linie wie `tehfalcon-vw`); Namensnennung in [`NOTICE`](../NOTICE). Dieses Projekt unterstützt **nur** `P0879D` |
| Congo & Duke (Freischaltung von Telnet/SD-Skript), NavIgnore | Zugang zum Radio, Dual-Navigation | nicht von uns beurteilt | **nicht enthalten** (siehe unten); der Installer erkennt nur, ob die bekannte NavIgnore-Variante von `runHMI.sh` vorliegt |

## Was dieses Repository nicht enthält

- Keine Firmware, keine Teile davon, keine entpackten oder dekompilierten Herstellerdateien. Die Zielbeschreibung ([`targets/`](../targets/MST2_EU_VW_P0879D.json))
  enthält nur Dateinamen, Größen und SHA-256-Werte, mit denen der Installer das richtige Gerät erkennt.
- Keine Freischaltung, keine Zugangsdaten, keine Skripte oder Dateien der Community-Freischaltungen (Congo/Duke, NavIgnore, Autobackup).
  Auch die NavIgnore-`runHMI.sh` liegt hier nicht; sie wird beim Bau als eigene Eingabe übergeben und nur in der Größe/SHA-256 beschrieben.
- Keinen Code und keinen Text aus den Projekten, bei denen oben „nur Ideen/Fakten gelesen" steht (`perkthefox`, `tetesh`, `1mikew`, `luka-dev`, `ipaifix`, `tehfalcon-vw` ZR/PQ). Bei `682-CarPlayKombi` sind **Tatsachen** (Tabellenwerte, Schwellen) verwendet, aber kein Quelltext und kein Text; der Code ist eigen.
- Keine Fahrzeug- oder Personendaten, keine Fahrgestellnummern, keine Protokolle aus Fahrzeugen.

## Hinweis zum Kombi

Das erprobte Projekt von tetesh nutzt ein **anderes Kombi** (Teilenummer `5NA 920 790 D`) an einem Radio **ohne** Werksnavigation. Dessen Ergebnisse
gelten **nicht** automatisch für das hier vorgesehene AID 1 (`5NA 920 791`) und ein Radio **mit** Werksnavigation; das Projekt `tetesh/mst2-delphi-mod` verlangt dieselbe Vorsicht für alle Kombi-Versionen.
Welche Kombi-Versionen zu diesem Projekt passen, ist offen und wird über Tester-Berichte geklärt ([`TESTEN.md`](TESTEN.md)).
