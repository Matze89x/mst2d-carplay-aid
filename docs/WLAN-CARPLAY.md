# Wireless CarPlay (Wi-Fi) – state of the planning

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

**As of 2026-12-30. This is a plan, not a component.** Nothing of it is in the package, and nothing of it has run on a radio. We do intend to take on wireless CarPlay for the Delphi radio `MST2_EU_VW_P0879D`, but only once the map picture and the arrows over the cable run stably in cars. Until then this page collects what we know, what is missing and the order we will go in.

If you can contribute (see "Where help is most useful"), please open an issue.

## In short

- For the Delphi radio we found **no finished wireless CarPlay** on GitHub.
- It exists on other radios: over the radio's own Wi-Fi and Bluetooth, without an extra device. That shows the way works in principle, also on 2.4 GHz.
- Our firmware brings more than expected: Wi-Fi hotspot, Wi-Fi menu, the network services, and in the iPhone driver even the messages for wireless CarPlay.
- **Not every radio has Wi-Fi.** The radio module exists with and without Wi-Fi; as a rule of thumb the radio with factory navigation (Discover Media) has it, the one without (Composition Media) does not. How to tell is described under "Does my radio have Wi-Fi?".
- The core question is **Bluetooth**: for wireless CarPlay the iPhone first signs in at the radio over a serial Bluetooth connection. **There is now a possible way for that** (new on 2026-12-30): a project for the Technisat sister radio uses exactly such a serial channel through its own commands to the radio module, and our Delphi driver uses the same numbers for the factory messages. A community report says it works on a Delphi radio with a different revision of the module software; for the revision in our package it is not proven yet. See "The serial Bluetooth channel".

## What exists on GitHub

Search of 2026-12-29 in repositories, issues and code. What is said about other projects comes from their own descriptions; we have tried none of them.

