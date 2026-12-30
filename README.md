# MST2 CarPlay Maps – CarPlay-Navigation im Kombi für Delphi-MST2 (nur EU: `MST2_EU_VW_P0879D`)

**Deutsch zuerst – die englische Fassung steht darunter: [English version below](#english).**

> [!IMPORTANT]
> **Nur für das Gerät `MST2_EU_VW_P0879D` (EU, MU 0879, Variante `STD2Nav_EU_VW`).**
> Dieses Repository ist **ausschließlich für diesen Software-Stand** bestimmt. Es ist **nicht für Nordamerika (US/NAR)** und nicht für
> andere Geräte oder andere Züge gedacht – auch nicht für andere EU-Züge. Der Installer lehnt jedes abweichende Gerät ab.
> **Für US-Geräte bitte das Original-Repository verwenden:** <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>
>
> **Beide Kombis in einem Paket (ab beta.36):** das **AID 1** (12,3 Zoll) und das **AID 2 / „Digital Cockpit Pro"** (10,25 Zoll). Die Erweiterung erkennt das Kombi selbst, an der Puffergröße des Werks-Encoders im Radio (576.000 Byte = AID 1, 577.536 Byte = AID 2), und wählt danach das Kartenfenster. Bei jeder anderen Größe schreibt sie nichts, die Werkskarte bleibt. **Nicht getestet:** das Zwischenmodell **3G0 920 790 E** (ab 2020) und jedes andere Kombi.
>
> **Radio:** **3Q0 035 864 C** (Delphi-MST2 mit Navigation, „STD2 Nav"), Softwarestand `MST2_EU_VW_P0879D`, MU 0879. Der Installer erkennt das Gerät nur an den Dateien der Firmware, nicht an Teilenummern. Welche Radios und Kombis bisher mit Bild gefahren sind, steht im Abschnitt „Kombi (Active Info Display)".

> [!CAUTION]
> **Unfertige Beta – derzeit nur für Tests auf dem Tisch geeignet.** (Neuester Stand und erster Fahrzeugerfolg: Abschnitt „Wo wir stehen".) Fünf frühere Fahrzeugtests: Beta 4 und Beta 6 (zwei verschiedene Fahrzeuge) sowie beta.15, beta.16 und beta.17 (Fernprüfer). Installation und Deinstallation liefen jedes Mal sauber. **Mit Beta 4 und 6** ging das Radio kurz nach dem Anschluss eines iPhones (bei Beta 6 nach etwa 1,5 Minuten) aus bzw. startete neu und zeigte danach den blauen „EMERGENCY UPDATE"-Bildschirm (nach einem Neustart war das Radio jeweils wieder normal). **Mit beta.15 bis beta.17** blieb das Radio auch mit iPhone stabil (die Ursache der früheren Ausfälle ist nicht belegt). **CarPlay und die Karte im Kombi haben bisher nicht funktioniert:** in beta.15 und beta.16 wurde der CarPlay-Haken nicht eingebaut, in beta.17 saß er zum ersten Mal, danach brach die CarPlay-Verbindung ab (Ursache nicht belegt, die Zähler jenes Laufs gingen verloren). Beta.18 schaltet die Haken in Stufen zu („Werks-CarPlay zuerst") und hält die Beweise dauerhaft fest; es ist **nur am Rechner geprüft** und in keinem Radio gelaufen (siehe [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)). Das Projekt verändert Startdateien des Infotainment-Geräts und kann eine
> Boot-Schleife auslösen. Nur mit stabiler Stromversorgung, funktionierendem Root-Zugang (serielle Konsole oder Telnet),
> geprüften Sicherungen und einem Wiederherstellungsweg ausprobieren. Nutzung auf eigene Gefahr, nur für den privaten Gebrauch.
> **Wenn etwas schiefgeht, brauchen wir unbedingt die Protokolle (Logs)!** Bitte nichts löschen und nichts aufräumen: den kompletten
> Protokollordner der SD-Karte (`sd_lauf…_<Kennung>`) bzw. die Ausgabe des Installers sichern und mit einer kurzen Beschreibung melden
> (ohne Namen gekoppelter Geräte, ohne Fahrgestell- und Seriennummern). Ohne Logs können wir den Fehler nicht finden.
> **Freiwillige Tester mit genau diesem Gerät sind willkommen:** siehe [`docs/TESTEN.md`](docs/TESTEN.md).

## Wo wir stehen (Stand 2026-12-30, beta.38)

**Kurz:** Die CarPlay-Karte läuft inzwischen in drei Autos im Kombi. Bei uns mit beta.28 (wackelig), in einem Polo mit 10,25-Zoll-Kombi (Fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid), 13 Fahrten) und in einem Passat mit 12,3-Zoll-Kombi `3G0 920 795 B` (Bericht in [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7)). **beta.35 fasst das zu einer Fassung zusammen:** der Quelltext des Forks mit dem Fenster des 12,3-Zoll-Kombis (800×480), ein fester Weg über den Werks-Encoder, keine Testfolge mehr. Das Paket beta.35 selbst ist am Rechner gebaut und geprüft und in keinem Auto gelaufen; im Auto des Projekteigners (`5NA 920 791 B`) steht der Test noch aus. Die Werks-Pfeile fehlten bisher, weil das Paket ohne den Startpfad `kette` gebaut war (Einzelheiten in [`CHANGELOG.md`](CHANGELOG.md)); das ist jetzt der Standard. Das 10,25-Zoll-Kombi bedient diese Fassung nicht.

**Danke** an [@orzech1994](https://github.com/orzech1994), [@Hates1209](https://github.com/Hates1209), [@costyn33l](https://github.com/costyn33l) und [tetesh](https://github.com/tetesh/mst2-delphi-mod). Ohne ihre Fahrten, Berichte und ihren Quelltext stünde das Projekt nicht hier. Wer testet oder etwas findet: bitte als Issue melden, jede Rückmeldung hilft allen.

| Teil | Seit | Wie es arbeitet | Im Fahrzeug |
|---|---|---|---|
| Telefonbild im Kombi über den Werks-Encoder | beta.28 | Decoder im `NavigationServer`, Bild in den Eingabepuffer des Werks-Encoders | **ja, einmal**, wackelig (etwa 10 Bilder/s gemessen, einmal Aufhängen, ein Neustart) |
| Bildgröße 800×480 für das Telefon | beta.29 | dem Telefon wird die Größe des Kombi-Fensters angeboten | nein |
| Werks-Pfeile (Symbol, Distanz, Straße) | beta.29 eingeschaltet | Anweisungen des Telefons an die Anzeige der Werksnavigation, [`docs/PFEILE.md`](docs/PFEILE.md) | nein |
| Titel, Interpret, Album statt „Apple CarPlay“ | beta.30 | `/pps/iap2/nowplaying` gelesen; der Status der Werksfunktion wird auf dem Weg zum Kombi ersetzt, keine Werksklasse wird ausgetauscht (`hmi/src/mst2/eu/cluster/TrackText.java`) | nein |
| Einstellmenü im Radio, Kachel „CarPlay AID“ | beta.31 | zusätzliche Kachel im Hauptmenü; speichert nur im Arbeitsspeicher und in `/persistence/mst2-eu-menu.conf` ([`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/)) | nein |
| Titelbild im Kombi (Versuch) | beta.31 | solange CarPlay spielt, wird die Quelle dem Kombi als USB gemeldet; der Werks-Anwendungsfall für Titelbilder bekommt die Bilddatei des CarPlay-Programms (`CoverBridge.java`) | nein, Ausgang offen |

**Beide Kombis in einem Paket (ab beta.36):** Die Erweiterung erkennt selbst, ob das Auto das 12,3-Zoll-Kombi (AID 1) oder das 10,25-Zoll-Kombi (AID 2) hat, und wählt das passende Kartenfenster. Nur am Rechner geprüft.

**Erster Bericht aus einem Auto zu beta.38 (2026-12-30):** In einem Passat B8 GTE (Radio `3Q0 035 864 C`, P0879D, 12,3-Zoll-Kombi `3G0 920 795 B`) laufen mit beta.38 und dem Startpfad `kette` die Karte von Apple Karten **und zum ersten Mal die Werks-Pfeile, die Restentfernung und die Ankunftszeit** im Kombi. Das Paket hat der Tester selbst aus diesem Quelltext gebaut. Bericht von @Hates1209 in [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8215551635); Protokolle, Fotos und der Dauertest folgen noch, bis dahin ist das eine Meldung und keine Messung von uns. Sein vorheriger Eigenbau (beta.34 mit Teilen des Forks) hatte nach mehreren unbestätigten Starts den Boot-Schutz ausgelöst; die Deinstallation lief danach sauber.

**beta.37 und beta.38 (2026-12-28):** Ohne eigene Wahl bekommt das 12,3-Zoll-Kombi 20 Bilder/s, das 10,25-Zoll-Kombi 12 über den Werks-Encoder und 15 mit „Bild direkt". Das Menü schreibt nur noch die Ansicht, nie eine Bildgröße; die kommt immer aus dem erkannten Kombi. Der direkte Weg wird nur genutzt, wenn der Strom des Telefons genau die Größe des Kombi-Fensters hat, sonst übernimmt für diese Verbindung der Decoder. Nur am Rechner geprüft.

**Die zwei Bildwege im Vergleich (Messwerte aus den Fahrten in [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), alle mit dem 10,25-Zoll-Kombi im Polo, wenn nicht anders gesagt):**

| Weg | Fahrt | Neue Bilder/s im Kombi | Beobachtet |
|---|---|---|---|
| Werks-Encoder (Standard) | C, 666 s | 11,2 | kein Absturz, kein Decoderfehler; längste Lücke 2,8 s |
| Werks-Encoder | D1, 1450 s | 9,8 | längste Lücke 0,4 s |
| Werks-Encoder | D3, 309 s | 10,1 | längste Lücke 0,37 s |
| Werks-Encoder | 12,3 Zoll, beta.28 (alter Decoder) | etwa 6 | einmal aufgehängt, ein Neustart |
| Bild direkt (Menüschalter) | F, 607 s | 15,3 in den letzten 10 s; 13,5 über die ganze Datei (mit der Zeit vor dem Anstecken) | keine Lücken, keine harten Abbrüche |
| Bild direkt | G, 425 s, im Stand, mehrere Neuverbindungen | 14,6 in den letzten 10 s | kein normaler Fahrtest (Farbtest) |

Der Werks-Encoder wird im Radio nur etwa 12,6-mal pro Sekunde aufgerufen (Fahrt F), mehr Bilder kann dieser Weg also nicht weitergeben. Der direkte Weg ist schneller und entlastet das Radio, ist aber auf dem 12,3-Zoll-Kombi nicht belegt. Darum bleibt der Werks-Encoder der Standard und „Bild direkt" ein Schalter im Menü (Seite „Bild und Tempo"). Bildfehler lassen sich aus den Zählern nicht messen.

**Protokolle nur auf Wunsch (ab beta.35):** Debug-Daten schreibt die Erweiterung nur, wenn auf der SD-Karte eine Datei `mst2-eu-debug` liegt; ohne sie schreibt sie keine. Die Teststufen des Bild-Decoders sind entfernt, es gibt eine feste Einstellung.

Alle neuen Teile sind einzeln abschaltbar ([`docs/SCHALTER.md`](docs/SCHALTER.md)). Was wir aus dem Projekt [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod) gelernt haben: sein eigener Sender sitzt mit festen Programmadressen in einer anderen Fassung des Programms `Most` und lässt sich auf dieses Radio nicht übertragen; unser Videoteil schreibt bereits in dieselbe Leitung. Übernommen ist nur der Menü-Quelltext, getrennt und unter seiner eigenen Lizenz.

## Ausblick: CarPlay ohne Kabel (WLAN)

CarPlay ohne Kabel für dieses Radio wollen wir angehen, sobald Kartenbild und Pfeile über das Kabel im Auto stabil laufen. Bis dahin wird dafür nichts gebaut, aber gründlich geplant. Der Stand der Planung steht in [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md): was es auf GitHub für andere Radios gibt, was die Firmware P0879D dafür schon mitbringt (WLAN-Hotspot, WLAN-Menü, die Meldungen für CarPlay ohne Kabel im iPhone-Treiber), was fehlt (vor allem die Anmeldung des iPhones über Bluetooth) und die Stufen, in denen wir vorgehen. Wer das ALPS-Funkmodul dieses Radios kennt oder den Hotspot gemessen hat, hilft uns mit einem Issue.

## Stand nach der ersten Fahrt (2026-12-16, beta.28)

**Erster Erfolg im Fahrzeug:** Mit beta.28 erscheint zum ersten Mal ein **Telefonbild im Kombi** dieses Radios (Waze mit Abbiegepfeil, Entfernung und Ankunftszeit; Fotos und Protokolle des Projekteigners). Es ist aber noch **wackelig**: zwischendurch „Kartendarstellung wird gestartet…", einmal ein Aufhängen, einmal ein Neustart des Radios. Die Beta bleibt unfertig.

**Was wir seit beta.18 erfahren haben** (Einzelheiten: [`CHANGELOG.md`](CHANGELOG.md), [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)):
- **Der Werksweg ist der Träger.** Das Kombi verlangt einen Strom im Werksformat (H.264 Baseline, 800×480, MPEG-TS in MOST-Blöcken); das Telefon liefert 1010×376 mit anderem Profil. Der Strom des Telefons unverändert durchzureichen (bis beta.26) brachte kein Bild.
- **Neuer Weg ab beta.28:** Das Telefonbild wird im `NavigationServer` mit einem H.264-Decoder auf der CPU entpackt und **in den Eingabepuffer des Werks-Encoders geschrieben**. Encoder, Takt und Transportstrom bleiben die des Werks; ohne frisches Bild bleibt die Werkskarte unverändert (Rückfall). Der Eingabepuffer ist gemessen: 576 000 Byte, Zeilenlänge 800 (NV12, 800×480).
- **Wechseltest nach Anschlüssen** (zum Vergleichen der Wege): 1. Anschluss des Telefons = Werks-Encoder, 2. = bisheriger Träger-Weg, ab dem 3. = Werks-Encoder. In der ersten Fahrt wurde nur ein Anschluss gezählt; der Vergleich steht noch aus.
- **Bekannte Fehler und offene Punkte:**
  - beta.28 setzte das Bild mit Balken oben und unten ein; das Kombi-Fenster zeigt aber die ganzen 800×480. **Im Quelltext behoben** (mittiger Zuschnitt), noch nicht gebaut und nicht im Fahrzeug.
  - Der Ausgabestrom ist mit etwa 0,7 bis 1,2 Mbit/s (früher hier falsch mit 7 bis 12 angegeben) und rund 10 Bildern/s kleiner als der des Werks (etwa 3 Mbit/s); ob das das Aufhängen erklärt, ist nicht belegt.
  - Bei veralteten Bildern (älter als 2 s) blitzt kurz die Werkskarte auf.
  - **Die nativen Werks-Pfeile kommen noch nicht an:** der Pfeil im Bild ist Teil des Telefonbildes. Die Anweisungen des Telefons werden nicht an die Werksanzeige weitergegeben.
- **Als Nächstes (beta.29, geplant):** Zuschnitt bauen, Frist für alte Bilder verlängern, Strom begrenzen, Zähler pro Sekunde; danach den Wechseltest wiederholen und die nativen Pfeile angehen.
- **Hinweis zum Decoder:** Er ist FFmpeg (nur H.264, LGPL-2.1+) und **nicht im Repository**; `native/delphi-qnx/feed/README.md` beschreibt den Bau. Vor jeder Weitergabe gebauter Karten sind die LGPL-Pflichten (Quell-/Objektbereitstellung) zu erfüllen.

## Worum geht es

CarPlay-Routenführung (Pfeile, Straße, Distanz, Ankunftszeit, Spuren) und eine zweite Kartenansicht als Video für das
Digital-Cockpit (Active Info Display / Virtual Cockpit) an **Delphi-MST2**-Navigationsgeräten **des EU-Marktes**.

Dieses Repository ist eine **Weiterentwicklung (Fork)** des Originals für Nordamerika
[`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) (MIT-Lizenz), das seinerseits auf
[`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) (MIT-Lizenz) aufbaut.
Teile des Dekoders der Zielführung kamen außerdem über die Portierung [`KleinDevEur/mst2-eu-carplay-maps`](https://github.com/KleinDevEur/mst2-eu-carplay-maps)
(MIT-Lizenz, dieselbe Lizenzzeile) in dieses Projekt; aus einem weiteren MIT-Projekt (`ouyangno54/682-CarPlayKombi`) stammen **Tatsachen, kein Quelltext**.
Die Herkunftslinie ist also: `cartellone99` → `tehfalcon-vw` / `KleinDevEur` → dieses Projekt. Was davon unverändert, was umgeschrieben und was neu ist, steht in
[`NOTICE`](NOTICE) und [`docs/QUELLEN.md`](docs/QUELLEN.md); Lizenztext: [`LICENSE`](LICENSE).
**Alle Unterschiede zum Original** – was neu ist, was entfernt wurde, was gleich blieb – stehen in
[`docs/AENDERUNGEN.md`](docs/AENDERUNGEN.md); der Abgleich aller Daten mit den Firmwaredateien in
[`docs/FIRMWARE-ABGLEICH.md`](docs/FIRMWARE-ABGLEICH.md).
Weiteres: Änderungsverlauf je Beta in [`CHANGELOG.md`](CHANGELOG.md), die Prüfsummen der Systemverwaltung (warum Länge und CRC32 von
`runHMI.sh` und `procman_core.cfg` gleich bleiben müssen) in [`docs/INTEGRITAET.md`](docs/INTEGRITAET.md), der Mitschnitt des Werksstroms (ab beta.13,
nur lesend, keine Bilddaten) in [`docs/MITSCHNITT.md`](docs/MITSCHNITT.md), der Schutz vor Boot-Schleifen (ab beta.14) und die Stufen der CarPlay-Haken (ab beta.18) in [`docs/SCHUTZ.md`](docs/SCHUTZ.md), die Diagnose mit Zählern und `tools/diagnose.cjs` (ab beta.15) in [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md), das Videoprofil mit Einstellungsdatei in [`docs/VIDEOPROFIL.md`](docs/VIDEOPROFIL.md), Bildfehler, Bildrate und was dagegen getan wurde in [`docs/BILDQUALITAET.md`](docs/BILDQUALITAET.md), verwandte Projekte und Lizenzen in [`docs/QUELLEN.md`](docs/QUELLEN.md), alle Schalter, Optionsdateien und Zustandsdateien (ab beta.25) in [`docs/SCHALTER.md`](docs/SCHALTER.md).

## Unterstütztes Gerät

Es gibt **genau ein** Ziel. Der Installer akzeptiert nur ein Gerät, dessen Dateien exakt zur Zielbeschreibung
[`targets/MST2_EU_VW_P0879D.json`](targets) passen; bei der kleinsten Abweichung tut er nichts.

| Zug (Train) | MU | Variante | Kombi | Kartenfenster (Video) | Stand |
|---|---|---|---|---|---|
| `MST2_EU_VW_P0879D` | 0879 | `STD2Nav_EU_VW` | **AID 1** (12,3″) und **AID 2** (10,25″), selbst erkannt | 800×480 bzw. 1010×376 | Bild im Kombi in drei Autos gefahren (siehe unten); beta.36 selbst nur am Rechner geprüft |

Nicht geeignet: alle anderen Züge (auch andere EU-Züge, zum Beispiel P0867D, P0890D, P0891D), US-/NAR-Geräte, Geräte für China, Geräte ohne Navigation, TechniSat/Preh-Geräte (Zug endet auf `T`). Nicht getestet: das Zwischenmodell 3G0 920 790 E (ab 2020).

| Bauteil | Teilenummer | Hinweis |
|---|---|---|
| Radio (Delphi-MST2, Navigation) | **3Q0 035 864 C** | Softwarestand `MST2_EU_VW_P0879D` (MU 0879); andere Index-Buchstaben sind nicht geprüft |

## Kombi (Active Info Display)

| Kombi | Teilenummer (gemeldet) | Fahrzeug | Kartenfenster | Stand |
|---|---|---|---|---|
| AID 1, 12,3 Zoll | `5NA 920 791 B` (HW 409, SW 3197) | Fahrzeug des Projekteigners | 800×480 | Bild im Kombi mit beta.28 gefahren (wackelig); beta.36 dort noch nicht gelaufen |
| AID 1, 12,3 Zoll | `3G0 920 795 B` (HW 404, SW 2153) | Passat B8 GTE 2017 | 800×480 | Karte, Route, Titel und Titelbild im Auto gemeldet ([Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), Stand des Forks mit 800×480) |
| AID 2, 10,25 Zoll | `2G0 920 790 B` | Polo GTI 2019 | 1010×376 | 13 Fahrten mit dem Fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid); in diesem Paket ab beta.36 enthalten, **so noch in keinem Auto gelaufen** |

**So wird das Kombi erkannt:** Der Werks-Encoder des Radios ist auf das Kombi eingestellt, für das das Auto codiert ist. Sein Eingabepuffer hat beim 12,3-Zoll-Kombi 576.000 Byte (800×480, Zeilen zu 800 Byte) und beim 10,25-Zoll-Kombi 577.536 Byte (376 Zeilen zu 1024 Byte, davon 1010 sichtbar). Beide Zahlen sind in Autos gemessen. Die Erweiterung merkt sich das Ergebnis (`/persistence/mst2-eu-aid`) und bietet dem Telefon ab der nächsten Verbindung die passende Bildgröße an. Bis zur ersten Erkennung nach einer Neuinstallation gilt das 12,3-Zoll-Fenster; ein Bild in der falschen Größe wird nie gezeigt. Einzelheiten: [`docs/SCHALTER.md`](docs/SCHALTER.md).

Andere Teilenummern als die in der Tabelle sind nicht gemeldet. Wer ein anderes Kombi an diesem Radio hat: bitte die Zähler `feed_buffer_bytes` und `feed_window_kind` melden (Debug-Datei auf der Karte nötig).

## Was geprüft ist – und was nicht

Geprüft (ohne Fahrzeug):
- Protokoll-, Video- und Konfigurationsbausteine bestehen die Host-Tests (`npm test`, `ctest`).
- Die nativen ARM-Bibliotheken werden gebaut und per `readelf` auf Form und Importe geprüft.
- **Alle Daten wurden gegen die Firmwaredateien abgeglichen:** 14 Pflichtdateien (offizielle Prüfung über `EXTBIN_APPS.bin`)
  und 18 feste Adressen und Funktionsanfänge der Hooks (siehe [`docs/FIRMWARE-ABGLEICH.md`](docs/FIRMWARE-ABGLEICH.md)).
- Das HMI-Bündel lässt sich gegen das HMI des Zielgeräts übersetzen (alle aufgerufenen Stock-Methoden sind vorhanden).
- Der **Installer** wurde im Container auf einem Nachbau des Dateibaums durchgespielt (mit `mksh` und `dash`): Prüfmodus,
  Installation mit doppelter Sicherung (Gerät und SD-Karte), Abbruch bei nicht beschreibbarer SD-Karte, Deinstallation
  (Originale byteidentisch zurück, nichts bleibt auf dem Gerät), Ablehnung abweichender Dateien, Zurückrollen bei Fehlern,
  Erhalt einer Community-Variante von `runHMI.sh` (NavIgnore).

Am Fahrzeug geprüft (Beta 4 und Beta 6, zwei Fahrzeuge): Installation mit Sicherungen auf Radio und SD-Karte und **Deinstallation** (Originale zurück, nichts bleibt auf dem Gerät). Der Absturz des NavigationServer beim Start (`signal 11, ip 0`) trat mit der Korrektur nicht mehr auf (ein Lauf). **Früherer Fehler (Beta 4 und 6):** beim Anschließen des iPhones fiel das Radio nach etwa 1,5 Minuten aus (Notfall-Update-Bildschirm); in den drei Tests mit beta.15 bis beta.17 trat das nicht auf (Ursache nicht belegt, siehe [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)). Nicht erfolgreich geprüft: CarPlay-Verbindung (in beta.17 abgebrochen), Routenführung im Kombi, Kartenvideo, Rückfall auf die Werkskarte, Zündungswechsel, Langfahrten.

## Aufbau

```text
iPhone (RGI-Nachrichten) -> iAP2-Treiber -> RGI-Dekoder -> Zustandsdatei -> HMI-Bündel -> NavBAP -> Kombi
iPhone (AirPlay-Stream 111) -> AirPlay-Hook -> H.264 -> MPEG-TS -> isoTX -> MOST -> Kombi-Karte   (bis beta.27)
iPhone (AirPlay-Stream 111) -> AirPlay-Hook -> Decoder -> Werks-Encoder (Eingabepuffer) -> Werks-Transportstrom -> MOST -> Kombi   (ab beta.28)
```

Einzelheiten stehen in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md). Geändert werden nur diese Dateien (werden vorher
gesichert): `cfg/iap2.cfg`, `hmi/HMI/runHMI.sh`, `hmi/HMI/config/bundles.properties` und `/etc/procman_core.cfg`.
Die Nutzlast liegt unter `/extbin/apps/mst2-eu-carplay-maps`.

## Voraussetzungen

1. Ein Gerät mit dem Zug **exakt** `MST2_EU_VW_P0879D` (in der Versionsanzeige prüfen) **und** ein Kombi der 1. Generation (AID 1, 12,3″, 1440×540).
2. Ein **bereits funktionierender Root-Zugang** (serielle Konsole oder Telnet). Dieses Projekt liefert weder Freischaltung noch
   Firmware noch Umgehung von Signaturen.
3. Eine FAT32-SD-Karte oder ein USB-Stick, vom Gerät lesbar und **beschreibbar** (dort wird eine zweite Sicherung abgelegt).
4. Stabile Stromversorgung bei Installation und erstem Start.
5. Eine Sicherung der Originalsoftware und ein **vorher erprobter Wiederherstellungsweg**.

## Bauen

Firmware ist **nicht** enthalten. Wer ein Paket bauen will, braucht die entpackte Original-Firmware (`apps.tmp` aus
`EXTBIN_APPS.bin`) des Zuges `MST2_EU_VW_P0879D`, die passende `STDF.bin` und ein aus `MIBHMI.jxe` umgewandeltes `MIBHMI.jar`.

Die Werkzeuge laufen in einem Linux-Container (Node 22, Clang, LLD, CMake):

```sh
docker build -t mst2d-build:local tools/docker
docker run --rm -v "$PWD":/work -w /work mst2d-build:local sh -c '
  npm test &&
  cmake -S native/rgi   -B build/rgi   && cmake --build build/rgi   && ctest --test-dir build/rgi   &&
  cmake -S native/video -B build/video && cmake --build build/video && ctest --test-dir build/video &&
  sh native/delphi-qnx/build.sh && sh native/delphi-qnx/verify.sh'
```

HMI-Bündel (JDK 8 erforderlich, Quelltext-Stufe 1.3):

```sh
sh hmi/test.sh
sh hmi/build.sh /pfad/zu/MIBHMI.jar
```

**Firmware gegen die Zielbeschreibung prüfen:**

```sh
node tools/analyze-firmware.cjs EXTBIN_APPS.bin bericht.json
node tools/verify-target.cjs bericht.json targets/MST2_EU_VW_P0879D.json
node tools/verify-static-bindings.cjs targets/MST2_EU_VW_P0879D.json /pfad/zu/apps.tmp
```

**Installierbares Paket bauen:**

```sh
node tools/build-stage.cjs targets/MST2_EU_VW_P0879D.json \
  /pfad/zu/apps.tmp /pfad/zu/STDF.bin native/delphi-qnx/build hmi/build/mst2-eu-rgi-hmi.jar /pfad/zu/leerem/ausgabeordner
```

**Probelauf des Installers ohne Fahrzeug** (im Container, auf einem Nachbau):

```sh
sh tools/rehearse-install.sh <stage-ordner> <apps.tmp> <procman_core.cfg> [<community-runHMI.sh> [<read-only-ordner>]]
```

## Installieren

1. Den Inhalt des Pakets in die Wurzel der Karte kopieren (`install.sh`, `uninstall.sh`, `stage.conf`, `payload/`, `patched/`).
2. Als root anmelden, die Verbindung für den ersten Neustart offen lassen, Karte einhängen und den Pfad prüfen (`mount`).
3. **Erst prüfen, nichts ändern:**

   ```sh
   ksh /pfad/zur/karte/install.sh --check
   ```

4. Wenn der Prüflauf besteht, iPhone trennen und installieren:

   ```sh
   ksh /pfad/zur/karte/install.sh
   ```

5. Nur bei der Meldung „Installation erfolgreich abgeschlossen" Karte entfernen und das Gerät **von Hand** neu starten.

Der Installer prüft **zuerst, ob die SD-Karte beschreibbar ist**; wenn nicht, bricht er ab, bevor am Gerät irgendetwas
geändert wird. Dann prüft er alle betroffenen Dateien (Größe und, falls `sha256sum` vorhanden ist, SHA-256).
**Jede Datei, die geändert oder überschrieben wird, wird doppelt gesichert** (und jede Kopie einzeln mit `cmp` geprüft):
auf dem Gerät in `/extbin/apps/mst2-eu-carplay-maps-backup` und zusätzlich auf der SD-Karte in `sd-backup/backup-<n>`
(neben dem Installer, mit `MANIFEST.txt`). Erst danach kopiert er die Nutzlast und prüft sie; bei einem Fehler stellt er die
Originale selbst wieder her und lässt beide Sicherungen liegen. Eine bekannte Community-Variante von `runHMI.sh` (zusätzliche
Zeile im Boot-Klassenpfad, z. B. der Dual-Navigations-Patch NavIgnore) bleibt erhalten; unser Jar wird nur an die erste
Zuweisung angehängt.
**Seit beta.12** sind `runHMI.sh` und `procman_core.cfg` beim Bau vorbereitet und haben **dieselbe Länge und denselben CRC32 wie die
Originale** (die Systemverwaltung des Radios bildet Prüfsummen über diese Dateien, siehe `docs/FAHRZEUGTESTS.md`); der Installer
kopiert sie nur und schreibt `runHMI.sh` nicht mehr auf dem Radio um.
**Seit beta.14** prüft der Installer außerdem, ob `/persistence` beschreibbar ist (dort liegt das 15 Byte große Journal des Boot-Schleifen-Schutzes) und bricht sonst vor jeder
Änderung ab (Ausnahme: Datei `schutz-optional.txt` neben dem Installer). Der erste Start nach der Installation ist ein **Probelauf**: bleibt das Radio dabei nicht mindestens 2 Minuten an,
schaltet sich das Projekt beim 3. Mal selbst ab. Einzelheiten und Grenzen: [`docs/SCHUTZ.md`](docs/SCHUTZ.md).

## Deinstallieren / Wiederherstellen

Mit eingehängter Karte und Root-Shell:

```sh
ksh /pfad/zur/karte/uninstall.sh
```

Der Deinstaller stellt die vier Originaldateien her und prüft sie, legt eine Kopie der Geräte-Sicherung auf der SD-Karte
ab (`sd-backup/vor-deinstallation-<n>`) und entfernt danach **alles von diesem Projekt vom Gerät**: die Nutzlast **und** die
Sicherung auf dem Gerät. Zum Schluss prüft er, dass nichts zurückgeblieben ist. **Die Sicherungen auf der SD-Karte bleiben
zur Analyse erhalten.** Startet das HMI nicht, aber die Root-Shell funktioniert noch, zuerst `uninstall.sh` ausführen. Ist
keine Shell mehr erreichbar, bleibt nur der vorher erprobte Wiederherstellungsweg.

## Freiwillige Tester

Wir suchen Tester mit genau diesem Gerät. Ablauf, Voraussetzungen und was berichtet werden soll: [`docs/TESTEN.md`](docs/TESTEN.md).

## Was dieses Repository nicht enthält

Keine Firmware, keine Signierschlüssel, keine Kartendaten, keine Herstellerdateien, keine Freischaltung von Telnet oder
Konsole (auch keine Dateien der Community-Freischaltungen wie Congo/Duke oder NavIgnore), keinen Code oder Text anderer Projekte außer dem Menü-Quelltext in [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/) (eigene Lizenz, siehe unten) und dem, was aus den unter MIT
stehenden Projekten der Herkunftslinie (Original und die beiden Forks, siehe [`NOTICE`](NOTICE) und [`docs/QUELLEN.md`](docs/QUELLEN.md)) stammt; aus
Projekten unter anderen Lizenzen und aus `ouyangno54/682-CarPlayKombi` höchstens Ideen und Tatsachen, kein Quelltext und kein Text. Keine Fahrzeug- oder Personendaten. Ein Prüfskript im Entwicklungsablauf verhindert, dass solche Dateien
versehentlich eingecheckt werden. Beiträge dürfen deshalb ebenfalls nichts davon enthalten.

## Lizenz und Marken

Der Quelltext steht unter der [MIT-Lizenz](LICENSE). **Ausnahme:** der Ordner [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/) steht unter **PolyForm Noncommercial 1.0.0** (Required Notice: Copyright (c) 2026 tetesh, https://github.com/tetesh); ein damit gebautes HMI-Jar darf nur nicht gewerblich genutzt und weitergegeben werden, siehe [`NOTICE`](NOTICE). Volkswagen, Audi, Apple, CarPlay und weitere Marken gehören ihren
Inhabern. Dies ist ein unabhängiges Gemeinschaftsprojekt.

---

<a id="english"></a>

# MST2 CarPlay Maps – CarPlay navigation in the instrument cluster for Delphi MST2 (EU only: `MST2_EU_VW_P0879D`)

**English version of the German text above.**

> [!IMPORTANT]
> **Only for the unit `MST2_EU_VW_P0879D` (EU, MU 0879, variant `STD2Nav_EU_VW`).**
> This repository is intended **exclusively for this software state**. It is **not for North America (US/NAR)** and not for any
> other unit or train – not even for other EU trains. The installer refuses any other unit.
> **For US units please use the original repository:** <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>
>
> **Both clusters in one package (from beta.36):** the **AID 1** (12.3 inch) and the **AID 2 / "Digital Cockpit Pro"** (10.25 inch). The mod recognises the cluster by itself, by the buffer size of the factory encoder in the radio (576,000 bytes = AID 1, 577,536 bytes = AID 2), and picks the map window from it. With any other size it writes nothing and the factory map stays. **Not tested:** the intermediate model **3G0 920 790 E** (from 2020) and any other cluster.
>
> **Radio:** **3Q0 035 864 C** (Delphi MST2 with navigation, "STD2 Nav"), software stage `MST2_EU_VW_P0879D`, MU 0879. The installer recognises the unit by the files of the firmware only, not by part numbers. Which radios and clusters have been driven with a picture so far is listed in the section "Cluster (Active Info Display)".

> [!CAUTION]
> **Unfinished beta – currently suitable for bench tests only.** Five vehicle tests: beta 4 and beta 6 (two different vehicles) and beta.15, beta.16 and beta.17 (remote tester). Installation and uninstall ran cleanly every time. **With beta 4 and 6** the radio switched off or restarted shortly after an iPhone was connected (with beta 6 after about 1.5 minutes) and then showed the blue "EMERGENCY UPDATE" screen (after a restart the radio was normal again each time). **With beta.15 to beta.17** the radio stayed stable with an iPhone as well (the cause of the earlier drop-outs is not shown). **CarPlay and the map in the cluster have not worked so far:** in beta.15 and beta.16 the CarPlay hook was not installed, in beta.17 it was in place for the first time, and after that the CarPlay connection broke off (cause not proven, the counters of that run were lost). Beta.18 switches the hooks on in levels ("factory CarPlay first") and keeps the evidence permanently; it is **checked on a computer only** and has not run in any radio (see [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)). This project modifies startup files of the infotainment unit and can cause a
> boot loop. Try it only with stable power, a working root shell (serial console or Telnet), verified backups and a recovery
> method. Use at your own risk, for private use only.
> **If anything goes wrong we absolutely need the logs!** Please do not delete or tidy up anything: save the complete log folder on the SD card
> (`sd_lauf…_<ID>`) or the installer output and report it with a short description (without names of paired devices, without VIN and
> serial numbers). Without logs we cannot find the error.
> **Volunteer testers with exactly this unit are welcome:** see [`docs/TESTEN.md`](docs/TESTEN.md).

## Where we stand (as of 2026-12-30, beta.38)

**In short:** the CarPlay map now runs in the cluster of three cars. In ours with beta.28 (shaky), in a Polo with the 10.25" cluster (fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid), 13 drives) and in a Passat with the 12.3" cluster `3G0 920 795 B` (report in [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7)). **beta.35 puts this into one version:** the source of the fork with the window of the 12.3" cluster (800×480), one fixed way through the factory encoder, no test sequence any more. The package beta.35 itself is built and checked on a computer and has not run in any car; the test in the project owner's car (`5NA 920 791 B`) is still to come. The factory arrows were missing so far because the package was built without the start path `kette` (details in [`CHANGELOG.md`](CHANGELOG.md)); that is the default now. This version does not serve the 10.25" cluster.

**Thank you** to [@orzech1994](https://github.com/orzech1994), [@Hates1209](https://github.com/Hates1209), [@costyn33l](https://github.com/costyn33l) and [tetesh](https://github.com/tetesh/mst2-delphi-mod). Without their drives, reports and source the project would not be here. If you test or find something, please open an issue: every report helps everyone.

| Part | Since | How it works | In a vehicle |
|---|---|---|---|
| Phone picture in the cluster through the factory encoder | beta.28 | decoder inside the `NavigationServer`, picture into the input buffer of the factory encoder | **yes, once**, shaky (about 10 pictures/s measured, one freeze, one restart) |
| Picture size 800×480 for the phone | beta.29 | the phone is offered the size of the cluster window | no |
| Factory arrows (symbol, distance, street) | switched on in beta.29 | the phone's instructions go to the display of the factory navigation, [`docs/PFEILE.md`](docs/PFEILE.md) | no |
| Title, artist, album instead of "Apple CarPlay" | beta.30 | `/pps/iap2/nowplaying` is read; the status of the stock function is replaced on its way to the cluster, no stock class is exchanged (`hmi/src/mst2/eu/cluster/TrackText.java`) | no |
| Settings menu in the radio, tile "CarPlay AID" | beta.31 | an extra tile in the main menu; saves only to RAM and `/persistence/mst2-eu-menu.conf` ([`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/)) | no |
| Cover art in the cluster (experiment) | beta.31 | while CarPlay plays, the source is reported to the cluster as USB; the stock use case for cover art gets the picture file of the CarPlay program (`CoverBridge.java`) | no, outcome open |

**Both clusters in one package (from beta.36):** the mod recognises by itself whether the car has the 12.3 inch cluster (AID 1) or the 10.25 inch cluster (AID 2) and picks the fitting map window. Checked on a computer only.

**First report from a car on beta.38 (2026-12-30):** in a Passat B8 GTE (radio `3Q0 035 864 C`, P0879D, 12.3 inch cluster `3G0 920 795 B`) beta.38 with the start path `kette` shows the Apple Maps map **and for the first time the factory arrows, the remaining distance and the arrival time** in the cluster. The tester built the package himself from this source. Report by @Hates1209 in [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8215551635); logs, photos and the long-run test are still to come, until then this is a report and not a measurement of ours. His earlier own build (beta.34 with parts of the fork) had tripped the boot protection after several unconfirmed starts; uninstalling worked cleanly afterwards.

**beta.37 and beta.38 (2026-12-28):** without an own choice the 12.3 inch cluster gets 20 pictures/s, the 10.25 inch cluster 12 through the factory encoder and 15 with "Picture directly". The menu writes the view only, never a picture size; that always comes from the recognised cluster. The direct way is used only when the phone's stream has exactly the size of the cluster window, otherwise the decoder takes that connection. Checked on a computer only.

**The two picture ways compared (measured in the drives of [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), all with the 10.25 inch cluster in the Polo unless said otherwise):**

| Way | Drive | New pictures/s in the cluster | Seen |
|---|---|---|---|
| Factory encoder (default) | C, 666 s | 11.2 | no crash, no decoder fault; longest gap 2.8 s |
| Factory encoder | D1, 1450 s | 9.8 | longest gap 0.4 s |
| Factory encoder | D3, 309 s | 10.1 | longest gap 0.37 s |
| Factory encoder | 12.3 inch, beta.28 (old decoder) | about 6 | hung once, one restart |
| Picture directly (menu switch) | F, 607 s | 15.3 in the last 10 s; 13.5 over the whole file (including the time before plugging in) | no gaps, no hard exits |
| Picture directly | G, 425 s, standing, several reconnections | 14.6 in the last 10 s | not a normal drive (colour test) |

The factory encoder is called only about 12.6 times a second in the radio (drive F), so this way cannot pass on more pictures. The direct way is faster and takes load off the radio, but it is not confirmed on the 12.3 inch cluster. So the factory encoder stays the default and "Picture directly" is a switch in the menu (page "Picture and speed"). Picture faults cannot be measured from the counters.

**Logs only on request (from beta.35):** the mod writes debug data only when a file `mst2-eu-debug` lies on the SD card; without it it writes none. The test stages of the picture decoder are removed, one fixed setting applies.

All new parts can be switched off one by one ([`docs/SCHALTER.md`](docs/SCHALTER.md)). What we learned from the project [`tetesh/mst2-delphi-mod`](https://github.com/tetesh/mst2-delphi-mod): its own sender sits with fixed program addresses in another build of the program `Most` and cannot be carried over to this radio; our video part already writes to the same line. Only the menu source was taken over, kept apart and under its own licence.

## Outlook: wireless CarPlay (Wi-Fi)

We want to take on wireless CarPlay for this radio as soon as the map picture and the arrows over the cable run stably in cars. Until then nothing is built for it, but it is planned thoroughly. The state of the planning is in [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md): what exists on GitHub for other radios, what the firmware P0879D already brings for it (Wi-Fi hotspot, Wi-Fi menu, the messages for wireless CarPlay in the iPhone driver), what is missing (above all the sign-in of the iPhone over Bluetooth) and the stages we will go in. If you know the ALPS radio module of this unit or have measured the hotspot, an issue helps us.

## Status after the first drive (2026-12-16, beta.28)

**First success in a vehicle:** with beta.28 a **phone picture appears in the cluster** of this radio for the first time (Waze with turn arrow, distance and arrival time; photos and logs from the project owner). It is still **shaky**, though: "map view is starting…" in between, one freeze, one radio restart. The beta remains unfinished.

**What we have learned since beta.18** (details: [`CHANGELOG.md`](CHANGELOG.md), [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)):
- **The factory path is the carrier.** The cluster wants a stream in the factory format (H.264 Baseline, 800×480, MPEG-TS in MOST blocks); the phone delivers 1010×376 with another profile. Passing the phone's stream through unchanged (up to beta.26) gave no picture.
- **New way from beta.28:** the phone picture is decoded in the `NavigationServer` with an H.264 decoder on the CPU and **written into the factory encoder's input buffer**. Encoder, timing and transport stream stay the factory's; without a fresh picture the factory map is left untouched (fallback). The input buffer is measured: 576,000 bytes, row length 800 (NV12, 800×480).
- **Switch test by connections** (to compare the ways): 1st phone connection = factory encoder, 2nd = the earlier carrier way, from the 3rd on = factory encoder. In the first drive only one connection was counted; the comparison is still to be done.
- **Known faults and open points:**
  - beta.28 put the picture in with bars above and below, but the cluster window shows the full 800×480. **Fixed in the source** (centred crop), not built yet and not in a vehicle.
  - The output stream is at about 0.7 to 1.2 Mbit/s (earlier wrongly given here as 7 to 12) and about 10 pictures/s, smaller than the factory's (about 3 Mbit/s); whether that explains the freeze is not proven.
  - With stale pictures (older than 2 s) the factory map flashes up briefly.
  - **The native factory arrows do not arrive yet:** the arrow in the picture is part of the phone picture. The phone's instructions are not passed on to the factory display.
- **Next (beta.29, planned):** build the crop, lengthen the time limit for old pictures, limit the stream, per-second counters; then repeat the switch test and take on the native arrows.
- **Note on the decoder:** it is FFmpeg (H.264 only, LGPL-2.1+) and **not in the repository**; `native/delphi-qnx/feed/README.md` describes the build. Before any redistribution of built cards the LGPL obligations (source/object provision) must be met.

## What it is

CarPlay turn guidance (arrows, street, distance, arrival time, lanes) and a secondary map video for the digital cockpit
(Active Info Display / Virtual Cockpit) on **Delphi MST2** navigation units **of the EU market**.

This repository is a **continuation (fork)** of the North American original
[`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) (MIT license), which in turn builds on
[`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) (MIT license).
Parts of the route guidance decoder also came into this project through the port [`KleinDevEur/mst2-eu-carplay-maps`](https://github.com/KleinDevEur/mst2-eu-carplay-maps)
(MIT license, the same license line); from one further MIT project (`ouyangno54/682-CarPlayKombi`) **facts, no source text** were taken.
The line of origin is therefore: `cartellone99` → `tehfalcon-vw` / `KleinDevEur` → this project. What of it is unchanged, what was rewritten and what is new is in
[`NOTICE`](NOTICE) and [`docs/QUELLEN.md`](docs/QUELLEN.md); license text: [`LICENSE`](LICENSE).
**All differences from the original** – what is new, what was removed, what stayed the same – are listed in
[`docs/AENDERUNGEN.md`](docs/AENDERUNGEN.md); the comparison of all data with the firmware files is in
[`docs/FIRMWARE-ABGLEICH.md`](docs/FIRMWARE-ABGLEICH.md).
Also: the change history per beta in [`CHANGELOG.md`](CHANGELOG.md), the system manager's checksums (why length and CRC32 of `runHMI.sh` and
`procman_core.cfg` have to stay the same) in [`docs/INTEGRITAET.md`](docs/INTEGRITAET.md), the capture of the factory stream (from beta.13,
read-only, no picture data) in [`docs/MITSCHNITT.md`](docs/MITSCHNITT.md), the protection against boot loops (from beta.14) and the levels of the CarPlay hooks (from beta.18) in [`docs/SCHUTZ.md`](docs/SCHUTZ.md), the diagnosis with counters and `tools/diagnose.cjs` (from beta.15) in [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md), the video profile with its settings file in [`docs/VIDEOPROFIL.md`](docs/VIDEOPROFIL.md), picture errors, frame rate and what was done about them in [`docs/BILDQUALITAET.md`](docs/BILDQUALITAET.md), related projects and licences in [`docs/QUELLEN.md`](docs/QUELLEN.md), all switches, option files and state files (from beta.25) in [`docs/SCHALTER.md`](docs/SCHALTER.md).

## Supported unit

There is **exactly one** target. The installer accepts only a unit whose files match the target description
[`targets/MST2_EU_VW_P0879D.json`](targets) exactly; on the slightest mismatch it does nothing.

| Train | MU | Variant | Cluster | Map window (video) | Status |
|---|---|---|---|---|---|
| `MST2_EU_VW_P0879D` | 0879 | `STD2Nav_EU_VW` | **AID 1** (12.3″) and **AID 2** (10.25″), recognised by itself | 800×480 or 1010×376 | picture in the cluster driven in three cars (see below); beta.36 itself checked on a computer only |

Not suitable: all other trains (including other EU trains, for example P0867D, P0890D, P0891D), US/NAR units, units for China, units without navigation, TechniSat/Preh units (train ends in `T`). Not tested: the intermediate model 3G0 920 790 E (from 2020).

| Part | Part number | Note |
|---|---|---|
| Radio (Delphi MST2, navigation) | **3Q0 035 864 C** | software stage `MST2_EU_VW_P0879D` (MU 0879); other index letters are not verified |

## Cluster (Active Info Display)

| Cluster | Part number (reported) | Car | Map window | Status |
|---|---|---|---|---|
| AID 1, 12.3 inch | `5NA 920 791 B` (HW 409, SW 3197) | the project owner's car | 800×480 | picture in the cluster driven with beta.28 (shaky); beta.36 has not run there yet |
| AID 1, 12.3 inch | `3G0 920 795 B` (HW 404, SW 2153) | Passat B8 GTE 2017 | 800×480 | map, route, title and cover reported from the car ([issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), the fork's code with 800×480) |
| AID 2, 10.25 inch | `2G0 920 790 B` | Polo GTI 2019 | 1010×376 | 13 drives with the fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid); part of this package from beta.36, **not run in a car in this form yet** |

**How the cluster is recognised:** the factory encoder of the radio is set up for the cluster the car is coded for. Its input buffer has 576,000 bytes with the 12.3 inch cluster (800×480, rows of 800 bytes) and 577,536 bytes with the 10.25 inch cluster (376 rows of 1024 bytes, 1010 of them visible). Both numbers were measured in cars. The mod keeps the result (`/persistence/mst2-eu-aid`) and offers the phone the fitting picture size from the next connection on. Until the first recognition after a fresh installation the 12.3 inch window applies; a picture of the wrong size is never shown. Details: [`docs/SCHALTER.md`](docs/SCHALTER.md).

Part numbers other than those in the table have not been reported. If you have another cluster on this radio: please report the counters `feed_buffer_bytes` and `feed_window_kind` (the debug file on the card is needed).

## What is verified – and what is not

Verified (without a vehicle):
- Protocol, video and configuration building blocks pass the host tests (`npm test`, `ctest`).
- The native ARM libraries are built and checked with `readelf` for shape and imports.
- **All data were compared with the firmware files:** 14 required files (official check via `EXTBIN_APPS.bin`) and 18 fixed
  addresses and function prologues of the hooks (see [`docs/FIRMWARE-ABGLEICH.md`](docs/FIRMWARE-ABGLEICH.md)).
- The HMI bundle compiles against the HMI of the target unit (every stock method it calls exists).
- The **installer** was rehearsed in a container on a mock file tree (with `mksh` and `dash`): check mode, install with double
  backup (unit and SD card), abort when the SD card is not writable, uninstall (originals restored byte for byte, nothing
  stays on the unit), refusal of modified files, rollback on errors, preservation of a community variant of `runHMI.sh` (NavIgnore).

Verified in a vehicle (beta 4 and beta 6, two vehicles): installation with backups on the radio and the SD card, and **uninstall** (originals restored, nothing left on the unit). The NavigationServer crash at startup (`signal 11, ip 0`) did not occur with the fix (one run). **Earlier bug (beta 4 and 6):** connecting the iPhone made the radio drop out after about 1.5 minutes (emergency-update screen); in the three tests with beta.15 to beta.17 it did not occur (cause not shown, see [`docs/FAHRZEUGTESTS.md`](docs/FAHRZEUGTESTS.md)). Not verified successfully: CarPlay connection (aborted in beta.17), guidance in the cluster, map video, fallback to the factory map, ignition cycles, long drives.

## Architecture

```text
iPhone (RGI messages)       -> iAP2 driver -> RGI decoder -> state file -> HMI bundle -> NavBAP -> cluster
iPhone (AirPlay stream 111) -> AirPlay hook -> H.264 -> MPEG-TS -> isoTX -> MOST -> cluster map   (up to beta.27)
iPhone (AirPlay stream 111) -> AirPlay hook -> decoder -> factory encoder (input buffer) -> factory transport stream -> MOST -> cluster   (from beta.28)
```

Details are in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md). Only these files are modified (backed up first):
`cfg/iap2.cfg`, `hmi/HMI/runHMI.sh`, `hmi/HMI/config/bundles.properties` and `/etc/procman_core.cfg`. The payload lives
under `/extbin/apps/mst2-eu-carplay-maps`.

## Requirements

1. A unit with the train **exactly** `MST2_EU_VW_P0879D` (check the version screen) **and** a first-generation cluster (AID 1, 12.3″, 1440×540).
2. An **already working root shell** (serial console or Telnet). This project provides no unlock, no firmware and no signature bypass.
3. A FAT32 SD card or USB drive readable **and writable** by the unit (a second backup is stored there).
4. Stable power during installation and first boot.
5. A backup of the original software and a **recovery method you have tried beforehand**.

## Build

Firmware is **not** included. To build a package you need the unpacked stock firmware (`apps.tmp` from `EXTBIN_APPS.bin`) of the
train `MST2_EU_VW_P0879D`, the matching `STDF.bin` and a `MIBHMI.jar` converted from `MIBHMI.jxe`.

The tools run in a Linux container (Node 22, Clang, LLD, CMake):

```sh
docker build -t mst2d-build:local tools/docker
docker run --rm -v "$PWD":/work -w /work mst2d-build:local sh -c '
  npm test &&
  cmake -S native/rgi   -B build/rgi   && cmake --build build/rgi   && ctest --test-dir build/rgi   &&
  cmake -S native/video -B build/video && cmake --build build/video && ctest --test-dir build/video &&
  sh native/delphi-qnx/build.sh && sh native/delphi-qnx/verify.sh'
```

HMI bundle (JDK 8 required, source level 1.3):

```sh
sh hmi/test.sh
sh hmi/build.sh /path/to/MIBHMI.jar
```

**Verify the firmware against the target description:**

```sh
node tools/analyze-firmware.cjs EXTBIN_APPS.bin report.json
node tools/verify-target.cjs report.json targets/MST2_EU_VW_P0879D.json
node tools/verify-static-bindings.cjs targets/MST2_EU_VW_P0879D.json /path/to/apps.tmp
```

**Build an installable package:**

```sh
node tools/build-stage.cjs targets/MST2_EU_VW_P0879D.json \
  /path/to/apps.tmp /path/to/STDF.bin native/delphi-qnx/build hmi/build/mst2-eu-rgi-hmi.jar /path/to/empty/output-dir
```

**Rehearse the installer without a vehicle** (in the container, on a mock tree):

```sh
sh tools/rehearse-install.sh <stage-dir> <apps.tmp> <procman_core.cfg> [<community-runHMI.sh> [<read-only-dir>]]
```

## Install

1. Copy the package contents to the root of the card (`install.sh`, `uninstall.sh`, `stage.conf`, `payload/`, `patched/`).
2. Log in as root, keep the connection open for the first reboot, mount the card and check the path (`mount`).
3. **Check first, change nothing:**

   ```sh
   ksh /path/to/card/install.sh --check
   ```

4. If the check passes, disconnect the iPhone and install:

   ```sh
   ksh /path/to/card/install.sh
   ```

5. Only after "Installation completed successfully", remove the card and reboot the unit **manually**.

The installer **first checks that the SD card is writable**; if not, it aborts before anything on the unit is changed. Then it
verifies every affected file (size and, if `sha256sum` exists, SHA-256). **Every file that is modified or overwritten is backed
up twice** (and each copy is verified with `cmp`): on the unit in `/extbin/apps/mst2-eu-carplay-maps-backup` and additionally on
the SD card in `sd-backup/backup-<n>` (next to the installer, with a `MANIFEST.txt`). Only then does it copy and verify the
payload; on any error it restores the originals itself and leaves both backups in place. A known community variant of
`runHMI.sh` (an extra boot class path line, for example the NavIgnore dual navigation patch) is preserved; our jar is only
appended to the first assignment. **Since beta.12** `runHMI.sh` and `procman_core.cfg` are prepared at build time and have the
same length and CRC32 as the originals (the radio's SystemManager checksums them; see `docs/FAHRZEUGTESTS.md`); the installer
only copies them and does not rewrite `runHMI.sh` on the radio.
**Since beta.14** the installer also checks that `/persistence` is writable (it holds the 15-byte journal of the boot-loop protection) and otherwise aborts before any change (exception: a file
`schutz-optional.txt` next to the installer). The first boot after the install is a **trial run**: if the radio does not stay up for at least 2 minutes during it, the project switches itself off on the 3rd one.
Details and limits: [`docs/SCHUTZ.md`](docs/SCHUTZ.md).

## Uninstall / recover

With the card mounted and a root shell:

```sh
ksh /path/to/card/uninstall.sh
```

The uninstaller restores the four stock files and verifies them, stores a copy of the on-unit backup on the SD card
(`sd-backup/vor-deinstallation-<n>`) and then removes **everything of this project from the unit**: the payload **and** the
backup on the unit. Finally it checks that nothing is left. **The backups on the SD card are kept for analysis.** If the HMI
does not start but the root shell still works, run `uninstall.sh` first. If no shell is reachable any more, only the recovery
method you prepared beforehand remains.

## Volunteer testers

We are looking for testers with exactly this unit. Procedure, requirements and what to report: [`docs/TESTEN.md`](docs/TESTEN.md).

## What this repository does not contain

No firmware, no signing material, no map data, no vendor files, no Telnet or console unlock (also no files of the community unlocks such as
Congo/Duke or NavIgnore), no code or text of other projects except the menu source in [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/) (its own licence, see below) and what comes from the MIT-licensed projects of the line of origin (the original and the two forks, see [`NOTICE`](NOTICE) and [`docs/QUELLEN.md`](docs/QUELLEN.md)); from projects under other licenses and from `ouyangno54/682-CarPlayKombi` ideas and facts at most, no source text and no text. No vehicle or personal data. A
check script in the development workflow prevents such files from being committed by accident. Contributions must not contain
any of this either.

## License and trademarks

The source is available under the [MIT License](LICENSE). **Exception:** the folder [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/) is under **PolyForm Noncommercial 1.0.0** (Required Notice: Copyright (c) 2026 tetesh, https://github.com/tetesh); an HMI jar built with it may be used and passed on for noncommercial purposes only, see [`NOTICE`](NOTICE). Volkswagen, Audi, Apple, CarPlay and other trademarks belong to their
respective owners. This is an independent community project.
