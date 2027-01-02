# MST2 CarPlay AID for Delphi

CarPlay map and route guidance in the instrument cluster (Active Info Display) of Delphi MST2 radios, EU.

**Deutsche Fassung: [weiter unten](#deutsch).**

> [!IMPORTANT]
> **Only for the radio software `MST2_EU_VW_P0879D` (MU 0879) and, from beta.40, `MST2_EU_VW_P0883D` (MU 0883)** (EU, variant `STD2Nav_EU_VW`, radio **3Q0 035 864 C**, Delphi MST2 with navigation, "Discover Media").
> The installer checks the files of the radio and refuses every other unit without changing anything.
> For US units use the original: <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>

> [!TIP]
> **New: 0.5.2 Public Beta.** The menu moved to where it belongs (Menu > App-Connect > Settings > "CarPlay settings", drawn with the radio's own
> rows), the map view "Automatic" is the delivered setting, and the cluster gets arrow, street, remaining distance and arrival on every drive
> with turn data. **From 0.5.0 and 0.5.1 it updates in place with card 1; an older version (up to beta.51) must be uninstalled first.**
> **First report from a car (2027-01-02, 12.3 inch cluster, photos from a tester):** 0.5.2 is installed and runs - the row "CarPlay settings" stands in the App-Connect settings and its pages open, the map is in the cluster, the line above the map shows remaining distance, street and arrival, the dial shows arrow and street, title, artist and cover are shown. Seen there and to be corrected: several row names are cut off, the headings are hard to read, and after the installation the radio's own green picture stayed instead of ours. Drives, the update path and the second software train have no report yet. If something does not work, uninstall it with card 2 and install
> [0.5.1 Public Beta](https://github.com/Matze89x/mst2d-carplay-aid/releases/tag/v0.5.1), which stays available. Details: [`CHANGELOG.md`](CHANGELOG.md), [`docs/UPDATE.md`](docs/UPDATE.md).
> 0.5.0 is confirmed in cars. **0.5.1 runs in a car: the update from 0.5.0 with card 1 was done on a radio with `P0879D` and the 12.3 inch cluster** ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258); map, arrows, title and cover checked with the car standing, drive report to follow). A new installation of 0.5.1 and its uninstaller have no report from a car yet; they were rehearsed on a computer with the real packages.

> [!CAUTION]
> **Beta.** The project changes startup files of the radio and can cause a boot loop. Use it only with stable power, a working root shell,
> verified backups and a recovery method you have tried before. At your own risk, private use only.
> **If something goes wrong we need the logs.** Do not delete anything; send the whole log folder with a short description
> (no names of paired devices, no VIN, no serial numbers).

> **Map dark in the cluster but light on the radio?** Look at CarPlay's own appearance setting first (Settings app on the CarPlay screen → Appearance). Reported from one car with logs ([issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11#issuecomment-8306314989)): with **Always Dark** the phone keeps the map for the cluster dark whatever the car says, while the map on the radio still follows the lights; with **Automatic** both follow. The radio sends the car's day/night value and the phone accepts it in both cases - the phone decides.

## What it does

- Shows the **CarPlay map** (Apple Maps and other CarPlay navigation apps) in the map window of the digital cockpit.
- Shows the **factory turn arrows, remaining distance, street and arrival time** in the cluster, fed by the iPhone's route guidance.
- Shows **title, artist and album** of CarPlay in the cluster instead of "Apple CarPlay".
- Adds a small settings menu in the radio (tile "CarPlay AID").
- On `main`, not yet in the download (work state 0.5.2.3): **display scaling of the radio's own screen** in five steps, so more fits on it. **This works only with iOS 26 or later;** iOS 18 and earlier ignore it. Not tested in a car with this package yet.
- **Zoom with the steering wheel keys** depends on the map app on the phone: Apple Maps and Google Maps zoom, Waze does not react to the command. Through a wireless adapter the command may not reach the phone (one report).
- CarPlay by cable only. Android Auto and everything else stay as from the factory.

## Where we stand (2027-01-02, 0.5.2 Public Beta)

**0.5.2 Public Beta is the newest download.** It holds 22 steps since 0.5.1; the full list is in the [changelog](CHANGELOG.md). A radio with 0.5.0 or 0.5.1 is updated in place by card 1 of 0.5.2: nothing is uninstalled, the settings stay, the backup of the original files is not touched. 0.5.2 was rehearsed on a computer with the real packages for both software trains (new installation, update from the released 0.5.0 and 0.5.1, uninstall, the way back to 0.5.1). **First report from a car (2027-01-02, 12.3 inch cluster, photos from a tester):** 0.5.2 is installed and runs - the row "CarPlay settings" stands in the App-Connect settings and its pages open, the map is in the cluster, the line above the map shows remaining distance, street and arrival, the dial shows arrow and street, title, artist and cover are shown. Seen there and to be corrected: several row names are cut off, the headings are hard to read, and after the installation the radio's own green picture stayed instead of ours. Drives, the update path and the second software train have no report yet. **0.5.1 Public Beta is the version that runs in cars** and stays available; the way back is: card 2 of 0.5.2, then card 1 of 0.5.1. 1.0.0 is kept for the release that is stable in cars. The last version of the earlier line stays available for building yourself as tag [`v0.1.0-beta.51`](https://github.com/Matze89x/mst2d-carplay-aid/tree/v0.1.0-beta.51). **A drive with 0.5.1 is reported from one car (2027-01-02, 12.3 inch cluster, [report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8305643373)):** the map colours follow the car's lights in Apple Maps, Google Maps and Waze, also while driving with automatic headlights; the steering wheel zoom works in Apple Maps and Google Maps (not in Waze); holding OK changes the map view; no stutter, and the logs show no lost picture.

**Thank you** to the more than 20 testers who helped, here in the issues and in the Telegram group. Their drives, photos and log folders are what the corrections of 0.5.1 and 0.5.2 are made of.

**Download:** the ready package (two SD cards, instructions) is on the [releases page](https://github.com/Matze89x/mst2d-carplay-aid/releases). **The next version comes only when reports from cars give clear findings.** Please report in the issues, with the log folder, photos and your menu settings. Contributions are taken in as pull requests (see Support).

**Confirmed in a car (2027-01-01, the base 0.5.0):** 0.5.0 from the releases page was installed on a radio with `MST2_EU_VW_P0879D` and ran on a drive: the installation went through without a fault, the arrows and the CarPlay map appear in the cluster, no crash of our parts ([report with logs](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)). So the new way of installing works on a real radio.

**Condition for a clean result:** the radio must be free of every earlier version before you install - no version up to beta.51 from here, no self-built or mixed package, no package of another project or person for the same function. Uninstall those first with their own uninstall card. On top of such remains the package can run with faults, and we do not work on such reports.

**Wireless adapters (USB sticks that make cable CarPlay wireless):** not promised, but reported to work: two testers report the map in the cluster through such an adapter, one of them (Carlinkit) only from 0.5.1 Public Beta on - with 0.5.0 the cluster stayed black there. One reports that the steering wheel keys do not zoom the map through his adapter. What happens inside an adapter is outside of what we can change; the iPhone on the cable directly is what we test. Wireless CarPlay built into the radio itself, without any adapter, is planned (see below); it is not built yet.

**Open points**

- Confirmed so far in two cars: the report above, and a second one with the 12.3 inch cluster after uninstalling beta.46 first ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8282767756)). **Photos are very welcome** with every report (cluster with the map, the settings pages of the menu); street and place names may be covered. The uninstaller of 0.5.0 has no report from a car yet. On the first connection after installing, the map came only after one ignition cycle; the cause is not recorded. Short gaps in the picture were seen at times. On red nothing is changed; please send the folder of the card.
- 12.3 inch cluster, day and night: two different reports. In one car (beta.46) the map stayed dark by day and the menu choices "Always light" / "Always dark" changed nothing. In another car with 0.5.0 the automatic change between day and night works ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8282767756)). One cause is corrected in 0.5.1 ("Automatic" kept the value of the moment of connection); why "Always light" changed nothing is not understood yet. A photo of the settings and the iOS version help.
- 12.3 inch cluster: the menu switch "Picture directly" does not work.
- `P0883D`: no report from a car yet. Our own package on the 10.25 inch cluster: no report yet.
- Long drives and many ignition cycles are not confirmed.
- Title, artist and cover art in the cluster are always on (0.5.2.12, no switches any more); the cover was seen in a car. The speed limit sign of the phone is no longer offered (0.5.2.9): the radio and the car show their own. The 24 new menu languages are not checked on a radio (text widths, fonts).
- The menu has many rows; some exist only to find faults ("Car directly (DSI)", "Picture directly", pictures per second; the colour test is already gone on `main`). They will be thinned out once reports show which are needed.
- **Wireless CarPlay (WLAN): planned, not built.** The radios with factory navigation carry the radio module with WLAN, and the firmware knows the messages for CarPlay without cable. Open is the first step: the iPhone must agree the WLAN data with the radio over a serial Bluetooth channel, and no free one is visible in the factory state. A report from the community says the module accepts a second such channel; this is not checked on our radio. It is taken up once picture and arrows by cable are stable in cars. Plan: [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md)
- Not built: vehicle data to the phone.
- The script that assembles the SD cards is not in the repository yet ([`sdcard/`](sdcard/README.md) holds the card scripts).

beta.51: fixes from three tester reports. The boot protection kept a mark after every drive that was first taken back and then confirmed; after nine drives the nine free short starts were used up for good, and a car that wakes its radio while charging could switch the parts off without any fault (issue 7). The search for the debug file could end too early in one case, and the log tool now names a crash of the navigation program. French menu texts corrected by a native speaker (issue 10). Details: [`docs/SCHUTZ.md`](docs/SCHUTZ.md). Checked on a computer only.

beta.50: the dark map by day on the 12.3 inch cluster is not solved. New to find the cause: the menu choice "Map colours: Car directly (DSI)" reads the day/night design of the car itself every 5 seconds (the value "Automatic" uses may be an old one and probably misses changes during the drive), and with the debug file the record now holds the value of the car, what was sent to the phone, its answers and the brightness of the picture it really sent. Checked on a computer only.