| Project | What it does | For which radio | Licence | Meaning for us |
|---|---|---|---|---|
| [`kkrvch/mib-std2-wirelessbridge`](https://github.com/kkrvch/mib-std2-wirelessbridge) | wireless Android Auto over the radio's hotspot and Bluetooth | MIB2 Standard by Technisat/Preh (firmware ending in `T`) | MIT | No CarPlay, and Delphi is out of scope there according to the author (issue 15). Still the most important project for us: it shows how to make the radio module provide a serial Bluetooth channel with a service identifier of one's own (see "The serial Bluetooth channel"). |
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
- **Seen on a running radio** (P0879D, Discover Media, factory hotspot working; report by @Hates1209 in [issue 8](https://github.com/Matze89x/mst2d-carplay-aid/issues/8)): the module's network runs in **its own network stack**, started as `io-pkt-v6-hc ... prefix=/dev/d_ugzzf`. A plain `ifconfig -a` therefore shows only `lo0` and `en0`; the Wi-Fi interfaces are visible only inside that second stack (`SOCK=/dev/d_ugzzf ifconfig -a`, read only). The factory runs `dhcpd` on `wlan1` (the hotspot) and a DHCP client on `wlan0`. `/persistence/phone/ALPS_PartNo` held `6698` there. For us this means: whatever speaks to the phone over Wi-Fi has to use that second stack.

## The serial Bluetooth channel: a possible way

New on 2026-12-30. Read, not tried.

**What the Technisat project does.** [`kkrvch/mib-std2-wirelessbridge`](https://github.com/kkrvch/mib-std2-wirelessbridge) (MIT, read at `6fbdbb8`) brings wireless Android Auto to the MIB2 Standard by Technisat/Preh. According to its source it hooks into the radio's program that talks to the radio module and sends the module commands of its own:

| Number | Purpose according to the project's source |
|---|---|
| `0x6205` | set the service identifier (UUID) of the serial service for one slot; answered with a status. To restore, the project sets the factory identifier `0x1101`. |
| `0x6200` | send data over the serial channel |
| `0x6300` | receive data from the serial channel |
| `0x6302` | flow control |

It also evaluates messages that it describes as factory messages: `0x0401` (Bluetooth ready) as the starting point, `0x0402` (authorise), `0x0407` (connected), `0x0409` (disconnected) and `0x0309` (disconnect), each with a slot number ("instance"). The flow after that is the one wireless CarPlay needs as well: connection over Bluetooth, the Wi-Fi data of the factory hotspot sent to the phone over the serial channel, the phone joins the hotspot, the session runs over Wi-Fi. The cable keeps priority there; name and password of the hotspot are only read.

**What we checked in our firmware.**

- The Delphi driver `lib/devnp-ugzzf-dra74x.so` contains a table of number and name. It holds exactly these numbers with a matching meaning: `0x0401` `BT_APPL_APP_INIT`, `0x0402` `BT_APPL_AUTHORISE`, `0x0407` `BT_APPL_DEVICE_CONNECT`, `0x0409` and `0x0309` `BT_APPL_DEVICE_DISCONNECT`. The data channels there follow the same pattern as the project's commands: `0x7001` send and `0x7101` receive for DUN, `0x9001` and `0x9101` for PAN. So both radios speak the same language with the module.
- Commands with `0x62…` or `0x63…` are **not** in our driver's table. The driver names only what the factory software uses.
- The module's software is part of the firmware package (`ALPS_BT`, the same file for all three variants 17268, 17263 and 17262). Its text contains a serial service with **two slots**: "SPP Server 1" and "SPP Server 2", and settings kept twice (`spp_instance_select`, `spp_instance_select1`).
- The Technisat project does not name the maker of the module. That Technisat units have a UGZZF module too comes from the post about the module swap linked above.

**Report from the community (2026-12-30, not verified by us).** On a Delphi radio with the Wi-Fi module UGZZF-1 and the module software revision "D409" the module accepts the command `0x6205`, it has two serial slots, and the second serial channel was opened on real hardware. Hints from there:

- Pay attention to the order at switch-on (`0x030F`, `BT_APPL_SERVICE_CONFIG` in our driver).
- Read the mask of the enabled serial slots with `0x0201` (`BT_APPL_READ_CONFIGURATION`); it should be `0x03`.
- Set the service identifier first, then request the connection: `0x0307` requests, `0x0407` confirms.
- For sending also mind `0x6301` (transmission complete) and `0x6302` (flow control).
- Timing matters, especially while Bluetooth starts.

Thanks to @selfdestr0yer for this contribution.

**Which module software does my radio have?** Our firmware package P0879D ships the file `20170328_UGZZF_X1A1A_C300.mot` for the module (version 2300 in the package list, bootloader 1211). The revision "D409" occurs nowhere in our package; so it belongs to a different software level. At start `PhoneServer` asks the module for part number and version ("ALPS PartNo=… AppVer=…") and does not switch Bluetooth on if the version does not fit. On the radio the revision can be read: in that message in the `PhoneServer` log, in `/persistence/ver/ALPS_BT` (the update writes its version note there) and in `/persistence/phone/ALPS_PartNo`. Which revision runs in our test radio has not been read yet.

**What is not proven.**

- Whether the module with revision C300 from our package accepts the commands `0x6200`, `0x6205`, `0x6300`, `0x6301` and `0x6302` the way revision D409 does according to the report. A search for the numbers in the module software gave nothing usable (only chance hits in program code and text); that proves neither one nor the other.
- Where our `PhoneServer` sends commands to the module and receives messages. The library the Technisat project hooks into does not exist in that form on Delphi; we have to find the place ourselves.
- Whether the iPhone accepts the serial service with the identifier for iPhone accessories the way an Android phone accepts its own.

## How the factory software handles two phones – and our rule for building

Read from the texts of `bin/PhoneServer`:

- The radio keeps a **main phone** ("prio") and a **second phone** ("associate") and can swap the roles.
- Each phone gets a slot of its own in the module (`CON_GetFreeHFPInstance`, status `hfp1` and `hfp2`), and the services are switched on per slot ("enabling ALPS services … instance …").
- Whether a radio handles a second phone depends on the coding (`PS_DiagPers_isSupport2ndPhone`). Whether one phone may displace another is decided by the factory software (`CON_IsReplaceAllowed`).

Our rule for building follows from that:

- **No side path around the factory software.** The iPhone is handled like a factory phone: pairing, role and slot come from the factory software, the hotspot is the factory one.
- **Detect at start instead of hard-wiring:** Wi-Fi module present, Wi-Fi coded, second phone coded, revision of the module software. If something does not fit, the radio stays as from the factory.
- For the iPhone part the place is already provided: `mm-ipod` loads its connection as a library of its own (`ipod-transport-<name>.so`; only the two for USB are shipped), and `cfg/iap2.cfg` has a `[bluetooth]` section that today only reports the Bluetooth status.

## What is missing or open

1. **Serial Bluetooth connection for the iPhone (the core question).**
   - The driver names 66 Bluetooth message names of the module (`BT_APPL_…`). Among them, data channels exist only for dial-up networking (DUN) and the Bluetooth network (PAN).
   - `PhoneServer` names these services of the module: A2DP, AVRCP, HFP, PBAP, SyncML, MAP, OPP, BIP, PAN and a serial service (SPP) that is assigned to the phone book and the messages there.
   - In no program of the firmware did we find a hint of a serial Bluetooth connection to the iPhone (no RFCOMM, no service identifier of Apple). The name `BluetoothiAP2Link` occurs in the CarPlay program and in the iPhone driver, but only in a list of Bluetooth profile names. For the iPhone driver only the USB connections are shipped (`ipod-transport-usbdevice.so`, `ipod-transport-usbhost.so`).
   - Open: does the module of our radio accept the commands with which the Technisat project sets the service identifier and passes data on (see "The serial Bluetooth channel")? Without that, the way through the radio itself is closed.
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
| 2 | Clear up Bluetooth. At the desk: find the place in `PhoneServer` where commands go to the module, and trace the way of the second phone completely. On the radio: read the messages between radio and module; then, as a first probe, only the command `0x6205` with the factory identifier, and read the answer | yes or no: does the module know the command, is there a serial connection with a service identifier of its own |
| 3 | If yes: sign-in of the iPhone over Bluetooth with the radio's Apple chip | the iPhone offers wireless CarPlay |
| 4 | Hand over the Wi-Fi data, find the iPhone in the network, CarPlay program over Wi-Fi, firewall | main picture over Wi-Fi |
| 5 | Cluster map and arrows over Wi-Fi, frame rate | map in the cluster without a cable |
| 6 | Switch in the menu, uninstall, tests | can be switched off and removed without leftovers |

If stage 2 turns out negative, the remaining way without a cable is a wireless adapter at the USB port; we would then check whether our cluster map arrives through an adapter with adapted firmware.

## For early testers (alpha track)

There is **no alpha build yet**: no part of this package does anything over Wi-Fi today. What is open to everyone now:

- **Read-only checks on your own radio** (they change nothing): `cat /persistence/phone/ALPS_PartNo` and `SOCK=/dev/d_ugzzf ifconfig -a` in a shell on the radio, together with the radio's part number and software version. Please leave out MAC addresses and serial numbers when you post the result.
- **Say that you want to test:** write in [issue 8](https://github.com/Matze89x/mst2d-carplay-aid/issues/8) with radio, software version and cluster.

How a first alpha will look when it comes: an **optional part of the build**, not in the normal package, off unless it is switched on, removed completely by the uninstall, and marked as alpha here and in the changelog. Its first step is only the probe of stage 2 (one command to the module, read the answer). It comes after the cable picture is stable in cars, not before.

## Rules for this work

- CarPlay by cable stays unchanged and has priority.
- Android Auto stays as from the factory.
- Hands-free, phone book and music over Bluetooth must not suffer.
- Off from the factory, can be switched off on its own, completely removable by the uninstall.
- No foreign code without a fitting licence; knowledge from other projects is named with its source.
- The factory paths are rebuilt, not bypassed: the iPhone is handled like a factory phone.
- Every MST2 with Wi-Fi is to be considered: detect at start what the radio can do; otherwise everything stays as from the factory.

## Where help is most useful

- Anyone who knows the interface of the ALPS module (UGZZF) or has documents about it.
- Anyone who has read the module software revision on a Delphi MST2 (C300, D409 or another) and knows whether the module accepts the commands `0x6200`, `0x6205` and `0x6300` with it.
- Anyone who can name, for a Delphi MST2, the equipment (with or without navigation) together with the "contains FCC ID" line of the type label or the module identifier.
- Anyone who has measured the hotspot throughput on a Delphi MST2.
- Anyone who runs a wireless adapter with a cluster map on a Delphi MST2: which model, which firmware, how smooth.

---

<a id="deutsch"></a>

# CarPlay ohne Kabel (WLAN) – Stand der Planung

**Stand 2026-12-30. Das ist ein Plan, kein Bauteil.** Im Paket ist nichts davon enthalten, und nichts davon ist an einem Radio gelaufen. Wir wollen CarPlay ohne Kabel für das Delphi-Radio `MST2_EU_VW_P0879D` ausdrücklich angehen, aber erst, wenn Kartenbild und Pfeile über das Kabel im Auto stabil laufen. Bis dahin sammeln wir hier, was wir wissen, was fehlt und in welcher Reihenfolge wir vorgehen.

Wer etwas beitragen kann (siehe „Wo Hilfe am meisten nützt"): bitte ein Issue aufmachen.

## Kurzfassung

- Für das Delphi-Radio haben wir auf GitHub **kein fertiges CarPlay ohne Kabel** gefunden.
- Auf anderen Radios gibt es das schon: über das eigene WLAN und Bluetooth des Radios, ohne Zusatzgerät. Das zeigt, dass der Weg grundsätzlich geht, auch auf 2,4 GHz.
- Unsere Firmware bringt mehr mit als erwartet: WLAN-Hotspot, WLAN-Menü, die Netzdienste und im iPhone-Treiber sogar die Meldungen für CarPlay ohne Kabel.
- **Nicht jedes Radio hat WLAN.** Das Funkmodul gibt es mit und ohne WLAN; als Faustregel hat es das Radio mit Werksnavigation (Discover Media), das ohne (Composition Media) nicht. Wie man es erkennt, steht unter „Hat mein Radio WLAN?".
- Die Kernfrage ist **Bluetooth**: Das iPhone meldet sich für CarPlay ohne Kabel zuerst über eine serielle Bluetooth-Verbindung am Radio an. **Dafür gibt es jetzt einen möglichen Weg** (neu am 2026-12-30): Ein Projekt für das Technisat-Schwesterradio benutzt genau so einen seriellen Kanal über eigene Befehle an das Funkmodul, und unser Delphi-Treiber benutzt für die Meldungen des Werks dieselben Nummern. Aus der Community liegt ein Bericht vor, dass es an einem Delphi-Radio mit einem anderen Stand der Modul-Software geht; für den Stand aus unserem Paket ist es noch nicht bewiesen. Siehe „Der serielle Bluetooth-Kanal“.

## Was es auf GitHub gibt

Stand der Suche: 2026-12-29, in Repositories, Issues und Quelltext. Die Angaben zu fremden Projekten stammen aus deren eigenen Beschreibungen; wir haben keines davon ausprobiert.

| Projekt | Was es macht | Für welches Radio | Lizenz | Bedeutung für uns |
|---|---|---|---|---|
| [`kkrvch/mib-std2-wirelessbridge`](https://github.com/kkrvch/mib-std2-wirelessbridge) | Android Auto ohne Kabel über Hotspot und Bluetooth des Radios | MIB2 Standard von Technisat/Preh (Firmware mit `T` am Ende) | MIT | Kein CarPlay, und Delphi ist dort laut Autor (Issue 15) nicht vorgesehen. Für uns trotzdem das wichtigste Projekt: Es zeigt, wie man dem Funkmodul einen seriellen Bluetooth-Kanal mit eigener Dienstkennung abverlangt (siehe „Der serielle Bluetooth-Kanal“). |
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
- **An einem laufenden Radio gesehen** (P0879D, Discover Media, Werks-Hotspot läuft; Bericht von @Hates1209 in [Issue 8](https://github.com/Matze89x/mst2d-carplay-aid/issues/8)): Das Netz des Moduls läuft in einem **eigenen Netzwerk-Stapel**, gestartet als `io-pkt-v6-hc ... prefix=/dev/d_ugzzf`. Ein einfaches `ifconfig -a` zeigt deshalb nur `lo0` und `en0`; die WLAN-Schnittstellen sieht man nur in diesem zweiten Stapel (`SOCK=/dev/d_ugzzf ifconfig -a`, nur lesen). Das Werk betreibt `dhcpd` auf `wlan1` (der Hotspot) und einen DHCP-Client auf `wlan0`. In `/persistence/phone/ALPS_PartNo` stand dort `6698`. Für uns heißt das: Was über WLAN mit dem Telefon spricht, muss diesen zweiten Stapel benutzen.

## Der serielle Bluetooth-Kanal: ein möglicher Weg

Neu am 2026-12-30. Gelesen, nicht ausprobiert.

**Was das Technisat-Projekt macht.** [`kkrvch/mib-std2-wirelessbridge`](https://github.com/kkrvch/mib-std2-wirelessbridge) (MIT, gelesen im Stand `6fbdbb8`) bringt Android Auto ohne Kabel auf das MIB2 Standard von Technisat/Preh. Laut seinem Quelltext hängt es sich in das Programm des Radios ein, das mit dem Funkmodul spricht, und schickt dem Modul eigene Befehle:

| Nummer | Zweck laut Quelltext des Projekts |
|---|---|
| `0x6205` | Dienstkennung (UUID) des seriellen Dienstes für einen Platz setzen; Antwort mit Status. Zum Zurückstellen setzt das Projekt die Werkskennung `0x1101`. |
| `0x6200` | Daten über den seriellen Kanal senden |
| `0x6300` | Daten vom seriellen Kanal empfangen |
| `0x6302` | Flusskontrolle |

Dazu wertet es Meldungen aus, die es als Meldungen des Werks beschreibt: `0x0401` (Bluetooth bereit) als Startpunkt, `0x0402` (Freigabe), `0x0407` (verbunden), `0x0409` (getrennt) und `0x0309` (trennen), jeweils mit einer Platznummer („instance“). Der Ablauf danach ist der, den auch CarPlay ohne Kabel braucht: Verbindung über Bluetooth, die WLAN-Daten des Werks-Hotspots über den seriellen Kanal an das Telefon, das Telefon tritt dem Hotspot bei, die Sitzung läuft über WLAN. Das Kabel behält dort Vorrang; Name und Passwort des Hotspots werden nur gelesen.

**Was wir in unserer Firmware dazu nachgeprüft haben.**

- Der Delphi-Treiber `lib/devnp-ugzzf-dra74x.so` enthält eine Tabelle aus Nummer und Name. Darin stehen genau diese Nummern mit passender Bedeutung: `0x0401` `BT_APPL_APP_INIT`, `0x0402` `BT_APPL_AUTHORISE`, `0x0407` `BT_APPL_DEVICE_CONNECT`, `0x0409` und `0x0309` `BT_APPL_DEVICE_DISCONNECT`. Die Datenkanäle dort folgen demselben Muster wie die Befehle des Projekts: `0x7001` senden und `0x7101` empfangen für DUN, `0x9001` und `0x9101` für PAN. Beide Radios sprechen also dieselbe Sprache mit dem Modul.
- Befehle mit `0x62…` oder `0x63…` stehen in der Tabelle unseres Treibers **nicht**. Der Treiber nennt nur, was das Werk benutzt.
- Die Software des Moduls liegt dem Firmwarepaket bei (`ALPS_BT`, für alle drei Varianten 17268, 17263 und 17262 dieselbe Datei). In ihrem Text steht ein serieller Dienst mit **zwei Plätzen**: „SPP Server 1“ und „SPP Server 2“, dazu doppelt geführte Einstellungen (`spp_instance_select`, `spp_instance_select1`).
- Das Technisat-Projekt nennt den Hersteller des Moduls nicht. Dass auch Technisat-Geräte ein UGZZF-Modul haben, stammt aus dem oben verlinkten Beitrag zum Modultausch.

**Bericht aus der Community (2026-12-30, von uns nicht geprüft).** An einem Delphi-Radio mit dem WLAN-Modul UGZZF-1 und dem Modul-Softwarestand „D409“ nimmt das Modul den Befehl `0x6205` an, es hat zwei serielle Plätze, und der zweite serielle Kanal wurde am echten Gerät geöffnet. Hinweise von dort:

- Auf die Reihenfolge beim Einschalten achten (`0x030F`, in unserem Treiber `BT_APPL_SERVICE_CONFIG`).
- Mit `0x0201` (`BT_APPL_READ_CONFIGURATION`) die Maske der eingeschalteten seriellen Plätze lesen; sie soll `0x03` sein.
- Erst die Dienstkennung setzen, dann die Verbindung anfragen: `0x0307` fragt an, `0x0407` bestätigt.
- Beim Senden auch `0x6301` (Senden abgeschlossen) und `0x6302` (Flusskontrolle) beachten.
- Die Zeitabstände zählen, besonders beim Start von Bluetooth.

Danke an @selfdestr0yer für diesen Beitrag.

**Welche Modul-Software hat mein Radio?** Unser Firmwarepaket P0879D liefert für das Modul die Datei `20170328_UGZZF_X1A1A_C300.mot` (in der Paketliste Version 2300, Bootloader 1211). Der Stand „D409“ kommt in unserem Paket nirgends vor; er gehört also zu einem anderen Softwarestand. `PhoneServer` fragt das Modul beim Start nach Teilenummer und Version („ALPS PartNo=… AppVer=…“) und schaltet Bluetooth bei unpassender Version nicht ein. Am Radio lässt sich der Stand lesen: in dieser Meldung im Protokoll von `PhoneServer`, in `/persistence/ver/ALPS_BT` (dorthin schreibt das Update seine Versionsangabe) und in `/persistence/phone/ALPS_PartNo`. Welcher Stand in unserem Testradio läuft, haben wir noch nicht gelesen.

**Was nicht bewiesen ist.**

- Ob das Modul mit dem Stand C300 aus unserem Paket die Befehle `0x6200`, `0x6205`, `0x6300`, `0x6301` und `0x6302` ebenso annimmt wie laut Bericht der Stand D409. Eine Suche nach den Nummern in der Modul-Software ergab nichts Verwertbares (nur Zufallstreffer in Programmcode und Text); das beweist weder das eine noch das andere.
- Wo unser `PhoneServer` Befehle an das Modul abschickt und Meldungen empfängt. Die Bibliothek, in die sich das Technisat-Projekt einhängt, gibt es bei Delphi so nicht; die Stelle müssen wir selbst finden.
- Ob das iPhone den seriellen Dienst mit der Kennung für iPhone-Zubehör so annimmt wie ein Android-Telefon den seinen.

## Wie das Werk zwei Telefone führt – und unsere Bauregel

Aus den Texten von `bin/PhoneServer` gelesen:

- Das Radio führt ein **Haupttelefon** („prio“) und ein **Zweittelefon** („associate“) und kann die Rollen tauschen.
- Jedes Telefon bekommt einen eigenen Platz im Modul (`CON_GetFreeHFPInstance`, Status `hfp1` und `hfp2`), und die Dienste werden je Platz eingeschaltet („enabling ALPS services … instance …“).
- Ob ein Radio ein zweites Telefon führt, hängt an der Codierung (`PS_DiagPers_isSupport2ndPhone`). Ob ein Telefon ein anderes verdrängen darf, entscheidet das Werk (`CON_IsReplaceAllowed`).

Daraus folgt unsere Regel für den Bau:

- **Kein Seitenweg am Werk vorbei.** Das iPhone wird wie ein Telefon des Werks geführt: Kopplung, Rolle und Platz kommen vom Werk, der Hotspot ist der des Werks.
- **Beim Start erkennen statt fest verdrahten:** WLAN-Modul vorhanden, WLAN codiert, zweites Telefon codiert, Stand der Modul-Software. Passt etwas nicht, bleibt das Radio wie ab Werk.
- Für den iPhone-Teil ist der Platz schon vorgesehen: `mm-ipod` lädt seinen Anschluss als eigene Bibliothek (`ipod-transport-<name>.so`; beigelegt sind nur die beiden für USB), und `cfg/iap2.cfg` hat einen Abschnitt `[bluetooth]`, der heute nur den Bluetooth-Status meldet.

## Was fehlt oder offen ist

1. **Serielle Bluetooth-Verbindung für das iPhone (die Kernfrage).**
   - Der Treiber nennt 66 Nachrichtennamen des Moduls für Bluetooth (`BT_APPL_…`). Datenkanäle gibt es darunter nur für die Internet-Einwahl (DUN) und das Bluetooth-Netz (PAN).
   - `PhoneServer` nennt als Dienste des Moduls: A2DP, AVRCP, HFP, PBAP, SyncML, MAP, OPP, BIP, PAN und einen seriellen Dienst (SPP), der dort dem Telefonbuch und den Nachrichten zugeordnet ist.
   - In keinem Programm der Firmware haben wir einen Hinweis auf eine serielle Bluetooth-Verbindung zum iPhone gefunden (kein RFCOMM, keine Dienstkennung von Apple). Der Name `BluetoothiAP2Link` kommt im CarPlay-Programm und im iPhone-Treiber vor, aber nur in einer Liste von Bluetooth-Profilnamen. Für den iPhone-Treiber liegen nur die USB-Anschlüsse bei (`ipod-transport-usbdevice.so`, `ipod-transport-usbhost.so`).
   - Offen: Nimmt das Modul unseres Radios die Befehle an, mit denen das Technisat-Projekt die Dienstkennung setzt und Daten durchreicht (siehe „Der serielle Bluetooth-Kanal“)? Ohne das ist der Weg über das Radio selbst geschlossen.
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
| 2 | Bluetooth klären. Am Schreibtisch: die Stelle in `PhoneServer` finden, an der Befehle an das Modul gehen, und den Weg des Zweittelefons vollständig nachzeichnen. Am Radio: Nachrichten zwischen Radio und Modul mitlesen; dann als erste Probe nur der Befehl `0x6205` mit der Werkskennung, und die Antwort lesen | ja oder nein: kennt das Modul den Befehl, gibt es eine serielle Verbindung mit eigener Dienstkennung |
| 3 | Bei ja: Anmeldung des iPhones über Bluetooth mit dem Apple-Baustein des Radios | iPhone bietet CarPlay ohne Kabel an |
| 4 | WLAN-Daten übergeben, iPhone im Netz finden, CarPlay-Programm über WLAN, Firewall | Hauptbild über WLAN |
| 5 | Kombi-Karte und Pfeile über WLAN, Bildrate | Karte im Kombi ohne Kabel |
| 6 | Schalter im Menü, Deinstallation, Tests | abschaltbar, rückstandsfrei entfernbar |

Fällt Stufe 2 negativ aus, bleibt als Weg ohne Kabel ein Funk-Adapter am USB-Anschluss; dann prüfen wir, ob unsere Kombi-Karte über einen Adapter mit angepasster Firmware ankommt.

## Für frühe Tester (Alpha-Spur)

Es gibt **noch keinen Alpha-Bau**: Kein Teil dieses Pakets tut heute etwas über WLAN. Was schon jetzt jedem offen steht:

- **Nur-Lese-Prüfungen am eigenen Radio** (sie ändern nichts): `cat /persistence/phone/ALPS_PartNo` und `SOCK=/dev/d_ugzzf ifconfig -a` in einer Shell auf dem Radio, dazu Teilenummer und Softwarestand des Radios. MAC-Adressen und Seriennummern beim Posten bitte weglassen.
- **Sagen, dass man testen möchte:** in [Issue 8](https://github.com/Matze89x/mst2d-carplay-aid/issues/8) schreiben, mit Radio, Softwarestand und Kombi.

So wird ein erster Alpha-Stand aussehen, wenn er kommt: ein **wählbarer Teil des Baus**, nicht im normalen Paket, aus, solange er nicht eingeschaltet wird, von der Deinstallation vollständig entfernt und hier und im Changelog als Alpha gekennzeichnet. Sein erster Schritt ist nur die Probe aus Stufe 2 (ein Befehl an das Modul, Antwort lesen). Er kommt, wenn das Bild über das Kabel in Autos stabil läuft, nicht vorher.

## Regeln für dieses Vorhaben

- CarPlay über Kabel bleibt unverändert und hat Vorrang.
- Android Auto bleibt wie ab Werk.
- Freisprechen, Telefonbuch und Musik über Bluetooth dürfen nicht leiden.
- Ab Werk ausgeschaltet, einzeln abschaltbar, mit der Deinstallation vollständig entfernbar.
- Kein fremder Code ohne passende Lizenz; Wissen aus fremden Projekten wird mit Quelle genannt.
- Die Wege des Werks werden nachgebaut, nicht umgangen: Das iPhone wird geführt wie ein Telefon des Werks.
- Jedes MST2 mit WLAN soll bedacht sein: beim Start erkennen, was das Radio kann; sonst bleibt alles wie ab Werk.

## Wo Hilfe am meisten nützt

- Wer die Schnittstelle des ALPS-Moduls (UGZZF) kennt oder Unterlagen dazu hat.
- Wer an einem Delphi-MST2 den Stand der Modul-Software gelesen hat (C300, D409 oder ein anderer) und weiß, ob das Modul damit die Befehle `0x6200`, `0x6205` und `0x6300` annimmt.
- Wer von einem Delphi-MST2 die Ausstattung (mit oder ohne Navigation) zusammen mit der Zeile „contains FCC ID" vom Typschild oder der Modul-Kennung nennen kann.
- Wer an einem Delphi-MST2 den Durchsatz des Hotspots gemessen hat.
- Wer einen Funk-Adapter mit Kombi-Karte an einem Delphi-MST2 betreibt: welches Modell, welche Firmware, wie flüssig.
