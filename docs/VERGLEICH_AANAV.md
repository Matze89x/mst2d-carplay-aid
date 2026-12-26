# Vergleich mit AANAV 0.17 / Comparison with AANAV 0.17

Quelle / source: https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC (gelesen am 2026-12-26, Fassung 0.17; PolyForm Noncommercial).
Von dort wurde **kein Code übernommen**; die Punkte unten sind Beobachtungen aus dessen Beschreibung und eigene Umsetzungen.
No code was taken from there; the points below are observations from its description and our own implementations.

## Deutsch

Das Projekt läuft auf derselben Software (`MST2_EU_VW_P0879D`, STD2 Nav) und nutzt dieselbe Bildstelle im NavigationServer wie wir
(`0x252758`, dort als Herkunft genannt). Laut Autor ist es mit Fassung 0.11 gefahren worden; 0.16/0.17 sind nur im Simulator geprüft.

| Punkt | Dort | Bei uns bis beta.31 | Bei uns ab beta.32 |
|---|---|---|---|
| Ausgerichteter Speicher der C-Bibliothek des Radios (laut Autor zu kurze Blöcke, Absturz Minuten später) | wird gemieden | Decoder rief `posix_memalign` des Radios | eigene Schicht `feed/ve_mem.c` auf einfachem `malloc`; die Prüfung verbietet `posix_memalign` |
| Thumb-Code (läuft laut Autor auf diesem Radio nicht) | wird beim Bau abgelehnt | nicht geprüft (unser Bau erzeugte keinen) | Bau des Decoders bricht bei Thumb-Code ab |
| Unausgerichtete Zugriffe im Decoder | abgeschaltet | `-mno-unaligned-access`, aber FFmpeg mit „fast unaligned" | zusätzlich `--disable-fast-unaligned` |
| Helligkeitsbereich: iPhone 0–255, Kombi 16–235 | wird umgerechnet | nicht umgerechnet | wird umgerechnet (`src/ve_feed.c`) |
| Zwei Fäden gleichzeitig in der Bildübergabe | einer zur Zeit | ungeschützt | einer zur Zeit |
| Decoder als eigenes Programm (Absturz startet das Radio nicht neu) | ja | nein, im NavigationServer | **noch nicht** |
| Decoder mit NEON (schneller) | ja | nein | **noch nicht** |
| Verkleinern außerhalb der Bildübergabe | ja | nein, in der Übergabe | **noch nicht** |
| Datenbremse zum Kombi | ja | nein | **noch nicht** |
| Pfeile, Titel/Interpret, Titelbild, Menükachel | nein | ja (im Auto ungeprüft) | unverändert |

Stand beta.32: nur am Rechner geprüft, nicht im Auto.

## English

That project runs on the same software (`MST2_EU_VW_P0879D`, STD2 Nav) and uses the same hand-over point in the NavigationServer as we do
(`0x252758`, credited there). According to its author it was driven with version 0.11; 0.16/0.17 were tested in a simulator only.

| Point | There | Here up to beta.31 | Here from beta.32 |
|---|---|---|---|
| Aligned allocation of the radio's C library (reported to return short blocks, crash minutes later) | avoided | the decoder called the radio's `posix_memalign` | own layer `feed/ve_mem.c` on plain `malloc`; the check forbids `posix_memalign` |
| Thumb code (reported not to run on this radio) | refused at build time | not checked (our build produced none) | the decoder build stops on Thumb code |
| Unaligned accesses in the decoder | switched off | `-mno-unaligned-access`, but FFmpeg with "fast unaligned" | `--disable-fast-unaligned` added |
| Range: iPhone 0–255, cluster 16–235 | converted | not converted | converted (`src/ve_feed.c`) |
| Two threads in the hand-over at once | one at a time | unprotected | one at a time |
| Decoder as its own program (a crash does not restart the radio) | yes | no, inside the NavigationServer | **not yet** |
| Decoder with NEON (faster) | yes | no | **not yet** |
| Scaling outside the hand-over | yes | no, inside it | **not yet** |
| Limit for the data to the cluster | yes | no | **not yet** |
| Arrows, title/artist, cover, menu tile | no | yes (untested in a car) | unchanged |

State of beta.32: checked on a computer only, not in a car.
