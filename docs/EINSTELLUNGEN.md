# The settings, row by row

*Deutsch: [weiter unten](#die-einstellungen-zeile-für-zeile).*

State: work state 0.5.3.20 on `main`. The list below is generated from the menu's own texts, so it says what the radio says. The value in *italics* is the one the package delivers. Rows added after 0.5.2 (for example the two zoom rows) are not in a download yet.

## Where the menu is

Menu > App-Connect > Settings > **CarPlay settings**. The pages are drawn with the radio's own rows. A choice acts at once, there is no "Save". The language follows the radio. "Reset settings" on the page "System" sets every row back to the delivered value after asking.

## The rows

### CarPlay settings


**Map in the cluster**

- **Offer CarPlay to the cluster** - switch, *on*. Off: no map, arrows and texts stay. The radio connects CarPlay again afterwards.
- **Map view** - With instructions, Map only, *Automatic*. Also with the OK key of the steering wheel. Automatic: map only while the radio shows its arrows.
- **Arrival time in the map** - switch, *on*. Only in the view with instructions.
- **Instruction position** - *Top*, Left, Right. Only in the view with instructions. Waze always shows them at the top.

**Arrows and texts**

- **Arrows of the radio** - switch, *on*. Turn arrow and distance, also without the map in the cluster.
- **Text for the arrow** - *Instruction*, Next street, Current street. What the line beside the arrow says.
- **Turn arrow** - *Standard*, Earlier, Always. Standard: 200 to 500 m before the maneuver, by speed. Earlier: twice as far. Always: the next maneuver at any distance.
- **Straight-ahead arrow** - *Always*, From 5 km, From 3 km, From 1 km, Never. While the next maneuver is far away: always, only from this distance on, or never.

**Steering wheel keys**

- **OK key: view** - *Hold*, Press twice, Off. Changes between the map with instructions and the map only.
- **Steering wheel zoom** - *Normal*, Reversed, Off. The map zoom of the steering wheel zooms the iPhone map. Reversed: other direction. Works with Apple Maps and Google Maps, not with Waze.
- **Zoom cluster map in**. One press zooms the iPhone map in the cluster by one step. For steering wheels without a zoom key. Works with Apple Maps and Google Maps, not with Waze.
- **Zoom cluster map out**. One press zooms the iPhone map in the cluster by one step. For steering wheels without a zoom key. Works with Apple Maps and Google Maps, not with Waze.

**More**

- **Advanced** - further page
- **System** - further page

### Advanced


**Display area**

- **Map view** - *Normal*, Vehicle centred, More map, Centre + more, More map +, Centre + more +. The radio connects CarPlay again afterwards.
- **Upper map edge** - *Automatic*, 0, 20, 40, 60, 80, 100, 120, 140, 160. The iPhone puts sign and displays below this picture row. The radio connects CarPlay again afterwards.
- **Lower map edge** - *Automatic*, 0, 20, 40, 60, 80, 100, 120, 140, 160. The iPhone keeps this many picture rows free at the bottom. The radio connects CarPlay again afterwards.
- **Display position** - *Automatic*, Left, Centre, Right. Where the iPhone puts its turn card, arrival time and sign. The radio connects CarPlay again afterwards.
- **Follow the cluster view (test)** - switch, *on*. 12.3 inch: with small dials the displays of the iPhone move outwards. The radio connects CarPlay again afterwards.

**Picture and speed**

- **Picture directly, no conversion** - switch, *off*. Least load for the radio. Goes back by itself when the picture breaks off too often.
- **Pictures per second** - 10, *12*, 15, 20. Fewer take load off the radio. It connects CarPlay again afterwards.

**Radio screen (iOS 26+)**

- **Scaling (%)** - *100*, 110, 115, 120, 125. Only iOS 26 and later: more fits on the screen of the radio. The radio connects CarPlay again afterwards.

**Arrows and texts**

- **Long texts** - *In turn*, One line. In turn: the text in parts, each for 3 seconds.

### System

- **Reset settings**. Sets all rows back to the values of the package.
- **Information** - further page. State and version, nothing to set

## Settings on the phone that matter

These are not in the radio. They are in the Settings app on the CarPlay screen (or on the phone under Settings > General > CarPlay > your car).

- **Appearance.** "Automatic": menus and maps follow the lights of the car, on the radio and in the cluster. "Dark": menus dark; the maps should follow the lights. Known fault up to 0.5.2: with "Dark" the cluster map stays dark while the radio's map follows the lights (corrections on `main`, not yet seen in a car). With "Always show dark maps" switched on every map is dark, as that switch says.
- **Display scaling of the radio's screen** (row "Scaling (%)" on the page "Advanced"): works only with iOS 26 or later.
- **Which map app sends turn data.** Apple Maps and Google Maps hand turn data to the car, so arrow, distance and street appear in the cluster. Waze hands none in every log we have; then the directions stay in the map.

## What the package decides by itself

- **Day and night of the cluster map** follow the car: its day/night value and, from 0.5.3.15 on, the low beam. No clock, no date and no place are used. There is no menu row for it.
- **12.3 inch or 10.25 inch cluster:** found out by itself.
- **The phone's speed limit sign** in the cluster map is not asked for; the car shows its own.
- **10.25 inch cluster (from 0.5.3.20):** with "Display position: Automatic" the displays of the phone sit in the window between the round dials, so both views of the cluster show them. "Left" and "Right" are for the full map view. Not driven in a car yet.
- **"Follow the cluster view (test)":** no cluster in our logs has named its view to the radio so far, so this row has no effect yet.

## Debug records

Only with an empty file named `mst2-eu-debug` on card 1 in the slot. Without it nothing is recorded. From 0.5.3.12 on the record holds every setting value (`mst2-eu-settings.txt`), so a wrong setting can be seen in a log. No street names, positions, phone names, VIN or song titles are recorded. See [DIAGNOSE.md](DIAGNOSE.md).

---

# Die Einstellungen, Zeile für Zeile

Stand: Arbeitsstand 0.5.3.20 auf `main`. Die Liste unten ist aus den Texten des Menüs selbst erzeugt, sie sagt also, was das Radio sagt. Der Wert in *Schrägschrift* ist der, den das Paket ausliefert. Zeilen, die nach 0.5.2 dazukamen (zum Beispiel die zwei Zoom-Zeilen), sind noch in keinem Download.

## Wo das Menü ist

Menü > App-Connect > Einstellungen > **CarPlay Einstellungen**. Die Seiten sind mit den Zeilen des Radios selbst gezeichnet. Eine Wahl wirkt sofort, es gibt kein „Speichern“. Die Sprache folgt dem Radio. „Einstellungen zurücksetzen“ auf der Seite „System“ setzt nach einer Rückfrage jede Zeile auf den ausgelieferten Wert zurück.

## Die Zeilen

### CarPlay Einstellungen


**Karte im Kombi**

- **CarPlay im Kombi anbieten** - Schalter, *an*. Aus: keine Karte, Pfeile und Texte bleiben. Das Radio verbindet CarPlay danach kurz neu.
- **Ansicht der Karte** - Mit Anweisung, Nur Karte, *Automatisch*. Auch mit der Taste OK am Lenkrad. Automatisch: nur Karte, solange das Radio seine Pfeile zeigt.
- **Ankunftszeit im Kartenbild** - Schalter, *an*. Nur in der Ansicht mit Anweisung.
- **Lage der Anweisung** - *Oben*, Links, Rechts. Nur in der Ansicht mit Anweisung. Waze zeigt sie immer oben.

**Pfeile und Texte**

- **Pfeile des Radios** - Schalter, *an*. Abbiegepfeil und Entfernung, auch ohne Karte im Kombi.
- **Text zum Pfeil** - *Anweisung*, Nächste Straße, Aktuelle Straße. Was in der Zeile neben dem Pfeil steht.
- **Abbiegepfeil** - *Standard*, Früher, Immer. Standard: 200 bis 500 m vor dem Manöver, je nach Tempo. Früher: doppelt so weit. Immer: stets das nächste Manöver.
- **Pfeil geradeaus** - *Immer*, Ab 5 km, Ab 3 km, Ab 1 km, Nie. Solange das nächste Manöver weit weg ist: immer, erst ab dieser Entfernung oder nie.

**Tasten am Lenkrad**

- **OK-Taste: Ansicht** - *Halten*, Zweimal drücken, Aus. Wechselt zwischen Karte mit Anweisung und nur Karte.
- **Zoom am Lenkrad** - *Normal*, Umgekehrt, Aus. Der Karten-Zoom am Lenkrad zoomt die iPhone-Karte. Umgekehrt: andere Richtung. Geht mit Apple Karten und Google Maps, nicht mit Waze.
- **Kombi-Karte vergrößern**. Ein Druck zoomt die iPhone-Karte im Kombi um einen Schritt. Für Lenkräder ohne Zoom-Taste. Geht mit Apple Karten und Google Maps, nicht mit Waze.
- **Kombi-Karte verkleinern**. Ein Druck zoomt die iPhone-Karte im Kombi um einen Schritt. Für Lenkräder ohne Zoom-Taste. Geht mit Apple Karten und Google Maps, nicht mit Waze.

**Weiteres**

- **Erweitert** - Unterseite
- **System** - Unterseite

### Erweitert


**Anzeigebereich**

- **Kartenausschnitt** - *Normal*, Auto mittig, Mehr Karte, Mittig, mehr, Mehr Karte +, Mittig, mehr +. Das Radio verbindet CarPlay danach kurz neu.
- **Oberer Kartenrand** - *Automatisch*, 0, 20, 40, 60, 80, 100, 120, 140, 160. Das iPhone setzt Schild und Anzeigen unter diese Bildzeile. Danach verbindet das Radio CarPlay kurz neu.
- **Unterer Kartenrand** - *Automatisch*, 0, 20, 40, 60, 80, 100, 120, 140, 160. Das iPhone lässt unten so viele Bildzeilen frei. Danach verbindet das Radio CarPlay kurz neu.
- **Lage der Anzeigen** - *Automatisch*, Links, Mitte, Rechts. Wo das iPhone Abbiegekarte, Ankunftszeit und Schild hinsetzt. Danach verbindet das Radio CarPlay kurz neu.
- **Kombi-Ansicht folgen (Test)** - Schalter, *an*. 12,3 Zoll: Bei kleinen Rundinstrumenten rücken die Anzeigen des iPhone nach außen. Danach verbindet das Radio CarPlay kurz neu.

**Bild und Tempo**

- **Bild direkt, ohne Umrechnung** - Schalter, *aus*. Entlastet das Radio am meisten. Reißt das Bild zu oft ab, geht es selbst zurück.
- **Bilder je Sekunde** - 10, *12*, 15, 20. Weniger entlastet das Radio. Danach verbindet es CarPlay kurz neu.

**Radio-Bildschirm (iOS 26+)**

- **Skalierung (%)** - *100*, 110, 115, 120, 125. Nur ab iOS 26: Mehr passt auf den Bildschirm des Radios. Danach verbindet das Radio CarPlay kurz neu.

**Pfeile und Texte**

- **Lange Texte** - *Im Wechsel*, Eine Zeile. Im Wechsel: der Text in Teilen, jeder 3 Sekunden.

### System

- **Einstellungen zurücksetzen**. Setzt alle Zeilen auf die Werte des Pakets zurück.
- **Information** - Unterseite. Zustand und Version, nichts zum Einstellen

## Einstellungen am Telefon, die wichtig sind

Sie stehen nicht im Radio, sondern in der Einstellungen-App auf dem CarPlay-Bildschirm (oder am Telefon unter Einstellungen > Allgemein > CarPlay > Ihr Auto).

- **Darstellung.** „Automatisch“: Menüs und Karten folgen dem Licht des Autos, im Radio und im Kombi. „Dunkel“: Menüs dunkel; die Karten sollten dem Licht folgen. Bekannter Fehler bis 0.5.2: Bei „Dunkel“ bleibt die Kombi-Karte dunkel, während die Karte im Radio dem Licht folgt (Korrekturen auf `main`, noch in keinem Auto gesehen). Mit eingeschaltetem „Immer dunkle Karten anzeigen“ ist jede Karte dunkel, wie der Schalter es sagt.
- **Anzeige-Skalierung des Radio-Bildschirms** (Zeile „Skalierung (%)“ auf der Seite „Erweitert“): geht nur mit iOS 26 oder neuer.
- **Welche Karten-App Abbiegedaten schickt.** Apple Karten und Google Maps geben Abbiegedaten ans Auto, dann erscheinen Pfeil, Entfernung und Straße im Kombi. Waze gibt in allen Protokollen, die wir haben, keine; dann bleiben die Anweisungen in der Karte.

## Was das Paket selbst entscheidet

- **Tag und Nacht der Kombi-Karte** folgen dem Auto: seinem Tag/Nacht-Wert und ab 0.5.3.15 dem Abblendlicht. Keine Uhr, kein Datum und kein Ort werden benutzt. Eine Menüzeile gibt es dafür nicht.
- **12,3 Zoll oder 10,25 Zoll:** wird selbst erkannt.
- **Das Tempolimit-Schild des Telefons** in der Kombi-Karte wird nicht angefordert; das Auto zeigt sein eigenes.
- **10,25-Zoll-Kombi (ab 0.5.3.20):** Bei „Lage der Anzeigen: Automatisch“ sitzen die Anzeigen des Telefons im Fenster zwischen den Rundinstrumenten, so zeigen beide Ansichten des Kombis sie. „Links“ und „Rechts“ sind für die Vollbild-Karte. Noch in keinem Auto gefahren.
- **„Kombi-Ansicht folgen (Test)“:** Bisher hat in unseren Protokollen kein Kombi dem Radio seine Ansicht genannt, diese Zeile wirkt deshalb noch nicht.

## Debug-Aufzeichnungen

Nur mit einer leeren Datei namens `mst2-eu-debug` auf Karte 1 im Schacht. Ohne sie wird nichts aufgezeichnet. Ab 0.5.3.12 enthält die Aufzeichnung jeden Einstellungswert (`mst2-eu-settings.txt`), damit eine falsche Einstellung im Protokoll zu sehen ist. Straßennamen, Positionen, Telefonnamen, FIN und Liedtitel werden nicht aufgezeichnet. Siehe [DIAGNOSE.md](DIAGNOSE.md).
