# Where every statement of the phone appears / Wo jede Angabe des Telefons erscheint

[Deutsch weiter unten](#deutsch)

The rule: **a statement of the phone is either in the cluster or in the map – never nowhere.** The picture itself is far along; this page is the work list for the information: arrows, distances, streets, times. It is checked by a test (`hmi/test/mst2/eu/cluster/AutoViewCheck.java`, "situations"): every row below is one row of that test, checked twice – the rule of the map view "Automatic", and what the real plan writes for the cluster. The two must agree.

Nothing on this page is confirmed in a car unless it says so.

## The situations (map view "Automatic")

| Situation | Statement is in | What the cluster gets |
|---|---|---|
| No route | map (nothing to say) | nothing |
| Route is calculated, the phone locates, on the way to the route | map, with the phone's cards | nothing |
| Route set, maneuver type not known yet or unknown to the radio | map, with the phone's cards (since 0.5.3.7) | street, remaining time and distance, no symbol |
| Route set, turn near | cluster | arrow, distance with bar, street, remaining time and distance |
| Route set, turn far | cluster | "follow the road", distance, street, remaining time and distance |
| Route set, turn far, "Straight-ahead arrow: never / from 5, 3, 1 km" and the turn is beyond that | map, with the phone's cards (since 0.5.3.8) | street, remaining time and distance, no symbol by the driver's choice |
| Route set, at the start point (under 10 m, Apple Maps) | cluster | arrow of the first turn, no distance yet, street |
| Roundabout, exit, fork, U-turn | cluster | its symbol, distance, street |
| Arrived | cluster | destination flag |
| Rerouting, a turn was drawn before | cluster | the last values are held |
| Rerouting or route ended, nothing drawn before | map, with the phone's cards (since 0.5.3.7) | nothing |
| Arrows switched off in the menu | map, with the phone's cards | nothing |
| A map app that sends no turn data | map, with the phone's cards | nothing |
| The radio's own navigation guides | the radio's own values | ours are withheld |

The change back to the phone's cards waits ten seconds, so that a short gap does not flip the picture.

## Open work, one step each

1. **Done (0.5.3.7):** the automatic view asks whether the radio has a symbol to draw, not only whether turn data arrive.
2. **Done (0.5.3.8):** with "Straight-ahead arrow: never / from 5, 3, 1 km" the phone's card is in the map while the turn is far.
3. Compare our distance with the display value the phone sends along (value and unit).
4. The start of a route: no distance under 10 m; check with a log from a drive whether the first distance comes in time.
5. Lane symbols: sent to the radio, not seen in any cluster yet.
6. A photo or log from a drive with 0.5.2 or newer, a few hundred metres before a turn.

Help is welcome: reports with photos and the log folder in the issues, improvements as pull requests.

---

<a id="deutsch"></a>
# Deutsch

Die Regel: **Eine Angabe des Telefons steht entweder im Kombi oder in der Karte – nie nirgends.** Das Bild selbst ist weit; diese Seite ist die Arbeitsliste für die Angaben: Pfeile, Entfernungen, Straßen, Zeiten. Ein Test prüft sie (`hmi/test/mst2/eu/cluster/AutoViewCheck.java`, „situations“): Jede Zeile unten ist eine Zeile dieses Tests, zweimal geprüft – die Regel der Kartenansicht „Automatisch“ und das, was der echte Plan fürs Kombi schreibt. Beide müssen übereinstimmen.

Nichts auf dieser Seite ist in einem Auto bestätigt, wenn es nicht dabei steht.

## Die Situationen (Kartenansicht „Automatisch“)

| Situation | Angabe steht in | Was das Kombi bekommt |
|---|---|---|
| Keine Route | Karte (nichts zu sagen) | nichts |
| Route wird berechnet, Telefon ortet, auf dem Weg zur Route | Karte, mit den Anweisungen des Telefons | nichts |
| Route aktiv, Manöverart noch nicht bekannt oder dem Radio unbekannt | Karte, mit den Anweisungen des Telefons (seit 0.5.3.7) | Straße, Restzeit und Restweg, kein Symbol |
| Route aktiv, Abbiegung nah | Kombi | Pfeil, Entfernung mit Balken, Straße, Restzeit und Restweg |
| Route aktiv, Abbiegung weit | Kombi | „der Straße folgen“, Entfernung, Straße, Restzeit und Restweg |
| Route aktiv, Abbiegung weit, „Pfeil geradeaus: Nie / ab 5, 3, 1 km“ und die Abbiegung liegt weiter weg | Karte, mit den Anweisungen des Telefons (seit 0.5.3.8) | Straße, Restzeit und Restweg, auf Wunsch des Fahrers kein Symbol |
| Route aktiv, am Startpunkt (unter 10 m, Apple Karten) | Kombi | Pfeil der ersten Abbiegung, noch keine Entfernung, Straße |
| Kreisverkehr, Ausfahrt, Gabelung, Wenden | Kombi | das Symbol dazu, Entfernung, Straße |
| Angekommen | Kombi | Zielflagge |
| Neuberechnung, davor war eine Abbiegung gezeichnet | Kombi | die letzten Werte bleiben stehen |
| Neuberechnung oder Route beendet, davor nichts gezeichnet | Karte, mit den Anweisungen des Telefons (seit 0.5.3.7) | nichts |
| Pfeile im Menü ausgeschaltet | Karte, mit den Anweisungen des Telefons | nichts |
| Eine Karten-App, die keine Abbiegedaten schickt | Karte, mit den Anweisungen des Telefons | nichts |
| Die Navigation des Radios führt selbst | die eigenen Werte des Radios | unsere werden zurückgehalten |

Der Wechsel zurück zu den Anweisungen des Telefons wartet zehn Sekunden, damit eine kurze Lücke das Bild nicht umschaltet.

## Offene Arbeit, je ein Schritt

1. **Erledigt (0.5.3.7):** Die Automatik fragt, ob das Radio ein Symbol zu zeichnen hat, nicht nur, ob Abbiegedaten ankommen.
2. **Erledigt (0.5.3.8):** Bei „Pfeil geradeaus: Nie / ab 5, 3, 1 km“ steht die Anweisung des Telefons in der Karte, solange die Abbiegung weit ist.
3. Unsere Entfernung mit dem Anzeigewert vergleichen, den das Telefon mitschickt (Wert und Einheit).
4. Der Start einer Route: keine Entfernung unter 10 m; mit einem Protokoll aus einer Fahrt prüfen, ob die erste Entfernung rechtzeitig kommt.
5. Spursymbole: werden ans Radio geschickt, bisher in keinem Kombi gesehen.
6. Ein Foto oder Protokoll aus einer Fahrt mit 0.5.2 oder neuer, einige hundert Meter vor einer Abbiegung.

Hilfe ist willkommen: Berichte mit Fotos und dem Protokollordner in den Issues, Verbesserungen als Pull Request.