beta.49: new menu row "Upper edge of the map" (Automatic, or picture row 0 to 160 in steps of 20, in all 27 languages). Everybody can now move the phone's sign and displays out from under the header of the cluster; the row means the same place in every map view. Automatic changes nothing. Checked on a computer only.

beta.48: first report of beta.46 from a car with the 12.3 inch cluster (map, arrows, street and arrival time shown). After it, with the speed limit sign of the phone switched on, the visible area of that cluster starts below its two header lines, so that the sign is no longer half covered; without the sign nothing changes. Still open there: the menu choices "Always light" / "Always dark" had no effect. Checked on a computer only.

beta.47: the menu now has texts in 27 languages (24 new ones, among them French, Spanish, Italian, Portuguese, Dutch, Czech, Russian, Turkish); it follows the language of the radio. The translations are plain text files in `third_party/tetesh-mod-menu/texts`; corrections by native speakers are welcome. Arabic, Japanese and Chinese stay English. Checked on a computer only.

beta.46: the colours of the map in the cluster follow the day/night design of the car, as the factory map does (lights, light sensor, tunnels); no clock and no place are used any more. New choice in the menu, off unless chosen: the speed limit sign drawn by the phone. Checked on a computer only.

beta.45 protects the privacy of everybody who tests: a log folder no longer carries street names, the position of the car, the name of the phone or memory images of crashed programs, and lines shaped like a VIN are left out. **Please delete log folders and archives made with older versions, and older packages.** Details: [`CHANGELOG.md`](CHANGELOG.md) and [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md). Checked on a computer only.

beta.44: with the debug file on the card the video part now also records processor load, pictures per second and its own delay every two minutes, and the log tool reads logs saved from the menu. Nothing changes without the debug file. Details: [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md). Checked on a computer only.

beta.43: the boot protection counts a short start only when the radio left a crash file; a start that simply ended (charging, unlocking) is taken back. Details: [`docs/SCHUTZ.md`](docs/SCHUTZ.md). Checked on a computer only.

beta.42 changes only the installer: an installed beta.41 or later can be updated in place, and the uninstaller no longer depends on the installed version. The programs are those of beta.41. Checked on a computer only.

beta.41 changes the boot protection after a report from a car: a radio that is woken for a moment again and again while the car is parked could switch the mod off although nothing had crashed (assumed cause, the journal is still to come). Twelve such starts are allowed now instead of three. Not run in a car yet.

beta.40 carries the same libraries and decoder as beta.38 and beta.39; in the interface bundle one place of the menu is changed so that it also shows on `P0883D`. New: the package also installs on `P0883D` (checked on a computer only, no car report yet), and the SD cards show clearer screens.

| Car | Cluster | Version | Result |
|---|---|---|---|
| Passat B8 GTE 2017 | AID 1, 12.3 inch, `3G0 920 795 B` (HW 404, SW 2153) | beta.38, built by the tester from this source | **Map, factory arrows in every cluster view, street name, distance, arrival time, track title and cover work; 20 pictures/s run well** (reports by @Hates1209, [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8219848585)). Not working there: the map stays dark by day, "Picture directly". Open: after three hours parked the menu and the cluster map were gone until a reinstall (boot protection suspected, changed in beta.41). |
| Polo GTI 2019 | AID 2, 10.25 inch, `2G0 920 790 B` | fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid), based on beta.34 | Map in 13 drives, measured (see table below). Its changes are part of this package since beta.35/36. |
| Tiguan (project owner) | AID 1, 12.3 inch, `5NA 920 791 B` (HW 409, SW 3197) | beta.28 | Map shown, shaky (one freeze, one restart). beta.38 has not run there yet. |

What is **not** confirmed yet: long drives and many ignition cycles, our own package on the 10.25 inch cluster, anything on `P0883D`, beta.39 to beta.45 and beta.47 to beta.51 in any car. Known not to work on the 12.3 inch cluster: the menu switch "Picture directly", and the map stays dark by day.

## Thank you

This project lives from the people who test in their own cars and share what they find. The project owner cannot test in the Tiguan at any time at the moment, because the car is currently not on the road in his family. So nearly everything that is confirmed today comes from others:

