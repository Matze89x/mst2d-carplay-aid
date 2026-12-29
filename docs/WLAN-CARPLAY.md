# CarPlay ohne Kabel (WLAN) – Stand der Planung

**Stand 2026-12-29. Das ist ein Plan, kein Bauteil.** Im Paket ist nichts davon enthalten, und nichts davon ist an einem Radio gelaufen. Wir wollen CarPlay ohne Kabel für das Delphi-Radio `MST2_EU_VW_P0879D` ausdrücklich angehen, aber erst, wenn Kartenbild und Pfeile über das Kabel im Auto stabil laufen. Bis dahin sammeln wir hier, was wir wissen, was fehlt und in welcher Reihenfolge wir vorgehen.

Wer etwas beitragen kann (siehe „Wo Hilfe am meisten nützt"): bitte ein Issue aufmachen.

## Kurzfassung

- Für das Delphi-Radio haben wir auf GitHub **kein fertiges CarPlay ohne Kabel** gefunden.
- Auf anderen Radios gibt es das schon: über das eigene WLAN und Bluetooth des Radios, ohne Zusatzgerät. Das zeigt, dass der Weg grundsätzlich geht, auch auf 2,4 GHz.
- Unsere Firmware bringt mehr mit als erwartet: WLAN-Hotspot, WLAN-Menü, die Netzdienste und im iPhone-Treiber sogar die Meldungen für CarPlay ohne Kabel.
- **Nicht jedes Radio hat WLAN.** Das Funkmodul gibt es mit und ohne WLAN; als Faustregel hat es das Radio mit Werksnavigation (Discover Media), das ohne (Composition Media) nicht. Wie man es erkennt, steht unter „Hat mein Radio WLAN?".
- Die offene Kernfrage ist **Bluetooth**: Das iPhone meldet sich für CarPlay ohne Kabel zuerst über eine serielle Bluetooth-Verbindung am Radio an. In dem, was wir vom Bluetooth-Baustein unseres Radios sehen, gibt es dafür keinen freien Kanal. Ob er sich öffnen lässt, wissen wir noch nicht.

## Was es auf GitHub gibt

Stand der Suche: 2026-12-29, in Repositories, Issues und Quelltext. Die Angaben zu fremden Projekten stammen aus deren eigenen Beschreibungen; wir haben keines davon ausprobiert.

| Projekt | Was es macht | Für welches Radio | Lizenz | Bedeutung für uns |
|---|---|---|---|---|
| [`kkrvch/mib-std2-wirelessbridge`](https://github.com/kkrvch/mib-std2-wirelessbridge) | Android Auto ohne Kabel über Hotspot und Bluetooth des Radios | MIB2 Standard von Technisat/Preh (Firmware mit `T` am Ende) | MIT | Kein CarPlay. Zu einer Anfrage für ein Delphi-Gerät schreibt der Autor in Issue 15, Delphi sei nicht vorgesehen. |
| [`luka-dev/mib2q-carplay-rgi`](https://github.com/luka-dev/mib2q-carplay-rgi) | CarPlay ohne Kabel über Bluetooth und WLAN des Radios (seit Release `MHI2Q-2026-12-06`), Kombi-Karte über WLAN | Harman MHI2Q (Audi) | siehe dort | Zeigt den vollständigen Ablauf. Der WLAN-Treiber des Werks wird dort durch einen angepassten ersetzt; das betrifft einen anderen WLAN-Baustein als unseren. |
| [`emotional-lau/Audi-MHI2-Wireless-CarPlay`](https://github.com/emotional-lau/Audi-MHI2-Wireless-CarPlay) | CarPlay ohne Kabel über den Hotspot des Radios | Harman MHI2 (Audi) | GPL-3.0 | Gut beschriebener Ablauf (Wiki): Anmeldung über Bluetooth, Übergabe der WLAN-Daten, Finden im Netz, vorhandenes CarPlay-Programm. |
| [`chefranov/mhi2-au37x-carplay`](https://github.com/chefranov/mhi2-au37x-carplay) | CarPlay ohne Kabel (Beta) und Kombi-Karte | Harman MHI2 (Audi A3, Q2) | siehe dort | Arbeitet laut Beschreibung im 2,4-GHz-Band des Hotspots. |
| [`omonob/VW-MHI2-Wireless-Carplay-Maps`](https://github.com/omonob/VW-MHI2-Wireless-Carplay-Maps) | CarPlay ohne Kabel und Kombi-Karte | Harman MHI2 (VW, Škoda) | GPL-3.0 | Wie oben. |
| [`zakklmv/wireless-carplay-altscreen-dongles`](https://github.com/zakklmv/wireless-carplay-altscreen-dongles) | Geänderte Firmware für Funk-Adapter, damit Kombi-Karte und Pfeile auch über den Adapter ankommen | einzelne Adapter-Modelle, nicht das Radio | GPL-3.0 | Weg ohne Eingriff ins Radio. Laut Beschreibung kann der Adapter beim Aufspielen unbrauchbar werden. |

Zum Delphi-Radio selbst gibt es einen Bericht in [Issue 4 von `costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC`](https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC/issues/4): mit Kabel geht es, über einen Funk-Adapter ohne Änderung nicht; mit geänderter Adapter-Firmware geht es dort laut Autor mit Verzögerung.

## Was CarPlay ohne Kabel braucht

1. **Anmeldung über Bluetooth.** Das iPhone und das Radio tauschen die iPhone-Steuermeldungen (iAP2) über eine serielle Bluetooth-Verbindung aus. Das Radio weist sich dabei mit seinem Apple-Baustein aus, wie beim Kabel.
2. **Ein gemeinsames WLAN.** Das Radio nennt dem iPhone über diese Verbindung Name, Passwort und Kanal seines Hotspots; das iPhone tritt bei.
3. **Finden im Netz.** Radio und iPhone finden einander über den Namensdienst im lokalen Netz (Bonjour).
4. **CarPlay über WLAN.** Das CarPlay-Programm des Radios läuft dann über die WLAN-Schnittstelle statt über die Netzverbindung des USB-Kabels. Die Firewall des Radios muss das zulassen.

## Was die Firmware P0879D mitbringt

Alles aus den Dateien der Firmware gelesen, nichts davon am Radio ausprobiert.

| Baustein | Fundstelle | Befund |
|---|---|---|
| WLAN als Hotspot und als Client | `bin/PhoneServer` | vorhanden: Hotspot starten und stoppen, WPA2, gemerkte Netze |
| WLAN-Menü | `MIBHMI.jar` (`ConnectivityWlan…`, `DSIWLAN`) | vorhanden; am Testradio ist der Menüpunkt da, und WLAN wurde dort schon benutzt |
| Frequenzband | Werkstatt-Bildschirm `GEM/Wifi.esd` | Kanäle 1 bis 13, 802.11 b/g/n: nur 2,4 GHz |
| Netzschnittstellen und Firewall | Startskripte in `STDF.bin` | `wlan0` und `wlan1`, eigene Filterregeln dafür |
| Namensdienst, Adressvergabe | `usr/bin/mdnsd`, `dhcpd`, `lib/libdns_sd.so` | vorhanden |
| iPhone-Treiber | `lib/ipod-drvr-iap2.so` | kennt die Meldungen für CarPlay ohne Kabel: `RequestAccessoryWiFiConfigurationInformation`, `AccessoryWiFiConfigurationInformation`, `DeviceWirelessCarPlayStatus`, dazu `BluetoothTransportComponent` und `WiFiTransportComponent`; enthält aber auch die Texte „Wifi Feature not supported" und „Doesn't support WIFI" |
| Apple-Baustein | `lib/ipod-acp-i2c.so` | vorhanden (wird für CarPlay über Kabel gebraucht) |
| CarPlay-Bibliothek | `lib/libAirPlay.so` | kennt WLAN-Schnittstellen (`IsWiFiNetworkInterface`) |
| Messprogramm | `bin/iperf` | vorhanden; damit ließe sich der Durchsatz des Hotspots messen |

## Hat mein Radio WLAN? So erkennt man es

Das Funkmodul gibt es in zwei Ausführungen: **UGZZF-1 mit Bluetooth und WLAN** und **UGZZF-2 nur mit Bluetooth**. Ohne die WLAN-Ausführung geht CarPlay ohne Kabel über das Radio selbst nicht. Die Teilenummer des Radios allein sagt es nicht: Unter `3Q0 035 864 C` haben wir zwei verschiedene Hardware-Stände gesehen (851 an unserem Delphi-Radio, H41 auf dem Typschild eines anderen Geräts).

| Woran | Mit WLAN | Ohne WLAN | Wie sicher |
|---|---|---|---|
| Ausstattung | Discover Media (mit Werksnavigation, „STD2 Nav"; in unserem Firmwarepaket Variante 17268) | Composition Media (ohne Werksnavigation, „STD2 Plus"; Variante 17263) | Faustregel. An unserem Navigationsradio bestätigt; für ein Radio ohne Navigation (Variante 17263) liegt ein Bericht aus der Community vor: nur Bluetooth. |
| Am Radio selbst | Im WLAN-Menü lässt sich der Hotspot einschalten, und das Telefon sieht das Netz des Autos | Bericht von einem Technisat-Gerät: Das WLAN-Menü wurde erst nach dem Tausch des Moduls aktiv | Der sichere Weg ohne Werkzeug. Der Menüpunkt allein beweist nichts. |
| Typschild des Radios | Zeile „contains FCC ID: CWTUGZZF1" und neben „MAC" und „MAC (BT)" eine dritte Adresse „MAC (HS)" (Hotspot) | haben wir nicht gesehen | Auf einem Typschild gesehen (Navigationsgerät `3Q0 035 864 C`, HW H41). Dafür muss das Radio ausgebaut sein. |
| Diagnose, Adresse 5F | Bauteil `MU-S-N-ER`, Untersystem `ABT_Std-2_Nav` (so an unserem Radio) | – | Zeigt die Navigationsvariante, nicht das Modul selbst. |
| Im Radio | Datei `/persistence/phone/ALPS_PartNo`: Dort legt `PhoneServer` die Teilenummer des Moduls ab | Bericht: Kennung `0x2A2C` an einem Radio ohne WLAN | Den Wert unseres Radios haben wir noch nicht gelesen; welche Kennung zu welcher Ausführung gehört, ist offen. |

- **WLAN muss außerdem codiert sein.** `PhoneServer` prüft Codierung und Anpassung („WiFi disabled via bytecoding …", „enabled in BC …, Enabled in AC …"). Ein Radio mit WLAN-Modul kann also trotzdem ein abgeschaltetes WLAN haben.
- **Tausch des Moduls: von anderen berichtet, von uns nicht geprüft.** Ein [Beitrag auf drive2.ru](https://www.drive2.ru/l/590925653474332214/) beschreibt den Tausch an einem Technisat-Gerät (UGZZF-2 01A gegen UGZZF-1 A1A): Das Modul ist dort gesteckt, und danach lief WLAN. Ein zweiter Bericht aus der Community nennt denselben Schritt an einem Audi-MST2 (UGZZF-2 02A gegen UGZZF-1 02A). Laut dem Beitrag muss die Software im Modul zur Software des Radios passen; in unserem `PhoneServer` steht dazu der Text „BT switch ON not allowed due to ALPS firmware version mismatch". Wir haben das nicht ausprobiert und empfehlen es nicht: Am selben Modul hängen Freisprechen, Telefonbuch und Musik.

## Der WLAN- und Bluetooth-Baustein

- Im Radio sitzt ein **Funkmodul von ALPS (Reihe UGZZF)**, je nach Ausführung mit Bluetooth und WLAN oder nur mit Bluetooth (siehe oben). Der Treiber heißt `devnp-ugzzf-dra74x.so` („Network Driver For UGZZF module"), der Prozessor ist ein TI DRA74x.
- Das Modul führt Bluetooth und WLAN **mit eigener Software selbst aus**. Das Radio tauscht mit ihm nur Nachrichten aus; der Treiber im Radio ist die Leitung dorthin (SDIO), nicht die Funk-Software.
- `PhoneServer` enthält den Text „WLAN: 0x%X chip found - assuming 102A compatible". Es gibt also mehr als einen Modulstand.
- **Ein anderer, besserer Baustein ist kein realistischer Weg:** Bluetooth und WLAN in einem Teil, herstellereigene Nachrichten. Ein fremder Baustein bräuchte einen neuen Treiber und ein neues Bluetooth-Teil für Freisprechen, Telefonbuch und Musik. Etwas anderes ist der Tausch gegen die WLAN-Ausführung desselben Moduls (siehe oben).
- **Nicht in jedem Radio gleich:** Die Harman-Geräte der oben genannten Projekte haben einen anderen WLAN-Baustein mit eigenem Treiber im Radio. Was dort am Treiber verbessert wurde, lässt sich deshalb nicht übernehmen.
- Im Startskript läuft die Leitung zum Modul mit 24 MHz Takt; der Treiber nennt 50 MHz als Vorgabe. Ob das den Durchsatz begrenzt, ist nicht gemessen.

## Was fehlt oder offen ist

1. **Serielle Bluetooth-Verbindung für das iPhone (die Kernfrage).**
   - Der Treiber nennt 66 Nachrichtennamen des Moduls für Bluetooth (`BT_APPL_…`). Datenkanäle gibt es darunter nur für die Internet-Einwahl (DUN) und das Bluetooth-Netz (PAN).
   - `PhoneServer` nennt als Dienste des Moduls: A2DP, AVRCP, HFP, PBAP, SyncML, MAP, OPP, BIP, PAN und einen seriellen Dienst (SPP), der dort dem Telefonbuch und den Nachrichten zugeordnet ist.
   - In keinem Programm der Firmware haben wir einen Hinweis auf eine serielle Bluetooth-Verbindung zum iPhone gefunden (kein RFCOMM, keine Dienstkennung von Apple). Der Name `BluetoothiAP2Link` kommt im CarPlay-Programm und im iPhone-Treiber vor, aber nur in einer Liste von Bluetooth-Profilnamen. Für den iPhone-Treiber liegen nur die USB-Anschlüsse bei (`ipod-transport-usbdevice.so`, `ipod-transport-usbhost.so`).
   - Offen: Kann das Modul eine serielle Verbindung mit einer eigenen Dienstkennung anbieten und deren Daten an das Radio durchreichen? Ohne das ist der Weg über das Radio selbst geschlossen.
2. **Durchsatz.** Ein 2,4-GHz-Hotspot, der sich die Antenne mit Bluetooth teilt, muss Hauptbild und Kombi-Bild zugleich tragen. Gemessen ist nichts.
3. **Finden im Netz.** Den Dienstnamen, unter dem ein iPhone CarPlay ohne Kabel im Netz anbietet (`_carplay-ctrl`), haben wir in keinem Programm der Firmware gefunden.
4. **Firewall und Schnittstelle.** Für CarPlay startet das Radio heute einen eigenen Netzteil (`/dev/d_carplay`), getrennt von dem des WLAN-Moduls (`/dev/d_ugzzf`).
5. **Freisprechen.** Jeder Eingriff ins Bluetooth-Teil trifft das Programm, an dem auch Telefonieren hängt.

## Plan in Stufen

Jede Stufe hat ein klares Ergebnis. Fällt eine Stufe negativ aus, wird das hier festgehalten, statt weiterzubauen.

| Stufe | Inhalt | Ergebnis, das wir brauchen |
|---|---|---|
| 0 | Kartenbild, beide Bildwege und Pfeile über das Kabel im Auto bestätigen | stabile Grundlage; vorher wird für WLAN nichts gebaut |
| 1 | Messen, ohne etwas zu ändern: Durchsatz des Hotspots, Kanal, Verhalten bei laufendem Bluetooth-Ton | Zahlen in Mbit/s, mit und ohne Bluetooth |
| 2 | Bluetooth klären: Nachrichten zwischen Radio und Modul mitlesen, Dienste des Moduls bestimmen | ja oder nein: gibt es eine serielle Verbindung mit eigener Dienstkennung |
| 3 | Bei ja: Anmeldung des iPhones über Bluetooth mit dem Apple-Baustein des Radios | iPhone bietet CarPlay ohne Kabel an |
| 4 | WLAN-Daten übergeben, iPhone im Netz finden, CarPlay-Programm über WLAN, Firewall | Hauptbild über WLAN |
| 5 | Kombi-Karte und Pfeile über WLAN, Bildrate | Karte im Kombi ohne Kabel |
| 6 | Schalter im Menü, Deinstallation, Tests | abschaltbar, rückstandsfrei entfernbar |

Fällt Stufe 2 negativ aus, bleibt als Weg ohne Kabel ein Funk-Adapter am USB-Anschluss; dann prüfen wir, ob unsere Kombi-Karte über einen Adapter mit angepasster Firmware ankommt.

## Regeln für dieses Vorhaben

- CarPlay über Kabel bleibt unverändert und hat Vorrang.
- Android Auto bleibt wie ab Werk.
- Freisprechen, Telefonbuch und Musik über Bluetooth dürfen nicht leiden.
- Ab Werk ausgeschaltet, einzeln abschaltbar, mit der Deinstallation vollständig entfernbar.
- Kein fremder Code ohne passende Lizenz; Wissen aus fremden Projekten wird mit Quelle genannt.

## Wo Hilfe am meisten nützt

- Wer die Schnittstelle des ALPS-Moduls (UGZZF) kennt oder Unterlagen dazu hat.
- Wer von einem Delphi-MST2 die Ausstattung (mit oder ohne Navigation) zusammen mit der Zeile „contains FCC ID" vom Typschild oder der Modul-Kennung nennen kann.
- Wer an einem Delphi-MST2 den Durchsatz des Hotspots gemessen hat.
- Wer einen Funk-Adapter mit Kombi-Karte an einem Delphi-MST2 betreibt: welches Modell, welche Firmware, wie flüssig.

---

# Wireless CarPlay (Wi-Fi) – state of the planning

**As of 2026-12-29. This is a plan, not a component.** Nothing of it is in the package, and nothing of it has run on a radio. We do intend to take on wireless CarPlay for the Delphi radio `MST2_EU_VW_P0879D`, but only once the map picture and the arrows over the cable run stably in cars. Until then this page collects what we know, what is missing and the order we will go in.

If you can contribute (see "Where help is most useful"), please open an issue.

## In short

- For the Delphi radio we found **no finished wireless CarPlay** on GitHub.
- It exists on other radios: over the radio's own Wi-Fi and Bluetooth, without an extra device. That shows the way works in principle, also on 2.4 GHz.
- Our firmware brings more than expected: Wi-Fi hotspot, Wi-Fi menu, the network services, and in the iPhone driver even the messages for wireless CarPlay.
- **Not every radio has Wi-Fi.** The radio module exists with and without Wi-Fi; as a rule of thumb the radio with factory navigation (Discover Media) has it, the one without (Composition Media) does not. How to tell is described under "Does my radio have Wi-Fi?".
- The open core question is **Bluetooth**: for wireless CarPlay the iPhone first signs in at the radio over a serial Bluetooth connection. In what we can see of our radio's Bluetooth module there is no free channel for that. Whether one can be opened, we do not know yet.

## What exists on GitHub

Search of 2026-12-29 in repositories, issues and code. What is said about other projects comes from their own descriptions; we have tried none of them.

| Project | What it does | For which radio | Licence | Meaning for us |
|---|---|---|---|---|
| [`kkrvch/mib-std2-wirelessbridge`](https://github.com/kkrvch/mib-std2-wirelessbridge) | wireless Android Auto over the radio's hotspot and Bluetooth | MIB2 Standard by Technisat/Preh (firmware ending in `T`) | MIT | No CarPlay. In issue 15 the author answers a request for a Delphi unit that Delphi is out of scope. |
| [`luka-dev/mib2q-carplay-rgi`](https://github.com/luka-dev/mib2q-carplay-rgi) | wireless CarPlay over the radio's Bluetooth and Wi-Fi (since release `MHI2Q-2026-12-06`), cluster map over Wi-Fi | Harman MHI2Q (Audi) | see there | Shows the complete flow. The factory Wi-Fi driver is replaced by an adapted one there; that concerns a different Wi-Fi chip than ours. |
| [`emotional-lau/Audi-MHI2-Wireless-CarPlay`](https://github.com/emotional-lau/Audi-MHI2-Wireless-CarPlay) | wireless CarPlay over the radio's hotspot | Harman MHI2 (Audi) | GPL-3.0 | Well described flow (wiki): sign-in over Bluetooth, handing over the Wi-Fi data, finding each other in the network, the existing CarPlay program. |
| [`chefranov/mhi2-au37x-carplay`](https://github.com/chefranov/mhi2-au37x-carplay) | wireless CarPlay (beta) and cluster map | Harman MHI2 (Audi A3, Q2) | see there | Works in the hotspot's 2.4 GHz band according to its description. |
| [`omonob/VW-MHI2-Wireless-Carplay-Maps`](https://github.com/omonob/VW-MHI2-Wireless-Carplay-Maps) | wireless CarPlay and cluster map | Harman MHI2 (VW, Škoda) | GPL-3.0 | As above. |
| [`zakklmv/wireless-carplay-altscreen-dongles`](https://github.com/zakklmv/wireless-carplay-altscreen-dongles) | modified firmware for wireless adapters so that cluster map and arrows arrive through the adapter | single adapter models, not the radio | GPL-3.0 | A way without touching the radio. According to its description flashing can leave the adapter unusable. |

For the Delphi radio itself there is one report, [issue 4 of `costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC`](https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC/issues/4): it works by cable, not through an unmodified wireless adapter; with modified adapter firmware it works there with lag, according to the author.

## What wireless CarPlay needs

1. **Sign-in over Bluetooth.** The iPhone and the radio exchange the iPhone control messages (iAP2) over a serial Bluetooth connection. The radio proves its identity with its Apple chip, as with the cable.
2. **A common Wi-Fi.** Over that connection the radio tells the iPhone the name, password and channel of its hotspot; the iPhone joins.
3. **Finding each other.** Radio and iPhone find each other through the name service of the local network (Bonjour).
4. **CarPlay over Wi-Fi.** The radio's CarPlay program then runs over the Wi-Fi interface instead of the network link of the USB cable. The radio's firewall has to allow that.

## What the firmware P0879D brings

All read from the files of the firmware, none of it tried on a radio.

| Part | Where | Finding |
|---|---|---|
| Wi-Fi as hotspot and as client | `bin/PhoneServer` | present: start and stop the hotspot, WPA2, remembered networks |
| Wi-Fi menu | `MIBHMI.jar` (`ConnectivityWlan…`, `DSIWLAN`) | present; the test radio shows the menu entry, and Wi-Fi has been in use there |
| Frequency band | engineering screen `GEM/Wifi.esd` | channels 1 to 13, 802.11 b/g/n: 2.4 GHz only |
| Network interfaces and firewall | start scripts in `STDF.bin` | `wlan0` and `wlan1`, with their own filter rules |
| Name service, address assignment | `usr/bin/mdnsd`, `dhcpd`, `lib/libdns_sd.so` | present |
| iPhone driver | `lib/ipod-drvr-iap2.so` | knows the messages for wireless CarPlay: `RequestAccessoryWiFiConfigurationInformation`, `AccessoryWiFiConfigurationInformation`, `DeviceWirelessCarPlayStatus`, also `BluetoothTransportComponent` and `WiFiTransportComponent`; but it also contains the texts "Wifi Feature not supported" and "Doesn't support WIFI" |
| Apple chip | `lib/ipod-acp-i2c.so` | present (needed for CarPlay by cable) |
| CarPlay library | `lib/libAirPlay.so` | knows Wi-Fi interfaces (`IsWiFiNetworkInterface`) |
| Measuring program | `bin/iperf` | present; the throughput of the hotspot could be measured with it |

## Does my radio have Wi-Fi? How to tell

The radio module exists in two versions: **UGZZF-1 with Bluetooth and Wi-Fi** and **UGZZF-2 with Bluetooth only**. Without the Wi-Fi version, wireless CarPlay through the radio itself is not possible. The part number of the radio alone does not tell: under `3Q0 035 864 C` we have seen two different hardware versions (851 on our Delphi radio, H41 on the type label of another unit).

| Where to look | With Wi-Fi | Without Wi-Fi | How certain |
|---|---|---|---|
| Equipment | Discover Media (with factory navigation, "STD2 Nav"; variant 17268 in our firmware package) | Composition Media (without factory navigation, "STD2 Plus"; variant 17263) | Rule of thumb. Confirmed on our navigation radio; for a radio without navigation (variant 17263) there is a community report: Bluetooth only. |
| On the radio itself | In the Wi-Fi menu the hotspot can be switched on, and the phone sees the car's network | Report from a Technisat unit: the Wi-Fi menu became active only after the module was replaced | The sure way without tools. The menu entry alone proves nothing. |
| Type label of the radio | The line "contains FCC ID: CWTUGZZF1" and, next to "MAC" and "MAC (BT)", a third address "MAC (HS)" (hotspot) | not seen by us | Seen on one type label (navigation unit `3Q0 035 864 C`, HW H41). The radio has to be taken out for that. |
| Diagnosis, address 5F | Component `MU-S-N-ER`, subsystem `ABT_Std-2_Nav` (as on our radio) | – | Shows the navigation variant, not the module itself. |
| Inside the radio | File `/persistence/phone/ALPS_PartNo`: `PhoneServer` stores the part number of the module there | Report: identifier `0x2A2C` on a radio without Wi-Fi | We have not read the value of our radio yet; which identifier belongs to which version is open. |

- **Wi-Fi also has to be coded.** `PhoneServer` checks coding and adaptation ("WiFi disabled via bytecoding …", "enabled in BC …, Enabled in AC …"). So a radio with the Wi-Fi module can still have its Wi-Fi switched off.
- **Replacing the module: reported by others, not verified by us.** A [post on drive2.ru](https://www.drive2.ru/l/590925653474332214/) describes the swap on a Technisat unit (UGZZF-2 01A against UGZZF-1 A1A): the module is plugged in there, and Wi-Fi worked afterwards. A second community report names the same step on an Audi MST2 (UGZZF-2 02A against UGZZF-1 02A). According to the post the software in the module has to match the software of the radio; our `PhoneServer` contains the text "BT switch ON not allowed due to ALPS firmware version mismatch" for that. We have not tried it and do not recommend it: hands-free, phone book and music depend on the same module.

## The Wi-Fi and Bluetooth module

- The radio has a **radio module by ALPS (UGZZF series)**, depending on the version with Bluetooth and Wi-Fi or with Bluetooth only (see above). The driver is `devnp-ugzzf-dra74x.so` ("Network Driver For UGZZF module"), the processor a TI DRA74x.
- The module runs Bluetooth and Wi-Fi **with its own software**. The radio only exchanges messages with it; the driver in the radio is the line to it (SDIO), not the radio software.
- `PhoneServer` contains the text "WLAN: 0x%X chip found - assuming 102A compatible". So there is more than one revision of the module.
- **A different, better chip is not a realistic way:** Bluetooth and Wi-Fi in one part, vendor-specific messages. A foreign chip would need a new driver and a new Bluetooth part for hands-free, phone book and music. Swapping in the Wi-Fi version of the same module is a different matter (see above).
- **Not the same in every radio:** the Harman units of the projects above have a different Wi-Fi chip with its driver in the radio. What was improved in the driver there can therefore not be taken over.
- In the start script the line to the module runs at a 24 MHz clock; the driver names 50 MHz as its default. Whether that limits the throughput has not been measured.

## What is missing or open

1. **Serial Bluetooth connection for the iPhone (the core question).**
   - The driver names 66 Bluetooth message names of the module (`BT_APPL_…`). Among them, data channels exist only for dial-up networking (DUN) and the Bluetooth network (PAN).
   - `PhoneServer` names these services of the module: A2DP, AVRCP, HFP, PBAP, SyncML, MAP, OPP, BIP, PAN and a serial service (SPP) that is assigned to the phone book and the messages there.
   - In no program of the firmware did we find a hint of a serial Bluetooth connection to the iPhone (no RFCOMM, no service identifier of Apple). The name `BluetoothiAP2Link` occurs in the CarPlay program and in the iPhone driver, but only in a list of Bluetooth profile names. For the iPhone driver only the USB connections are shipped (`ipod-transport-usbdevice.so`, `ipod-transport-usbhost.so`).
   - Open: can the module offer a serial connection with a service identifier of its own and pass its data on to the radio? Without that, the way through the radio itself is closed.
2. **Throughput.** A 2.4 GHz hotspot that shares its antenna with Bluetooth has to carry the main picture and the cluster picture at the same time. Nothing has been measured.
3. **Finding each other.** The service name under which an iPhone offers wireless CarPlay in the network (`_carplay-ctrl`) was found in no program of the firmware.
4. **Firewall and interface.** For CarPlay the radio today starts a network part of its own (`/dev/d_carplay`), separate from that of the Wi-Fi module (`/dev/d_ugzzf`).
5. **Hands-free.** Any change to the Bluetooth part touches the program that phone calls depend on.

## Plan in stages

Every stage has a clear result. If a stage turns out negative, that is written down here instead of building on.

| Stage | Content | Result we need |
|---|---|---|
| 0 | Confirm the map picture, both picture ways and the arrows over the cable in cars | a stable base; nothing is built for Wi-Fi before that |
| 1 | Measure without changing anything: throughput of the hotspot, channel, behaviour while Bluetooth audio is playing | numbers in Mbit/s, with and without Bluetooth |
| 2 | Clear up Bluetooth: read the messages between radio and module, determine the module's services | yes or no: is there a serial connection with a service identifier of its own |
| 3 | If yes: sign-in of the iPhone over Bluetooth with the radio's Apple chip | the iPhone offers wireless CarPlay |
| 4 | Hand over the Wi-Fi data, find the iPhone in the network, CarPlay program over Wi-Fi, firewall | main picture over Wi-Fi |
| 5 | Cluster map and arrows over Wi-Fi, frame rate | map in the cluster without a cable |
| 6 | Switch in the menu, uninstall, tests | can be switched off and removed without leftovers |

If stage 2 turns out negative, the remaining way without a cable is a wireless adapter at the USB port; we would then check whether our cluster map arrives through an adapter with adapted firmware.

## Rules for this work

- CarPlay by cable stays unchanged and has priority.
- Android Auto stays as from the factory.
- Hands-free, phone book and music over Bluetooth must not suffer.
- Off from the factory, can be switched off on its own, completely removable by the uninstall.
- No foreign code without a fitting licence; knowledge from other projects is named with its source.

## Where help is most useful

- Anyone who knows the interface of the ALPS module (UGZZF) or has documents about it.
- Anyone who can name, for a Delphi MST2, the equipment (with or without navigation) together with the "contains FCC ID" line of the type label or the module identifier.
- Anyone who has measured the hotspot throughput on a Delphi MST2.
- Anyone who runs a wireless adapter with a cluster map on a Delphi MST2: which model, which firmware, how smooth.
