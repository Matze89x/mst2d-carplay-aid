# Verwandte Projekte, Quellen und was hier nicht liegt

**Deutsch zuerst – English version below: [English](#english).**

Dieses Projekt ist ein unabhängiges Gemeinschaftsprojekt für **ein** Gerät (`MST2_EU_VW_P0879D`). Es steht auf den Schultern anderer. Die Tabelle nennt,
was wir von wem **gelernt oder übernommen** haben. Lizenzangaben sind die der jeweiligen Projekte (bitte dort nachlesen); Stand der Durchsicht: 2026-12-02.

| Projekt | Was es ist | Lizenz (laut Projekt) | Was wir davon haben |
|---|---|---|---|
| [`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) | CarPlay-Routenführung und Kartenvideo im Kombi, Nordamerika (`P0867D`) | MIT | **Code übernommen** (Fork, siehe [`NOTICE`](../NOTICE), [`AENDERUNGEN.md`](AENDERUNGEN.md)) |
| [`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) | Grundlage des Originals | MIT | **Code übernommen** (Protokollkern, Analysewerkzeug), siehe [`NOTICE`](../NOTICE) |
| [`perkthefox/mst2-cluster-nav`](https://github.com/perkthefox/mst2-cluster-nav) | Routenführung im Kombi für TechniSat-MST2 (anderes Radio als Delphi) | Creative Commons BY-NC-SA 4.0 | **Nur Ideen und Fakten gelesen** (Ablauf der Routenführung, Schutzschalter, Lücken in unserem Code); **kein Code, kein Text übernommen** |
| [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) | Android Auto im Kombi auf demselben Software-Zug; anderes Kombi, Radio ohne Werksnavigation | gemischt, mit nicht kommerziellen Bedingungen (`LICENSE.md` dort) | **Nur Ideen und Fakten gelesen** (CRC-Vertrag der Systemverwaltung, siehe [`INTEGRITAET.md`](INTEGRITAET.md)); **kein Code, kein Text übernommen** |
| `KleinDevEur/mst2-eu-carplay-maps` | Portierung des Originals auf einen anderen Software-Zug (`P0891D`) | MIT | nichts übernommen; dieses Projekt unterstützt **nur** `P0879D` |
| Congo & Duke (Freischaltung von Telnet/SD-Skript), NavIgnore | Zugang zum Radio, Dual-Navigation | nicht von uns beurteilt | **nicht enthalten** (siehe unten); der Installer erkennt nur, ob die bekannte NavIgnore-Variante von `runHMI.sh` vorliegt |

## Was dieses Repository nicht enthält

- Keine Firmware, keine Teile davon, keine entpackten oder dekompilierten Herstellerdateien. Die Zielbeschreibung ([`targets/`](../targets/MST2_EU_VW_P0879D.json))
  enthält nur Dateinamen, Größen und SHA-256-Werte, mit denen der Installer das richtige Gerät erkennt.
- Keine Freischaltung, keine Zugangsdaten, keine Skripte oder Dateien der Community-Freischaltungen (Congo/Duke, NavIgnore, Autobackup).
  Auch die NavIgnore-`runHMI.sh` liegt hier nicht; sie wird beim Bau als eigene Eingabe übergeben und nur in der Größe/SHA-256 beschrieben.
- Keinen Code und keinen Text aus `perkthefox` oder `tetesh`.
- Keine Fahrzeug- oder Personendaten, keine Fahrgestellnummern, keine Protokolle aus Fahrzeugen.

## Hinweis zum Kombi

Das erprobte Projekt von tetesh nutzt ein **anderes Kombi** (Teilenummer `5NA 920 790 D`) an einem Radio **ohne** Werksnavigation. Dessen Ergebnisse
gelten **nicht** automatisch für das hier vorgesehene AID 1 (`5NA 920 791`) und ein Radio **mit** Werksnavigation; sein Projekt verlangt dasselbe für alle Kombi-Versionen.
Welche Kombi-Versionen zu diesem Projekt passen, ist offen und wird über Tester-Berichte geklärt ([`TESTEN.md`](TESTEN.md)).

---

<a id="english"></a>

# Related projects, sources and what is not here

This is an independent community project for **one** unit (`MST2_EU_VW_P0879D`). It stands on the shoulders of others. The table says what we
**learned or took** from whom. Licence entries are those of the respective projects (please read them there); reviewed as of 2026-12-02.

| Project | What it is | Licence (per project) | What we have from it |
|---|---|---|---|
| [`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) | CarPlay route guidance and map video in the cluster, North America (`P0867D`) | MIT | **code taken** (fork, see [`NOTICE`](../NOTICE), [`AENDERUNGEN.md`](AENDERUNGEN.md)) |
| [`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) | basis of the original | MIT | **code taken** (protocol core, analyzer), see [`NOTICE`](../NOTICE) |
| [`perkthefox/mst2-cluster-nav`](https://github.com/perkthefox/mst2-cluster-nav) | route guidance in the cluster for TechniSat MST2 (a different radio from Delphi) | Creative Commons BY-NC-SA 4.0 | **ideas and facts only** (route guidance flow, protection switches, gaps in our code); **no code, no text taken** |
| [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) | Android Auto in the cluster on the same software train; a different cluster, radio without factory navigation | mixed, with non-commercial terms (`LICENSE.md` there) | **ideas and facts only** (the system manager's CRC contract, see [`INTEGRITAET.md`](INTEGRITAET.md)); **no code, no text taken** |
| `KleinDevEur/mst2-eu-carplay-maps` | port of the original to a different software train (`P0891D`) | MIT | nothing taken; this project supports **only** `P0879D` |
| Congo & Duke (Telnet unlock / SD script), NavIgnore | access to the radio, dual navigation | not assessed by us | **not included** (see below); the installer only detects whether the known NavIgnore variant of `runHMI.sh` is present |

## What this repository does not contain

- No firmware, no parts of it, no unpacked or decompiled vendor files. The target description ([`targets/`](../targets/MST2_EU_VW_P0879D.json))
  holds only file names, sizes and SHA-256 values with which the installer recognises the right unit.
- No unlock, no credentials, no scripts or files of the community unlocks (Congo/Duke, NavIgnore, Autobackup). The NavIgnore `runHMI.sh` is not here
  either; it is passed in as a separate input at build time and only described by size and SHA-256.
- No code and no text from `perkthefox` or `tetesh`.
- No vehicle or personal data, no VINs, no logs from vehicles.

## Note on the cluster

tetesh's tested project uses a **different cluster** (part number `5NA 920 790 D`) on a radio **without** factory navigation. Its results do **not**
automatically apply to the AID 1 intended here (`5NA 920 791`) and a radio **with** factory navigation; that project asks for the same caution for every cluster version.
Which cluster versions fit this project is open and is to be settled by tester reports ([`TESTEN.md`](TESTEN.md)).