- [@Hates1209](https://github.com/Hates1209): first car with map, factory arrows, distance and arrival time on the 12.3 inch cluster, own builds, test fixes.
- [@orzech1994](https://github.com/orzech1994): the fork for the 10.25 inch cluster, 13 measured drives, the decoder fixes that made the picture stable.
- [@costyn33l](https://github.com/costyn33l) and [tetesh](https://github.com/tetesh/mst2-delphi-mod): their projects for the same radio; tetesh's menu source is used here under its own licence.
- @selfdestr0yer: notes on the Bluetooth module for the wireless CarPlay plan.
- [`tehfalcon-vw`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps), [`cartellone99`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) and [`KleinDevEur`](https://github.com/KleinDevEur/mst2-eu-carplay-maps): the projects this one grew from.
- [@worth1g](https://github.com/worth1g), [@dudeku](https://github.com/dudeku), [@dennisb1](https://github.com/dennisb1) and everyone else who reported in the issues: installations, updates, drives, photos, settings and log folders with 0.5.0 and 0.5.1. Corrections such as the day/night rule and the card logger come straight from their data.
- [@remymod](https://github.com/remymod): the French texts of the menu.
- Everyone who tested privately and sent logs.

### Projects that inspired us, helped us or offered help

We read these projects, learned from them or got an answer from their authors. Thank you very much. Where nothing else is said, no code was taken over; the licences are respected.

| Project | What we owe it |
|---|---|
| [xPaiiN/mst2-carplay-vc](https://github.com/xPaiiN/mst2-carplay-vc) (MIT) | **The idea and the numbers of the display scaling of the radio's screen** (work state 0.5.2.3, **works only from iOS 26 on**, see its wiki page [Main Display](https://github.com/xPaiiN/mst2-carplay-vc/wiki/Main-Display)), and a very clear public description of song data, telephony, the parking view and wireless CarPlay on MST2. **The idea of putting a menu into the radio's own App-Connect settings page by using its hidden row** (work state 0.5.2.15, not tested in a car). |
| [tetesh/mst2-delphi-mod](https://github.com/tetesh/mst2-delphi-mod) | The settings menu (used in its own folder under its own licence) and much knowledge about the Delphi radio. |
| [costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC](https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC) | A project for the same radio; comparing with it led to fixes in the decoder memory and the guard. |
| [orzech1994/mst2d-carplay-aid](https://github.com/orzech1994/mst2d-carplay-aid) and [orzech1994/mib2-delphi-airplay](https://github.com/orzech1994/mib2-delphi-airplay) | The 10.25 inch cluster, measured drives, decoder fixes; study material for the wireless plan. |
| [luka-dev/mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi) | The model for route guidance in the cluster and for telling the phone which view the cluster shows. |
| [kkrvch/mib-std2-wirelessbridge](https://github.com/kkrvch/mib-std2-wirelessbridge) (MIT) | How the Bluetooth module is set up for wireless CarPlay on the sister unit; see [docs/WLAN-CARPLAY.md](docs/WLAN-CARPLAY.md). |
| [tomasz-twardzicki/MHI2-Carplay-Maps](https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps) | Ideas for settings and the steering wheel keys. |
| [`tehfalcon-vw`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps), [`cartellone99`](https://github.com/cartellone99/delphi-carplay-cluster-bridge), [`KleinDevEur`](https://github.com/KleinDevEur/mst2-eu-carplay-maps) | The projects this one grew from. |

Is your name or project missing here? Please tell us in an issue; it is an oversight, not intent.

If you test or find something, please open an issue. Every report helps everyone.

## Supported hardware

| Part | Part number | Note |
|---|---|---|
| Radio | **3Q0 035 864 C** | software `MST2_EU_VW_P0879D` (MU 0879) or `MST2_EU_VW_P0883D` (MU 0883, from beta.40, checked on a computer only). The installer goes by the files of the firmware, not by part numbers. |
| Cluster AID 1 (12.3 inch) | `5NA 920 791 B`, `3G0 920 795 B` | map window 800×480 |
| Cluster AID 2 (10.25 inch, "Digital Cockpit Pro") | `2G0 920 790 B` | map window 1010×376 |

**The cluster is recognised automatically.** The factory encoder of the radio is set up for the cluster the car is coded for: its input buffer has 576,000 bytes with AID 1 and 577,536 bytes with AID 2 (both measured in cars). With any other size the mod does nothing and the factory map stays.

**Not suitable:** every other software train (also other EU trains such as P0867D, P0890D, P0891D), US and China units, units without navigation, TechniSat/Preh units (train ends in `T`). **Not tested:** cluster `3G0 920 790 E` and other clusters.

### Important: a higher version number is NOT a newer software – and: stay on the version you have

Many people take the number as a running count. That is wrong. We compared the original update packages of three EU versions file by file (2026-12-30):

| Version | Built on (date stamped into the programs) | Interface (HMI) version | This mod |
|---|---|---|---|
| `P0891D` (MU 0891) | 19 July 2018 | H29.319.58 | does not install |
| `P0879D` (MU 0879) | **12 December 2019** | H29.319.115 | **supported**, driven in cars |
| `P0883D` (MU 0883) | **22 October 2021** | H29.319.120 | **supported from beta.40**, checked on a computer only |

- **`P0891D` is the oldest of the three, although its number is the highest.** `P0879D` is about 17 months newer, `P0883D` is the latest.
- The files inside the update packages carry the same dates. A car in this project had 0891 before and has 0879 now.
- **Order reported from the community (checked by us only for 0891 → 0879 → 0883):**
  `0842 → 0867 → 0870 → 0890 → 0891 → 0876 → 0879 → 0883`
  We do not have the packages of the other versions, so we cannot confirm their places. If you have one: unpack `EXTBIN_APPS.bin` and look at the file dates, or search a program such as `bin/CarPlay` for a text like `Dec 12 2019`. Reports are welcome in the [issues](https://github.com/Matze89x/mst2d-carplay-aid/issues).

**Our advice: do not change the version for this mod.**

- **You have 0879: stay on 0879.** Do not update to 0883.
- **You have 0883: stay on 0883.** Do not go back to 0879.
- **You have 0891 or another version:** this mod does not install there. `P0879D` is the version it has driven on.

Why not update from 0879 to 0883 – what we found when comparing the two packages (690 of 709 files are identical):

- Everything this mod uses is the same: the CarPlay, iPhone and route guidance parts are identical byte for byte, the six programs we hook or check differ only in the stamped build date, and all 19,400 classes of the interface have the same names and signatures. For CarPlay you gain nothing.
- What is really new in 0883: the Android Auto receiver library is rebuilt, update files are checked more strictly (a new signature check, which is why older unlock tools no longer work there), the interface is a slightly newer build (the image is 8 bytes larger), and the part named VIP in the package goes from version 1251 to 1266. We found no change list from the manufacturer.
- Every radio update is a risk and needs the unlock again afterwards. Before any update, uninstall this package with the second SD card first.

How far the mod could also serve `P0891D` is being looked at: most parts are identical, the navigation program differs. Nothing is built for it yet.

## How it works

```mermaid
flowchart LR
    phone["iPhone<br/>(CarPlay by cable)"]

    subgraph radio["Radio MST2_EU_VW_P0879D"]
        direction LR
        subgraph cp["Program CarPlay"]
            airplay["libmst2_eu_airplay.so<br/>reads the map stream (stream 111),<br/>offers the cluster's picture size,<br/>asks the phone for route guidance"]
        end
        subgraph nav["Program NavigationServer"]
            gate["libmst2_eu_video_gate.so<br/>takes the latest picture"]
            dec["mst2-eu-decoder<br/>(own program, H.264 decoder)"]
            enc["Factory encoder<br/>(input buffer)"]
            direct["Picture directly<br/>(menu switch, off by default)"]
        end
        subgraph ipod["Program mm-ipod"]
            relay["libmst2_eu_ipod.so<br/>decodes the route guidance messages"]
        end
        subgraph hmi["HMI (Java)"]
            bundle["mst2-eu-rgi-hmi.jar<br/>arrows, track text, menu"]
            navapi["Factory navigation display"]
        end
        most["Factory video stream<br/>over MOST"]
    end

    cluster["Cluster<br/>AID 1 or AID 2"]

    phone -- "map picture" --> airplay
    airplay -- "shared memory" --> gate
    gate --> dec --> enc --> most
    gate -. "same size as the cluster window" .-> direct -.-> most
    most -- "map window" --> cluster

    phone -- "route guidance" --> relay
    relay -- "state file" --> bundle --> navapi
    navapi -- "arrows, distance, street, arrival time" --> cluster

    phone -- "now playing" --> bundle
```

Solid lines are the default, the dotted line is the menu switch "Picture directly". Every step is explained in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

- The factory encoder, its timing and its stream stay the factory's. Without a fresh phone picture the factory map is left untouched.
- The H.264 decoder is FFmpeg (LGPL-2.1+). It is **not in this repository**; [`native/delphi-qnx/feed/README.md`](native/delphi-qnx/feed/README.md) describes the build. Anyone who passes on built packages must meet the LGPL obligations.
- Only four files of the radio are changed, each backed up twice first: `cfg/iap2.cfg`, `hmi/HMI/runHMI.sh`, `hmi/HMI/config/bundles.properties`, `/etc/procman_core.cfg`. Our own files live under `/extbin/apps/mst2-eu-carplay-maps`.
- A boot protection switches the mod off by itself when the radio does not stay up after a start ([`docs/SCHUTZ.md`](docs/SCHUTZ.md)).

**Frame rates measured in cars** ([issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), 10.25 inch cluster):

| Way | New pictures per second | Seen |
|---|---|---|
| Factory encoder (default) | 9.8 to 11.2 in three drives | no crash, longest gap 0.4 to 2.8 s |
| Picture directly | 14.6 to 15.3 | no gaps; not confirmed on the 12.3 inch cluster |

The factory encoder is called only about 12.6 times a second, so the default way cannot pass on more. Without an own choice both clusters are offered 12 pictures/s on this way; with "Picture directly" the 12.3 inch cluster gets 20 and the 10.25 inch cluster 15. (In 0.5.0 the 12.3 inch cluster is still offered 20 on both ways; `main` has 12 since 0.5.1.8, after measurements in two cars.)

**Debug data only on request:** the mod collects logs only when a file named `mst2-eu-debug` lies on the SD card. How they get onto the card (menu entry, tester card, or by hand): [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md).

## Requirements

1. A radio with exactly the software `MST2_EU_VW_P0879D` or `MST2_EU_VW_P0883D` and one of the clusters above.
2. A working root shell (serial console or Telnet). This project provides no unlock, no firmware and no signature bypass.
3. A FAT32 SD card that the radio can read **and write** (a second backup is stored there).
4. Stable power during installation and the first start.
5. A backup of the original software and a recovery method you have tried before.

## Build

Firmware is **not** included. You need the unpacked stock firmware of `MST2_EU_VW_P0879D` or `MST2_EU_VW_P0883D` (target file `targets/MST2_EU_VW_P0883D.json`; `apps.tmp` from `EXTBIN_APPS.bin`), the matching `STDF.bin` and a `MIBHMI.jar` converted from `MIBHMI.jxe`.

```sh
docker build -t mst2d-build:local tools/docker
docker run --rm -v "$PWD":/work -w /work mst2d-build:local sh -c '
  npm test &&
  cmake -S native/rgi   -B build/rgi   && cmake --build build/rgi   && ctest --test-dir build/rgi   &&
  cmake -S native/video -B build/video && cmake --build build/video && ctest --test-dir build/video &&
  sh native/delphi-qnx/build.sh && sh native/delphi-qnx/verify.sh'
```

HMI bundle (JDK 8, source level 1.3):

```sh
sh hmi/test.sh
sh hmi/build.sh /path/to/MIBHMI.jar
```

Check the firmware against the target description, then build the package:

```sh
node tools/analyze-firmware.cjs EXTBIN_APPS.bin report.json
node tools/verify-target.cjs report.json targets/MST2_EU_VW_P0879D.json
node tools/verify-static-bindings.cjs targets/MST2_EU_VW_P0879D.json /path/to/apps.tmp
node tools/build-stage.cjs targets/MST2_EU_VW_P0879D.json \
  /path/to/apps.tmp /path/to/STDF.bin native/delphi-qnx/build hmi/build/mst2-eu-rgi-hmi.jar /path/to/empty/output-dir
```

Rehearse the installer without a car (in the container, on a mock file tree):

```sh
sh tools/rehearse-install.sh <stage-dir> <apps.tmp> <procman_core.cfg> [<community-runHMI.sh> [<read-only-dir>]]
```

## Support: which reports we work on

- **We work on faults of our own packages:** the package from the [releases page](https://github.com/Matze89x/mst2d-carplay-aid/releases), or a build made with `native/delphi-qnx/build_all.sh` exactly as it is in this repository, on a supported radio (`P0879D`, `P0883D`), with the newest version.
- **We do not work on faults of other builds:** packages built in another way, with parts of another compiler mixed in, changed sources, forks, or older versions. Such a report is closed with a pointer to this section. This is no judgement on anybody's work; one person cannot follow every variant, and a fault that does not come from our package cannot be fixed in it.
- **We do not fix older versions.** A fix always comes as the next version.
- **You have an improvement?** Send it as a pull request against `main`, small and with the reason, so that it can be read, tested and built into the one package everybody uses. A changed build of your own with a fault report is not the way. From 0.5.0 on this is the way for everything: fixes, translations, support for further clusters or software versions. A pull request must build with the unchanged `build_all.sh`, pass the tests and carry no file of the radio.
- From beta.51 the last step of the build (`verify.sh`) refuses a video library that leaves the maths functions open. That mix passed the check before and crashed the navigation program in a car.
- If you do not want to build: from 0.5.0 Public Beta the package holds no file of the radio, so it is offered as a download on the [releases page](https://github.com/Matze89x/mst2d-carplay-aid/releases).
- A report needs: the version, the radio software, the cluster part number, and the log folder written with the file `mst2-eu-debug` on card 1.

## Install

1. Copy the package to the root of the card (`install.sh`, `uninstall.sh`, `tools.sh`, `stage.conf`, `mst2-eu-pkgtool`, `payload/`, `delta/`).
2. Log in as root and mount the card. Disconnect the iPhone.
3. Check first, this changes nothing:

   ```sh
   ksh /path/to/card/install.sh --check
   ```

4. If the check passes, install:

   ```sh
   ksh /path/to/card/install.sh
   ```

5. After "Installation completed successfully": remove the card and restart the radio **by hand**.
6. **First use:** at the first connection of the iPhone the package finds out once which cluster the car has (12.3 inch or 10.25 inch) and stores one digit for it in the radio. From the second connection on it starts with the right numbers at once, also after switching the car off. So if the map in the cluster is missing or has the wrong size the first time (expected with the 10.25 inch cluster, which starts with the numbers of the 12.3 inch one): unplug the iPhone, wait 10 seconds, plug it in again. Uninstalling removes the stored digit.

What the installer does for safety:

- It stops before any change when the card or `/persistence` is not writable, or when one radio file differs from the expected original (size and SHA-256).
- Every file it changes is backed up twice and compared: on the radio (`/extbin/apps/mst2-eu-carplay-maps-backup`) and on the card (`sd-backup/backup-<n>`).
- The changed files are made on the radio from the radio's own files by the program `mst2-eu-pkgtool` and checked by SHA-256 before they are written; the package holds no file of the radio.
- On any error it restores the originals by itself.
- The two startup files keep the length and CRC32 of the originals, because the radio checks them ([`docs/INTEGRITAET.md`](docs/INTEGRITAET.md)).
- A known community variant of `runHMI.sh` (NavIgnore) is kept.
- The first start after the installation is a trial run: if the radio does not stay up for 2 minutes, the mod switches itself off.

**Before any later software update of the radio: uninstall this package first.**

### Changing to a newer version of this package

- **Installed is a version up to beta.51 (line 0.1.0):** uninstall first, then install the current version. There is no update across the two lines; the installer changes nothing on such a radio.
- **Installed is 0.5.0 Public Beta or later:** run `install.sh` of the newer package. It recognises the installed version and updates in place: the new files are put next to the old ones, verified and then swapped; the backup of the original files on the radio is not touched; your settings stay; the next start is a trial run again. While the files are swapped, all parts are switched off, so a power cut leaves the radio running as from the factory until the update has been repeated.
- **The same version is installed already:** the installer checks every file and ends without changing anything.
- A package updates only from the versions it names (`UPDATE_FROM` in `stage.conf`). Every one of these jumps is rehearsed on a computer before a release. **The update 0.5.0 -> 0.5.1 is confirmed in one car** ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258)).
- **Card 2 (uninstall) fits every version from 0.5.0 on:** card 2 of 0.5.1 also removes an installed 0.5.0, and card 2 of 0.5.0 removes 0.5.1. This is a fixed rule for all later versions and is rehearsed with the real packages before every release ([`docs/UPDATE.md`](docs/UPDATE.md)).

## Uninstall / recover

```sh
ksh /path/to/card/uninstall.sh
```

The uninstaller restores the four original files, compares them, copies the backup to the card (`sd-backup/vor-deinstallation-<n>`) and removes everything of this project from the radio. Then it checks that nothing is left. It takes the originals from the backup on the radio (checked by SHA-256); if that backup is missing or wrong, it makes each original back from the changed file and checks it. It does not need the card the package was installed from. A version of the older line (up to beta.51) is best removed with its own package; the new uninstaller removes it too as long as the backup on the radio is intact. If the HMI does not start but the root shell works, run `uninstall.sh` first. Without a shell only your prepared recovery method remains.

## Documentation

| Topic | Page |
|---|---|
| Changes per version | [`CHANGELOG.md`](CHANGELOG.md) |
| How the parts fit together | [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) |
| Arrows, distance, arrival time in the cluster | [`docs/PFEILE.md`](docs/PFEILE.md) |
| Every menu row explained, the settings on the phone that matter | [`docs/EINSTELLUNGEN.md`](docs/EINSTELLUNGEN.md) |
| Where every statement of the phone appears (cluster or map), and the open work for arrows and distances | [`docs/SITUATIONEN.md`](docs/SITUATIONEN.md) |
| All switches, option files and state files | [`docs/SCHALTER.md`](docs/SCHALTER.md) |
| Boot protection | [`docs/SCHUTZ.md`](docs/SCHUTZ.md) |
| Reading the logs (`tools/diagnose.cjs`) | [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md) |
| Picture quality and frame rate | [`docs/BILDQUALITAET.md`](docs/BILDQUALITAET.md) |
| For testers | [`docs/TESTEN.md`](docs/TESTEN.md) |
| Checksums of the radio | [`docs/INTEGRITAET.md`](docs/INTEGRITAET.md), [`docs/FIRMWARE-ABGLEICH.md`](docs/FIRMWARE-ABGLEICH.md) |
| Related projects and sources | [`docs/QUELLEN.md`](docs/QUELLEN.md), [`docs/VERGLEICH_AANAV.md`](docs/VERGLEICH_AANAV.md) |
| Updating without uninstalling, and uninstalling any version (from beta.41) | [`docs/UPDATE.md`](docs/UPDATE.md) |
| Wireless CarPlay (plan only, nothing built) | [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md) |

## Outlook: wireless CarPlay

We want to take on wireless CarPlay for this radio as soon as the map and the arrows over the cable run stably in cars. Until then nothing is built for it. The plan and what is known so far: [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md).

## Origin, licence, what is not here

- Fork of [`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) (MIT), which builds on [`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) (MIT). Parts of the route guidance decoder came through [`KleinDevEur/mst2-eu-carplay-maps`](https://github.com/KleinDevEur/mst2-eu-carplay-maps) (MIT). Details: [`NOTICE`](NOTICE), [`docs/QUELLEN.md`](docs/QUELLEN.md).
- The source is under the [MIT License](LICENSE). **Exception:** [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/) is under **PolyForm Noncommercial 0.5.0** (Required Notice: Copyright (c) 2026 tetesh, https://github.com/tetesh); an HMI jar built with it may be used and passed on for noncommercial purposes only.
- Not in this repository: firmware, signing material, map data, vendor files, any unlock (also no files of community unlocks such as Congo/Duke or NavIgnore), vehicle or personal data. Contributions must not contain any of this either.
- Volkswagen, Audi, Apple, CarPlay and other trademarks belong to their owners. This is an independent community project.

---

<a id="deutsch"></a>

# MST2 CarPlay AID für Delphi

CarPlay-Karte und Zielführung im Kombiinstrument (Active Info Display) von Delphi-MST2-Radios, EU.

> [!IMPORTANT]
> **Nur für den Softwarestand `MST2_EU_VW_P0879D` (MU 0879) und, ab beta.40, `MST2_EU_VW_P0883D` (MU 0883)** (EU, Variante `STD2Nav_EU_VW`, Radio **3Q0 035 864 C**, Delphi-MST2 mit Navigation, „Discover Media").
> Der Installer prüft die Dateien des Radios und lehnt jedes andere Gerät ab, ohne etwas zu ändern.
> Für US-Geräte bitte das Original verwenden: <https://github.com/tehfalcon-vw/mst2-nar-carplay-maps>

> [!TIP]
> **Neu: 0.5.2 Public Beta.** Das Menü ist dorthin umgezogen, wo es hingehört (Menü > App-Connect > Einstellungen > „CarPlay Einstellungen“, mit den
> eigenen Zeilen des Radios gezeichnet), die Kartenansicht „Automatisch“ ist die ausgelieferte Einstellung, und das Kombi bekommt Pfeil, Straße,
> Restweg und Ankunft bei jeder Fahrt mit Abbiegedaten. **Von 0.5.0 und 0.5.1 aus aktualisiert Karte 1 an Ort und Stelle; eine ältere Version (bis beta.51)
> muss zuerst deinstalliert werden.** **Erster Bericht aus einem Auto (2027-01-02, 12,3-Zoll-Kombi, Fotos eines Testers):** 0.5.2 ist installiert und läuft – die Zeile „CarPlay Einstellungen“ steht in den App-Connect-Einstellungen und ihre Seiten öffnen sich, die Karte ist im Kombi, die Zeile über der Karte zeigt Restweg, Straße und Ankunft, das Rundinstrument zeigt Pfeil und Straße, Titel, Interpret und Cover werden gezeigt. Dort gesehen und zu korrigieren: Mehrere Zeilennamen sind abgeschnitten, die Überschriften sind schlecht lesbar, und nach der Installation blieb das grüne Bild des Radios statt unseres stehen. Zu Fahrten, zum Update-Weg und zum zweiten Software-Stand gibt es noch keinen Bericht. Geht etwas nicht, mit Karte 2
> deinstallieren und [0.5.1 Public Beta](https://github.com/Matze89x/mst2d-carplay-aid/releases/tag/v0.5.1) installieren, das erhalten bleibt. Einzelheiten: [`CHANGELOG.md`](CHANGELOG.md#deutsch), [`docs/UPDATE.md`](docs/UPDATE.md#deutsch).
> 0.5.0 ist in Autos bestätigt. **0.5.1 läuft in einem Auto: Das Update von 0.5.0 mit Karte 1 wurde auf einem Radio mit `P0879D` und 12,3-Zoll-Kombi gemacht** ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258); Karte, Pfeile, Titel und Cover im Stand geprüft, Fahrbericht folgt). Zu einer Neuinstallation von 0.5.1 und zu seinem Deinstaller gibt es noch keinen Bericht aus einem Auto; sie wurden am Rechner mit den echten Paketen geprobt.

> [!CAUTION]
> **Beta.** Das Projekt ändert Startdateien des Radios und kann eine Boot-Schleife auslösen. Nur mit stabiler Stromversorgung, funktionierendem Root-Zugang,
> geprüften Sicherungen und einem vorher erprobten Wiederherstellungsweg nutzen. Auf eigene Gefahr, nur privat.
> **Wenn etwas schiefgeht, brauchen wir die Protokolle.** Bitte nichts löschen; den ganzen Protokollordner mit einer kurzen Beschreibung schicken
> (ohne Namen gekoppelter Geräte, ohne Fahrgestell- und Seriennummern).

> **Karte im Kombi dunkel, im Radio aber hell?** Zuerst die eigene Darstellungs-Einstellung von CarPlay ansehen (Einstellungen auf dem CarPlay-Bildschirm → Darstellung). Aus einem Auto mit Protokollen berichtet ([Issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11#issuecomment-8306314989)): Bei **Immer dunkel** lässt das Telefon die Karte fürs Kombi dunkel, egal was das Auto meldet, während die Karte im Radio dem Licht weiter folgt; bei **Automatisch** folgen beide. Das Radio schickt den Tag/Nacht-Wert des Autos und das Telefon nimmt ihn in beiden Fällen an – entschieden wird im Telefon.

## Was es kann

- Zeigt die **CarPlay-Karte** (Apple Karten und andere CarPlay-Navigations-Apps) im Kartenfenster des digitalen Kombis.
- Zeigt die **Werks-Pfeile, Restentfernung, Straße und Ankunftszeit** im Kombi, gespeist von der Routenführung des iPhones.
- Zeigt **Titel, Interpret und Album** von CarPlay im Kombi statt „Apple CarPlay".
- Bringt ein kleines Einstellmenü im Radio mit (Kachel „CarPlay AID").
- Auf `main`, noch nicht im Download (Arbeitsstand 0.5.2.3): **Anzeige-Skalierung des Radio-Bildschirms** in fünf Stufen, damit mehr darauf passt. **Das wirkt erst ab iOS 26;** iOS 18 und älter ignorieren es. Mit diesem Paket noch in keinem Auto getestet.
- **Zoom mit den Lenkradtasten** hängt von der Karten-App auf dem Telefon ab: Apple Karten und Google Maps zoomen, Waze reagiert nicht auf den Befehl. Über einen Funk-Adapter kommt der Befehl möglicherweise nicht beim Telefon an (ein Bericht).
- Nur CarPlay per Kabel. Android Auto und alles andere bleiben wie ab Werk.

## Wo wir stehen (2027-01-02, 0.5.2 Public Beta)

**0.5.2 Public Beta ist der neueste Download.** Es enthält 22 Schritte seit 0.5.1; die ganze Liste steht im [Changelog](CHANGELOG.md#deutsch). Ein Radio mit 0.5.0 oder 0.5.1 wird von Karte 1 von 0.5.2 an Ort und Stelle aktualisiert: Es wird nichts deinstalliert, die Einstellungen bleiben, die Sicherung der Originaldateien wird nicht angefasst. 0.5.2 wurde am Rechner mit den echten Paketen für beide Softwarestände geprobt (Neuinstallation, Update vom veröffentlichten 0.5.0 und 0.5.1, Deinstallation, der Rückweg auf 0.5.1). **Erster Bericht aus einem Auto (2027-01-02, 12,3-Zoll-Kombi, Fotos eines Testers):** 0.5.2 ist installiert und läuft – die Zeile „CarPlay Einstellungen“ steht in den App-Connect-Einstellungen und ihre Seiten öffnen sich, die Karte ist im Kombi, die Zeile über der Karte zeigt Restweg, Straße und Ankunft, das Rundinstrument zeigt Pfeil und Straße, Titel, Interpret und Cover werden gezeigt. Dort gesehen und zu korrigieren: Mehrere Zeilennamen sind abgeschnitten, die Überschriften sind schlecht lesbar, und nach der Installation blieb das grüne Bild des Radios statt unseres stehen. Zu Fahrten, zum Update-Weg und zum zweiten Software-Stand gibt es noch keinen Bericht. **0.5.1 Public Beta ist die Version, die in Autos läuft,** und bleibt erhalten; der Rückweg: Karte 2 von 0.5.2, dann Karte 1 von 0.5.1. 1.0.0 bleibt dem Stand vorbehalten, der in Autos stabil läuft. Die letzte Version der früheren Linie bleibt zum Selbstbauen als Marke [`v0.1.0-beta.51`](https://github.com/Matze89x/mst2d-carplay-aid/tree/v0.1.0-beta.51) erhalten. **Eine Fahrt mit 0.5.1 ist aus einem Auto berichtet (2027-01-02, 12,3-Zoll-Kombi, [Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8305643373)):** Die Kartenfarben folgen dem Licht des Autos in Apple Karten, Google Maps und Waze, auch während der Fahrt mit Automatiklicht; der Lenkrad-Zoom geht in Apple Karten und Google Maps (nicht in Waze); OK halten wechselt die Kartenansicht; kein Ruckeln, und die Protokolle zeigen kein verlorenes Bild.

**Danke** an die mehr als 20 Tester, die mitgeholfen haben, hier in den Issues und in der Telegram-Gruppe. Aus ihren Fahrten, Fotos und Protokollordnern sind die Korrekturen von 0.5.1 und 0.5.2 entstanden.

**Download:** Das fertige Paket (zwei SD-Karten, Anleitung) steht auf der [Release-Seite](https://github.com/Matze89x/mst2d-carplay-aid/releases). **Die nächste Version kommt erst, wenn Berichte aus Autos klare Befunde liefern.** Bitte in den Issues berichten, mit dem Protokollordner, Fotos und den Menü-Einstellungen. Beiträge werden als Pull Request angenommen (siehe Unterstützung).

**Im Auto bestätigt (2027-01-01, die Grundlage 0.5.0):** 0.5.0 von der Release-Seite wurde auf einem Radio mit `MST2_EU_VW_P0879D` installiert und ist bei einer Fahrt gelaufen: Die Installation lief ohne Fehler durch, Pfeile und CarPlay-Karte erscheinen im Kombi, kein Absturz unserer Teile ([Bericht mit Protokollen](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)). Der neue Weg der Installation funktioniert also auf einem echten Radio.

**Voraussetzung für ein sauberes Ergebnis:** Das Radio muss vor der Installation frei von jeder früheren Version sein - keine Version bis beta.51 von hier, kein Eigenbau oder gemischtes Paket, kein Paket eines anderen Projekts oder einer anderen Person für dieselbe Funktion. Diese zuerst mit der jeweils eigenen Deinstallationskarte entfernen. Auf solchen Resten kann das Paket fehlerhaft laufen, und solche Berichte bearbeiten wir nicht.

**Funk-Adapter (USB-Sticks, die Kabel-CarPlay kabellos machen):** nicht zugesagt, aber als funktionierend gemeldet: Zwei Tester berichten die Karte im Kombi über so einen Adapter, einer davon (Carlinkit) erst ab 0.5.1 Public Beta – mit 0.5.0 blieb das Kombi dort schwarz. Einer berichtet, dass die Lenkradtasten über seinen Adapter die Karte nicht zoomen. Was in einem Adapter passiert, können wir nicht ändern; geprüft wird mit dem iPhone direkt am Kabel. CarPlay ohne Kabel direkt im Radio, ganz ohne Adapter, ist geplant (siehe unten); gebaut ist es noch nicht.

**Baustellen**

- Bisher in zwei Autos bestätigt: der Bericht oben und ein zweiter mit dem 12,3-Zoll-Kombi, nachdem zuerst beta.46 deinstalliert wurde ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8282767756)). **Fotos sind bei jedem Bericht sehr willkommen** (Kombi mit Karte, die Einstellungsseiten des Menüs); Straßen- und Ortsnamen dürfen abgedeckt sein. Zum Deinstaller von 0.5.0 gibt es noch keinen Bericht aus einem Auto. Beim ersten Anstecken nach der Installation kam die Karte erst nach einem Zündwechsel; die Ursache ist nicht aufgezeichnet. Zeitweise wurden kurze Lücken im Bild gesehen. Bei Rot wird nichts geändert; bitte den Ordner der Karte schicken.
- 12,3-Zoll-Kombi, Tag und Nacht: zwei verschiedene Berichte. In einem Auto (beta.46) blieb die Karte am Tag dunkel, und die Menüwahl „Immer hell" / „Immer dunkel" änderte nichts. In einem anderen Auto mit 0.5.0 funktioniert der automatische Wechsel zwischen Tag und Nacht ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8282767756)). Eine Ursache ist in 0.5.1 korrigiert („Automatisch" behielt den Wert vom Moment des Verbindens); warum „Immer hell" nichts änderte, ist noch nicht verstanden. Ein Foto der Einstellungen und die iOS-Version helfen.
- 12,3-Zoll-Kombi: Der Menüschalter „Bild direkt" funktioniert nicht.
- `P0883D`: noch kein Bericht aus einem Auto. Unser eigenes Paket am 10,25-Zoll-Kombi: noch kein Bericht.
- Lange Fahrten und viele Zündwechsel sind nicht bestätigt.
- Titel, Interpret und Cover im Kombi sind immer an (0.5.2.12, keine Schalter mehr); das Cover wurde in einem Auto gesehen. Das Tempolimit-Schild des Telefons wird nicht mehr angeboten (0.5.2.9): Radio und Auto zeigen ihr eigenes. Die 24 neuen Menüsprachen sind auf keinem Radio geprüft (Textbreiten, Schriften).
- Das Menü hat viele Zeilen; einige gibt es nur zur Fehlersuche („Auto direkt (DSI)", „Bild direkt", Bilder pro Sekunde; der Farbtest ist auf `main` schon entfernt). Sie werden ausgedünnt, sobald Berichte zeigen, welche gebraucht werden.
- **CarPlay ohne Kabel (WLAN): geplant, nicht gebaut.** Die Radios mit Werksnavigation tragen das Funkmodul mit WLAN, und die Firmware kennt die Nachrichten für CarPlay ohne Kabel. Offen ist der erste Schritt: Das iPhone muss die WLAN-Daten über einen seriellen Bluetooth-Kanal mit dem Radio aushandeln, und im Werkszustand ist kein freier zu sehen. Ein Bericht aus der Community sagt, dass das Modul einen zweiten solchen Kanal annimmt; auf unserem Radio ist das nicht geprüft. Es wird angegangen, sobald Bild und Pfeile per Kabel in Autos stabil laufen. Plan: [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md)
- Nicht gebaut: Fahrzeugdaten zum Telefon.
- Das Skript, das die SD-Karten zusammenstellt, liegt noch nicht im Repository ([`sdcard/`](sdcard/README.md) enthält die Karten-Skripte).

beta.51: Korrekturen aus drei Tester-Berichten. Der Boot-Schutz behielt nach jeder Fahrt, die erst zurückgenommen und dann bestätigt wurde, eine Marke; nach neun Fahrten waren die neun freien kurzen Starts dauerhaft aufgebraucht, und ein Auto, das sein Radio beim Laden aufweckt, konnte die Teile ohne jeden Fehler abschalten (Issue 7). Die Suche nach der Debug-Datei konnte in einem Fall zu früh enden, und das Auswerte-Werkzeug nennt jetzt einen Absturz des Navigationsprogramms. Französische Menütexte von einem Muttersprachler korrigiert (Issue 10). Einzelheiten: [`docs/SCHUTZ.md`](docs/SCHUTZ.md). Nur am Rechner geprüft.

beta.50: Die dunkle Karte am Tag am 12,3-Zoll-Kombi ist nicht gelöst. Neu, um die Ursache zu finden: Die Menüwahl „Farben der Karte: Auto direkt (DSI)" liest das Tag-/Nacht-Design des Autos alle 5 Sekunden selbst (der Wert, den „Automatisch" nimmt, kann ein alter sein und verpasst wahrscheinlich Wechsel während der Fahrt), und mit der Debug-Datei stehen jetzt der Wert des Autos, das ans Telefon Gesendete, dessen Antworten und die Helligkeit des wirklich geschickten Bildes in der Aufzeichnung. Nur am Rechner geprüft.

beta.49: neue Menüzeile „Oberer Rand der Karte" (Automatisch oder Bildzeile 0 bis 160 in 20er-Schritten, in allen 27 Sprachen). Damit kann jeder Schild und Anzeigen des Telefons selbst unter der Kopfzeile des Kombis hervorholen; die Zeile meint in jedem Kartenausschnitt dieselbe Stelle. Automatisch ändert nichts. Nur am Rechner geprüft.

beta.48: erster Bericht von beta.46 aus einem Auto mit dem 12,3-Zoll-Kombi (Karte, Pfeile, Straße und Ankunftszeit werden gezeigt). Danach beginnt der sichtbare Bereich dieses Kombis mit eingeschaltetem Tempolimit-Schild unter seinen zwei Kopfzeilen, damit das Schild nicht mehr halb verdeckt ist; ohne Schild ändert sich nichts. Dort noch offen: die Menüwahl „Immer hell" / „Immer dunkel" hatte keine Wirkung. Nur am Rechner geprüft.

beta.47: Das Menü hat jetzt Texte in 27 Sprachen (24 neue, darunter Französisch, Spanisch, Italienisch, Portugiesisch, Niederländisch, Tschechisch, Russisch, Türkisch); es folgt der Sprache des Radios. Die Übersetzungen sind einfache Textdateien in `third_party/tetesh-mod-menu/texts`; Korrekturen von Muttersprachlern sind willkommen. Arabisch, Japanisch und Chinesisch bleiben Englisch. Nur am Rechner geprüft.

beta.46: Die Farben der Karte im Kombi folgen dem Tag-/Nacht-Design des Autos, wie die Werkskarte (Licht, Lichtsensor, Tunnel); Uhr und Ort werden nicht mehr benutzt. Neue Wahl im Menü, aus, solange man sie nicht einschaltet: das Tempolimit-Schild, das das Telefon zeichnet. Nur am Rechner geprüft.

beta.45 schützt die Daten aller, die testen: Ein Log-Ordner enthält keine Straßennamen, keine Position des Autos, keinen Namen des Telefons und keine Speicherabbilder abgestürzter Programme mehr, und Zeilen in der Form einer FIN werden weggelassen. **Bitte Log-Ordner und Archive aus älteren Versionen sowie ältere Pakete löschen.** Einzelheiten: [`CHANGELOG.md`](CHANGELOG.md) und [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md). Nur am Rechner geprüft.

beta.44: Mit der Debug-Datei auf der Karte zeichnet der Bildteil jetzt zusätzlich alle zwei Minuten Prozessorlast, Bilder pro Sekunde und seine eigene Verzögerung auf, und das Protokoll-Werkzeug liest auch Protokolle, die aus dem Menü gespeichert wurden. Ohne Debug-Datei ändert sich nichts. Einzelheiten: [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md). Nur am Rechner geprüft.

beta.43: Der Boot-Schutz zählt einen kurzen Start nur, wenn das Radio eine Absturzdatei hinterlassen hat; ein Start, der einfach zu Ende ging (Laden, Aufschließen), wird zurückgenommen. Einzelheiten: [`docs/SCHUTZ.md`](docs/SCHUTZ.md). Nur am Rechner geprüft.

beta.42 ändert nur den Installer: Eine installierte beta.41 oder neuer lässt sich an Ort und Stelle aktualisieren, und der Deinstaller hängt nicht mehr von der installierten Version ab. Die Programme sind die von beta.41. Nur am Rechner geprüft.

beta.41 ändert den Boot-Schutz nach einem Bericht aus einem Auto: Ein Radio, das im Stand immer wieder kurz aufgeweckt wird, konnte die Erweiterung abschalten, obwohl nichts abgestürzt war (vermutete Ursache, das Journal steht noch aus). Statt drei sind jetzt zwölf solcher Starts erlaubt. Noch nicht im Auto gelaufen.

beta.40 trägt dieselben Bibliotheken und denselben Decoder wie beta.38 und beta.39; im Oberflächen-Bündel ist eine Stelle im Menü geändert, damit es auch auf `P0883D` erscheint. Neu: Das Paket installiert sich auch auf `P0883D` (nur am Rechner geprüft, noch kein Bericht aus einem Auto), und die SD-Karten zeigen klarere Bildschirme.

| Auto | Kombi | Fassung | Ergebnis |
|---|---|---|---|
| Passat B8 GTE 2017 | AID 1, 12,3 Zoll, `3G0 920 795 B` (HW 404, SW 2153) | beta.38, vom Tester aus diesem Quelltext gebaut | **Karte, Werks-Pfeile in jeder Kombi-Ansicht, Straßenname, Entfernung, Ankunftszeit, Titel und Cover laufen; 20 Bilder/s laufen gut** (Berichte von @Hates1209, [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7#issuecomment-8219848585)). Dort nicht: Die Karte bleibt am Tag dunkel, „Bild direkt". Offen: Nach drei Stunden Standzeit waren Menü und Kombi-Karte weg bis zur Neuinstallation (Verdacht Boot-Schutz, in beta.41 geändert). |
| Polo GTI 2019 | AID 2, 10,25 Zoll, `2G0 920 790 B` | Fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid) auf Basis beta.34 | Karte in 13 Fahrten, gemessen (Tabelle unten). Seine Änderungen sind seit beta.35/36 Teil dieses Pakets. |
| Tiguan (Projekteigner) | AID 1, 12,3 Zoll, `5NA 920 791 B` (HW 409, SW 3197) | beta.28 | Karte sichtbar, wackelig (ein Hänger, ein Neustart). beta.38 ist dort noch nicht gelaufen. |

**Noch nicht** bestätigt: lange Fahrten und viele Zündungswechsel, unser eigenes Paket am 10,25-Zoll-Kombi, alles auf `P0883D`, beta.39 bis beta.45 und beta.47 bis beta.51 in irgendeinem Auto. Bekannt, dass es am 12,3-Zoll-Kombi nicht geht: der Menüschalter „Bild direkt", und die Karte bleibt am Tag dunkel.

## Danke

Dieses Projekt lebt von den Leuten, die im eigenen Auto testen und teilen, was sie finden. Der Projekteigner kann zurzeit nicht jederzeit im Tiguan testen, weil das Auto gerade nicht in seiner Familie unterwegs ist. Fast alles, was heute bestätigt ist, kommt deshalb von anderen:

- [@Hates1209](https://github.com/Hates1209): erstes Auto mit Karte, Werks-Pfeilen, Entfernung und Ankunftszeit am 12,3-Zoll-Kombi, eigene Builds, Korrekturen an den Tests.
- [@orzech1994](https://github.com/orzech1994): der Fork für das 10,25-Zoll-Kombi, 13 gemessene Fahrten, die Decoder-Korrekturen, die das Bild stabil gemacht haben.
- [@costyn33l](https://github.com/costyn33l) und [tetesh](https://github.com/tetesh/mst2-delphi-mod): ihre Projekte für dasselbe Radio; der Menü-Quelltext von tetesh wird hier unter seiner eigenen Lizenz genutzt.
- @selfdestr0yer: Hinweise zum Bluetooth-Modul für den Plan zu CarPlay ohne Kabel.
- [`tehfalcon-vw`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps), [`cartellone99`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) und [`KleinDevEur`](https://github.com/KleinDevEur/mst2-eu-carplay-maps): die Projekte, aus denen dieses entstanden ist.
- [@worth1g](https://github.com/worth1g), [@dudeku](https://github.com/dudeku), [@dennisb1](https://github.com/dennisb1) und alle anderen, die in den Issues berichtet haben: Installationen, Updates, Fahrten, Fotos, Einstellungen und Protokollordner mit 0.5.0 und 0.5.1. Korrekturen wie die Tag/Nacht-Regel und der Protokollschreiber der Karte kommen direkt aus ihren Daten.
- [@remymod](https://github.com/remymod): die französischen Texte des Menüs.
- Alle, die privat getestet und Protokolle geschickt haben.

### Projekte, die uns inspiriert, geholfen oder Hilfe angeboten haben

Diese Projekte haben wir gelesen, von ihnen gelernt oder von ihren Autoren eine Antwort bekommen. Herzlichen Dank. Wo nichts anderes steht, wurde kein Code übernommen; die Lizenzen werden beachtet.

| Projekt | Was wir ihm verdanken |
|---|---|
| [xPaiiN/mst2-carplay-vc](https://github.com/xPaiiN/mst2-carplay-vc) (MIT) | **Die Idee und die Zahlen der Anzeige-Skalierung des Radio-Bildschirms** (Arbeitsstand 0.5.2.3, **wirkt erst ab iOS 26**, siehe dort die Wiki-Seite [Main Display](https://github.com/xPaiiN/mst2-carplay-vc/wiki/Main-Display)) und eine sehr klare öffentliche Beschreibung von Titeldaten, Telefonie, Parkansicht und CarPlay ohne Kabel auf MST2. **Die Idee, ein Menü über die versteckte Zeile in die App-Connect-Einstellungsseite des Radios zu setzen** (Arbeitsstand 0.5.2.15, nicht im Auto getestet). |
| [tetesh/mst2-delphi-mod](https://github.com/tetesh/mst2-delphi-mod) | Das Einstellmenü (in eigenem Ordner unter eigener Lizenz genutzt) und viel Wissen über das Delphi-Radio. |
| [costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC](https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC) | Ein Projekt für dasselbe Radio; der Vergleich führte zu Korrekturen am Decoder-Speicher und an der Sicherung. |
| [orzech1994/mst2d-carplay-aid](https://github.com/orzech1994/mst2d-carplay-aid) und [orzech1994/mib2-delphi-airplay](https://github.com/orzech1994/mib2-delphi-airplay) | Das 10,25-Zoll-Kombi, gemessene Fahrten, Decoder-Korrekturen; Lernstoff für den Plan ohne Kabel. |
| [luka-dev/mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi) | Das Vorbild für die Zielführung im Kombi und dafür, dem Telefon die Ansicht des Kombis mitzuteilen. |
| [kkrvch/mib-std2-wirelessbridge](https://github.com/kkrvch/mib-std2-wirelessbridge) (MIT) | Wie das Bluetooth-Modul auf dem Schwestergerät für CarPlay ohne Kabel eingestellt wird; siehe [docs/WLAN-CARPLAY.md](docs/WLAN-CARPLAY.md). |
| [tomasz-twardzicki/MHI2-Carplay-Maps](https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps) | Ideen für Einstellungen und die Lenkradtasten. |
| [`tehfalcon-vw`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps), [`cartellone99`](https://github.com/cartellone99/delphi-carplay-cluster-bridge), [`KleinDevEur`](https://github.com/KleinDevEur/mst2-eu-carplay-maps) | Die Projekte, aus denen dieses entstanden ist. |

Fehlt hier dein Name oder dein Projekt? Bitte sag es uns in einem Issue; es ist ein Versehen, keine Absicht.

Wer testet oder etwas findet: bitte ein Issue aufmachen. Jeder Bericht hilft allen.

## Unterstützte Geräte

| Teil | Teilenummer | Hinweis |
|---|---|---|
| Radio | **3Q0 035 864 C** | Software `MST2_EU_VW_P0879D` (MU 0879) oder `MST2_EU_VW_P0883D` (MU 0883, ab beta.40, nur am Rechner geprüft). Der Installer richtet sich nach den Dateien der Firmware, nicht nach Teilenummern. |
| Kombi AID 1 (12,3 Zoll) | `5NA 920 791 B`, `3G0 920 795 B` | Kartenfenster 800×480 |
| Kombi AID 2 (10,25 Zoll, „Digital Cockpit Pro") | `2G0 920 790 B` | Kartenfenster 1010×376 |

**Das Kombi wird von selbst erkannt.** Der Werks-Encoder des Radios ist auf das Kombi eingestellt, für das das Auto codiert ist: sein Eingabepuffer hat beim AID 1 576.000 Byte und beim AID 2 577.536 Byte (beides in Autos gemessen). Bei jeder anderen Größe tut die Erweiterung nichts, und die Werkskarte bleibt.

**Nicht geeignet:** jeder andere Softwarestand (auch andere EU-Stände wie P0867D, P0890D, P0891D), Geräte für USA und China, Geräte ohne Navigation, TechniSat/Preh-Geräte (Stand endet auf `T`). **Nicht getestet:** Kombi `3G0 920 790 E` und andere Kombis.

### Wichtig: Eine höhere Versionsnummer ist NICHT die neuere Software – und: bleib bei dem Stand, den du hast

Viele halten die Nummer für eine fortlaufende Zählung. Das stimmt nicht. Wir haben die Original-Update-Pakete von drei EU-Ständen Datei für Datei verglichen (2026-12-30):

| Stand | Gebaut am (Datum, das in den Programmen steht) | Stand der Bedienoberfläche (HMI) | Dieser Mod |
|---|---|---|---|
| `P0891D` (MU 0891) | 19. Juli 2018 | H29.319.58 | installiert sich nicht |
| `P0879D` (MU 0879) | **12. Dezember 2019** | H29.319.115 | **unterstützt**, in Autos gefahren |
| `P0883D` (MU 0883) | **22. Oktober 2021** | H29.319.120 | **unterstützt ab beta.40**, nur am Rechner geprüft |

- **`P0891D` ist der älteste der drei, obwohl die Nummer die höchste ist.** `P0879D` ist etwa 17 Monate neuer, `P0883D` ist der späteste.
- Die Dateien in den Update-Paketen tragen dieselben Daten. Ein Auto in diesem Projekt hatte vorher 0891 und hat jetzt 0879.
- **Reihenfolge, wie sie aus der Community berichtet wird (von uns nur für 0891 → 0879 → 0883 geprüft):**
  `0842 → 0867 → 0870 → 0890 → 0891 → 0876 → 0879 → 0883`
  Die Pakete der anderen Stände haben wir nicht, ihre Plätze können wir also nicht bestätigen. Wer eines hat: `EXTBIN_APPS.bin` entpacken und auf die Datei-Daten schauen, oder in einem Programm wie `bin/CarPlay` nach einem Text wie `Dec 12 2019` suchen. Berichte gern in den [Issues](https://github.com/Matze89x/mst2d-carplay-aid/issues).

**Unser Rat: Für diesen Mod den Stand nicht wechseln.**

- **Du hast 0879: bleib bei 0879.** Nicht auf 0883 updaten.
- **Du hast 0883: bleib bei 0883.** Nicht auf 0879 zurückgehen.
- **Du hast 0891 oder einen anderen Stand:** Dort installiert sich der Mod nicht. `P0879D` ist der Stand, auf dem er gefahren ist.

Warum nicht von 0879 auf 0883 updaten – was der Vergleich der zwei Pakete ergab (690 von 709 Dateien sind gleich):

- Alles, was dieser Mod nutzt, ist gleich: Die Teile für CarPlay, iPhone und Zielführung sind Byte für Byte identisch, die sechs Programme, an denen wir andocken oder die wir prüfen, unterscheiden sich nur im eingestempelten Baudatum, und alle 19.400 Klassen der Bedienoberfläche haben dieselben Namen und Signaturen. Für CarPlay gewinnt man nichts.
- Was in 0883 wirklich neu ist: Die Empfänger-Bibliothek für Android Auto ist neu gebaut, Update-Dateien werden strenger geprüft (eine neue Signaturprüfung, darum gehen ältere Freischalt-Werkzeuge dort nicht mehr), die Bedienoberfläche ist ein etwas neuerer Bau (das Abbild ist 8 Byte größer), und der Teil, der im Paket VIP heißt, geht von Version 1251 auf 1266. Eine Änderungsliste des Herstellers haben wir nicht gefunden.
- Jedes Radio-Update ist ein Risiko und braucht danach die Freischaltung neu. Vor jedem Update zuerst dieses Paket mit der zweiten SD-Karte deinstallieren.

Wie weit der Mod auch `P0891D` bedienen kann, wird gerade geprüft: Die meisten Teile sind gleich, das Navigationsprogramm ist anders. Gebaut ist dafür noch nichts.

## Wie es arbeitet

Die Grafik der Wege steht im englischen Teil ([How it works](#how-it-works)). In Worten:

```text
Routenführung:  iPhone -> iAP2-Treiber -> Dekoder -> HMI-Bündel -> Anzeige der Werksnavigation -> Kombi
Kartenbild:     iPhone -> CarPlay-Haken -> Decoder-Programm -> Eingabepuffer des Werks-Encoders -> Werksstrom -> MOST -> Kombi
Bild direkt (Menüschalter, ab Werk aus):
                iPhone -> CarPlay-Haken -> Telefonstrom unverändert im Werksstrom -> MOST -> Kombi
```

- Werks-Encoder, Takt und Strom bleiben die des Werks. Ohne frisches Telefonbild bleibt die Werkskarte unberührt.
- Der H.264-Decoder ist FFmpeg (LGPL-2.1+). Er liegt **nicht in diesem Repository**; [`native/delphi-qnx/feed/README.md`](native/delphi-qnx/feed/README.md) beschreibt den Bau. Wer gebaute Pakete weitergibt, muss die LGPL-Pflichten erfüllen.
- Nur vier Dateien des Radios werden geändert, jede vorher doppelt gesichert: `cfg/iap2.cfg`, `hmi/HMI/runHMI.sh`, `hmi/HMI/config/bundles.properties`, `/etc/procman_core.cfg`. Unsere eigenen Dateien liegen unter `/extbin/apps/mst2-eu-carplay-maps`.
- Ein Boot-Schutz schaltet die Erweiterung von selbst ab, wenn das Radio nach einem Start nicht oben bleibt ([`docs/SCHUTZ.md`](docs/SCHUTZ.md)).

**In Autos gemessene Bildraten** ([Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7), 10,25-Zoll-Kombi):

| Weg | Neue Bilder pro Sekunde | Beobachtet |
|---|---|---|
| Werks-Encoder (Standard) | 9,8 bis 11,2 in drei Fahrten | kein Absturz, längste Lücke 0,4 bis 2,8 s |
| Bild direkt | 14,6 bis 15,3 | keine Lücken; am 12,3-Zoll-Kombi nicht bestätigt |

Der Werks-Encoder wird nur etwa 12,6-mal pro Sekunde aufgerufen, mehr kann der Standardweg nicht weitergeben. Ohne eigene Wahl werden beiden Kombis auf diesem Weg 12 Bilder/s angeboten; mit „Bild direkt" bekommt das 12,3-Zoll-Kombi 20 und das 10,25-Zoll-Kombi 15. (In 0.5.0 werden dem 12,3-Zoll-Kombi noch auf beiden Wegen 20 angeboten; `main` hat 12 seit 0.5.1.8, nach Messungen in zwei Autos.)

**Debug-Daten nur auf Wunsch:** Die Erweiterung sammelt Protokolle nur, wenn eine Datei namens `mst2-eu-debug` auf der SD-Karte liegt. Wie sie auf die Karte kommen (Menüeintrag, Tester-Karte oder von Hand): [`docs/DIAGNOSE.md`](docs/DIAGNOSE.md).

## Voraussetzungen

1. Ein Radio mit genau der Software `MST2_EU_VW_P0879D` oder `MST2_EU_VW_P0883D` und einem der Kombis oben.
2. Ein funktionierender Root-Zugang (serielle Konsole oder Telnet). Dieses Projekt liefert keine Freischaltung, keine Firmware und keine Umgehung von Signaturen.
3. Eine FAT32-SD-Karte, die das Radio lesen **und beschreiben** kann (dort liegt eine zweite Sicherung).
4. Stabile Stromversorgung während der Installation und des ersten Starts.
5. Eine Sicherung der Originalsoftware und ein vorher erprobter Wiederherstellungsweg.

## Bauen

Firmware ist **nicht** enthalten. Nötig sind die entpackte Original-Firmware von `MST2_EU_VW_P0879D` (`apps.tmp` aus `EXTBIN_APPS.bin`), die passende `STDF.bin` und eine aus `MIBHMI.jxe` umgewandelte `MIBHMI.jar`. Die Befehle stehen im englischen Abschnitt [Build](#build); sie sind in beiden Sprachen gleich.

## Unterstützung: Welche Berichte wir bearbeiten

- **Wir bearbeiten Fehler unserer eigenen Pakete:** das Paket von der [Release-Seite](https://github.com/Matze89x/mst2d-carplay-aid/releases) oder ein Bau mit `native/delphi-qnx/build_all.sh` genau so, wie es in diesem Repository steht, auf einem unterstützten Radio (`P0879D`, `P0883D`), mit der neuesten Version.
- **Wir bearbeiten keine Fehler anderer Bauten:** Pakete, die anders gebaut wurden, mit eingemischten Teilen eines anderen Compilers, mit geändertem Quelltext, Forks oder ältere Versionen. So ein Bericht wird mit Verweis auf diesen Abschnitt geschlossen. Das ist kein Urteil über die Arbeit anderer; eine Person kann nicht jede Variante verfolgen, und ein Fehler, der nicht aus unserem Paket stammt, lässt sich darin nicht beheben.
- **Ältere Versionen korrigieren wir nicht.** Eine Korrektur kommt immer als nächste Version.
- **Du hast eine Verbesserung?** Schick sie als Pull Request gegen `main`, klein und mit Begründung, damit sie gelesen, geprüft und in das eine Paket eingebaut werden kann, das alle nutzen. Ein eigener, geänderter Bau mit Fehlerbericht ist nicht der Weg. Ab 0.5.0 ist das der Weg für alles: Korrekturen, Übersetzungen, Unterstützung weiterer Kombis oder Softwarestände. Ein Pull Request muss mit dem unveränderten `build_all.sh` bauen, die Tests bestehen und darf keine Datei des Radios enthalten.
- Ab beta.51 lehnt der letzte Schritt des Baus (`verify.sh`) eine Video-Bibliothek ab, die die Rechenfunktionen offen lässt. Diese Mischung bestand die Prüfung vorher und ließ in einem Auto das Navigationsprogramm abstürzen.
- Wer nicht bauen will: Ab 0.5.0 Public Beta enthält das Paket keine Datei des Radios und steht deshalb auf der [Release-Seite](https://github.com/Matze89x/mst2d-carplay-aid/releases) zum Download.
- Ein Bericht braucht: die Version, die Radio-Software, die Teilenummer des Kombis und den Log-Ordner, geschrieben mit der Datei `mst2-eu-debug` auf Karte 1.

## Installieren

1. Paket in das Hauptverzeichnis der Karte kopieren (`install.sh`, `uninstall.sh`, `tools.sh`, `stage.conf`, `mst2-eu-pkgtool`, `payload/`, `delta/`).
2. Als root anmelden und die Karte einhängen. iPhone abstecken.
3. Erst prüfen, das ändert nichts:

   ```sh
   ksh /pfad/zur/karte/install.sh --check
   ```

4. Wenn die Prüfung besteht, installieren:

   ```sh
   ksh /pfad/zur/karte/install.sh
   ```

5. Nach „Installation completed successfully": Karte entfernen und das Radio **von Hand** neu starten.
6. **Erste Verwendung:** Bei der ersten Verbindung des iPhones stellt das Paket einmalig fest, welches Kombi das Auto hat (12,3 Zoll oder 10,25 Zoll), und legt dafür eine Ziffer im Radio ab. Ab der zweiten Verbindung startet es sofort mit den richtigen Zahlen, auch nach Zündung aus. Fehlt die Karte im Kombi beim ersten Mal oder hat sie die falsche Größe (beim 10,25-Zoll-Kombi zu erwarten, weil es mit den Zahlen des 12,3-Zoll-Kombis beginnt): iPhone abstecken, 10 Sekunden warten, wieder anstecken. Die Deinstallation entfernt die abgelegte Ziffer.

Was der Installer zur Sicherheit tut:

- Er bricht vor jeder Änderung ab, wenn die Karte oder `/persistence` nicht beschreibbar ist oder eine Datei des Radios vom erwarteten Original abweicht (Größe und SHA-256).
- Jede Datei, die er ändert, wird doppelt gesichert und verglichen: auf dem Radio (`/extbin/apps/mst2-eu-carplay-maps-backup`) und auf der Karte (`sd-backup/backup-<n>`).
- Die geänderten Dateien baut das Programm `mst2-eu-pkgtool` im Radio aus dessen eigenen Dateien und prüft sie per SHA-256, bevor sie geschrieben werden; das Paket enthält keine Datei des Radios.
- Bei jedem Fehler stellt er die Originale selbst wieder her.
- Die zwei Startdateien behalten Länge und CRC32 der Originale, weil das Radio sie prüft ([`docs/INTEGRITAET.md`](docs/INTEGRITAET.md)).
- Eine bekannte Community-Variante der `runHMI.sh` (NavIgnore) bleibt erhalten.
- Der erste Start nach der Installation ist ein Probelauf: bleibt das Radio keine 2 Minuten oben, schaltet sich die Erweiterung selbst ab.

**Vor jedem späteren Software-Update des Radios: dieses Paket zuerst deinstallieren.**

### Auf eine neuere Version dieses Pakets wechseln

- **Installiert ist eine Version bis beta.51 (Linie 0.1.0):** erst deinstallieren, dann die aktuelle Version installieren. Zwischen den zwei Linien gibt es kein Update; der Installer ändert an so einem Radio nichts.
- **Installiert ist 0.5.0 Public Beta oder neuer:** `install.sh` des neueren Pakets starten. Es erkennt die installierte Version und aktualisiert an Ort und Stelle: Die neuen Dateien werden neben die alten gelegt, geprüft und dann getauscht; die Sicherung der Originaldateien auf dem Radio wird nicht angefasst; die Einstellungen bleiben; der nächste Start ist wieder ein Probelauf. Während des Tauschs sind alle Teile ausgeschaltet. Fällt der Strom aus, läuft das Radio wie ab Werk, bis das Update wiederholt wurde.
- **Dieselbe Version ist schon installiert:** Der Installer prüft jede Datei und endet, ohne etwas zu ändern.
- Ein Paket aktualisiert nur von den Versionen, die es nennt (`UPDATE_FROM` in `stage.conf`). Jeder dieser Sprünge wird vor einer Veröffentlichung am Rechner geprobt. **Das Update 0.5.0 -> 0.5.1 ist in einem Auto bestätigt** ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258)).
- **Karte 2 (Deinstallation) passt zu jeder Version ab 0.5.0:** Karte 2 von 0.5.1 entfernt auch ein installiertes 0.5.0, und Karte 2 von 0.5.0 entfernt 0.5.1. Das ist eine feste Regel für alle späteren Versionen und wird vor jeder Veröffentlichung mit den echten Paketen geprobt ([`docs/UPDATE.md`](docs/UPDATE.md#deutsch)).

## Deinstallieren / Wiederherstellen

```sh
ksh /pfad/zur/karte/uninstall.sh
```

Der Deinstaller stellt die vier Originaldateien wieder her, vergleicht sie, kopiert die Sicherung auf die Karte (`sd-backup/vor-deinstallation-<n>`) und entfernt alles von diesem Projekt vom Radio. Danach prüft er, dass nichts übrig ist. Die Originale nimmt er aus der Sicherung auf dem Radio (per SHA-256 geprüft); fehlt sie oder ist sie falsch, baut er jedes Original aus der geänderten Datei zurück und prüft es. Er braucht nicht die Karte, von der installiert wurde. Eine Version der älteren Linie (bis beta.51) entfernt man am besten mit ihrem eigenen Paket; der neue Deinstaller entfernt sie ebenfalls, solange die Sicherung auf dem Radio in Ordnung ist. Startet das HMI nicht, der Root-Zugang geht aber noch: zuerst `uninstall.sh` ausführen. Ohne Zugang bleibt nur der vorbereitete Wiederherstellungsweg.

## Dokumentation

Die Liste aller Seiten steht im englischen Abschnitt [Documentation](#documentation). Jede Seite hat Englisch oben und Deutsch darunter.

## Ausblick: CarPlay ohne Kabel

Wir wollen CarPlay ohne Kabel für dieses Radio angehen, sobald Karte und Pfeile über das Kabel in Autos stabil laufen. Bis dahin wird dafür nichts gebaut. Plan und Wissensstand: [`docs/WLAN-CARPLAY.md`](docs/WLAN-CARPLAY.md).

## Herkunft, Lizenz, was hier nicht liegt

- Fork von [`tehfalcon-vw/mst2-nar-carplay-maps`](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) (MIT), das auf [`cartellone99/delphi-carplay-cluster-bridge`](https://github.com/cartellone99/delphi-carplay-cluster-bridge) (MIT) aufbaut. Teile des Routenführungs-Dekoders kamen über [`KleinDevEur/mst2-eu-carplay-maps`](https://github.com/KleinDevEur/mst2-eu-carplay-maps) (MIT). Einzelheiten: [`NOTICE`](NOTICE), [`docs/QUELLEN.md`](docs/QUELLEN.md).
- Der Quelltext steht unter der [MIT-Lizenz](LICENSE). **Ausnahme:** [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/) steht unter **PolyForm Noncommercial 0.5.0** (Required Notice: Copyright (c) 2026 tetesh, https://github.com/tetesh); ein damit gebautes HMI-Jar darf nur für nichtkommerzielle Zwecke genutzt und weitergegeben werden.
- Nicht in diesem Repository: Firmware, Signaturmaterial, Kartendaten, Herstellerdateien, Freischaltungen (auch keine Dateien von Community-Freischaltungen wie Congo/Duke oder NavIgnore), Fahrzeug- oder Personendaten. Beiträge dürfen nichts davon enthalten.
- Volkswagen, Audi, Apple, CarPlay und andere Marken gehören ihren Inhabern. Dies ist ein unabhängiges Community-Projekt.
