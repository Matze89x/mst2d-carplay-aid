# Changelog

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

Newest version first. **0.5.0 Public Beta starts a new line**: the package no longer holds any file of the radio and can be offered as a download. The earlier line (0.1.0, beta.1 to beta.51) is complete in the table. The full entries of beta.32 and later follow below; those of beta.1 to beta.31 are in [`docs/archive/CHANGELOG-beta1-31.md`](docs/archive/CHANGELOG-beta1-31.md) (English and German as well).

Status 2027-01-02: 0.5.0 Public Beta is confirmed in cars (reports in issues 7, 11, 13, 14). **0.5.2 Public Beta is the newest download; 0.5.1 Public Beta stays available.** **First report from a car (2027-01-02, 12.3 inch cluster, photos from a tester):** 0.5.2 is installed and runs - the row "CarPlay settings" stands in the App-Connect settings and its pages open, the map is in the cluster, the line above the map shows remaining distance, street and arrival, the dial shows arrow and street, title, artist and cover are shown. Seen there and to be corrected: several row names are cut off, the headings are hard to read, and after the installation the radio's own green picture stayed instead of ours. Drives, the update path and the second software train have no report yet. **0.5.1 runs in a car: the update from 0.5.0 with card 1 was done on a radio with `P0879D` and the 12.3 inch cluster** ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258); map, arrows, title and cover checked with the car standing, drive report to follow). A new installation of 0.5.1 and its uninstaller have no report from a car yet; they were rehearsed on a computer with the real packages.

## All versions at a glance

| Version | Date | What changed | Details |
|---|---|---|---|
| 0.5.3.25 (work state on `main`) | 2027-01-02 | The tile "CarPlay AID" opens the new menu directly, also with a phone connected: the radio's own way to its App-Connect settings | this file |
| 0.5.3.24 (work state on `main`) | 2027-01-02 | The tile "CarPlay AID" leads on to the new menu by itself when no phone is connected | this file |
| 0.5.3.23 (work state on `main`) | 2027-01-02 | The tile "CarPlay AID" in the main menu shows where the menu is now | this file |
| 0.5.3.22 (work state on `main`) | 2027-01-02 | Menu: the row "Instruction position" is gone | this file |
| 0.5.3.21 (work state on `main`) | 2027-01-02 | One row for the place of the phone's displays: Small, Large, Left, Right, Off | this file |
| 0.5.3.20 (work state on `main`) | 2027-01-02 | 10.25 inch cluster: the phone's displays sit between the dials | this file |
| 0.5.3.19 (work state on `main`) | 2027-01-02 | Map view "Automatic": the switch to "map only" never reached the phone | this file |
| 0.5.3.18 (work state on `main`) | 2027-01-02 | Title in the cluster: repeated every three seconds while CarPlay plays | this file |
| 0.5.3.17 (work state on `main`) | 2027-01-02 | Map colours: day and night for the cluster the way the other projects do it | this file |
| 0.5.3.16 (work state on `main`) | 2027-01-02 | Map colours: the colour for the cluster map is given to the phone as fixed | this file |
| 0.5.3.15 (work state on `main`) | 2027-01-02 | Map colours: the low beam of the car counts too | this file |
| 0.5.3.14 (work state on `main`) | 2027-01-02 | Menu: two rows that zoom the cluster map, for steering wheels without a zoom key | this file |
| 0.5.3.13 (work state on `main`) | 2027-01-02 | Title in the cluster: sent once more after the cover part changes the source | this file |
| 0.5.3.12 (work state on `main`) | 2027-01-02 | Debug only: all settings of the menu in one file of the log folder | this file |
| 0.5.3.11 (work state on `main`) | 2027-01-02 | Debug only: the low beam of the car is recorded next to the day/night value | this file |
| 0.5.3.10 (work state on `main`) | 2027-01-02 | Debug only: counters for the title of the phone in the cluster | this file |
| 0.5.3.9 (work state on `main`) | 2027-01-02 | Debug only: the record of what reached the cluster survives an idle radio | this file |
| 0.5.3.8 (work state on `main`) | 2027-01-02 | Map view "Automatic": with "Straight-ahead arrow: never / from 5, 3, 1 km" the phone's card is in the map while the turn is far | this file |
| 0.5.3.7 (work state on `main`) | 2027-01-02 | Map view "Automatic": the phone's cards stay when the radio has no symbol to draw | this file |
| 0.5.3.6 (work state on `main`) | 2027-01-02 | Information page: the line "Radio and package" shows the version again | this file |
| 0.5.3.5 (work state on `main`) | 2027-01-02 | Menu: shorter names for the rows with a choice, in all 27 languages; the scaling of the radio's screen gets its own heading | this file |
| 0.5.3.4 (work state on `main`) | 2027-01-02 | Debug only: record of where the radio puts the rows of the App-Connect page and their parts | this file |
| 0.5.3.3 (work state on `main`) | 2027-01-02 | Menu: rows that lead to a further page no longer show the arrow of a list | this file |
| 0.5.3.2 (work state on `main`) | 2027-01-02 | Menu: headings are written in the colour of the page title | this file |
| 0.5.3.1 (work state on `main`) | 2027-01-02 | Menu: names of switches, further pages and headings are no longer cut off, and no line parts such a row | this file |
| **0.5.2 Public Beta** | 2027-01-02 | The menu in the App-Connect settings, map view "Automatic" as delivered, the cluster always gets its values; updates 0.5.0 and 0.5.1 in place | this file |
| 0.5.2.22 (work state, part of 0.5.2) | 2027-01-02 | The cluster gets its values also in the map view "With instructions" | this file |
| 0.5.2.21 | 2027-01-02 | Fault fixed: map view "Automatic" never left the cards of the phone | this file |
| 0.5.2.20 | 2027-01-02 | Menu row "Arrival time" is now called "Arrival time in the map" | this file |
| 0.5.2.19 | 2027-01-02 | Debug: a yes/no record of what reached the cluster, with the app that guides | this file |
| 0.5.2.18 | 2027-01-02 | Map view "Automatic" as delivered, and for everybody once at the update | this file |
| 0.5.2.17 | 2027-01-02 | The menu row "Map colours" is gone: the colours go by the car; "always dark" is a setting of CarPlay on the phone | this file |
| 0.5.2.16 | 2027-01-02 | 12.3 inch: the phone's displays follow the two views of the cluster; menu switch "Follow the cluster view (test)", on as delivered | this file |
| 0.5.2.15 (work state on `main`) | 2027-01-02 | The menu sits in the radio's App-Connect settings and is drawn with the radio's own rows; a choice acts at once | this file |
| 0.5.2.14 (work state on `main`) | 2027-01-02 | The menu is called "CarPlay settings" and is tidied: one main page with headings, further pages "Advanced" and "System" | this file |
| 0.5.2.13 (work state on `main`) | 2027-01-02 | Two menu rows for the arrows of the radio: turn arrow standard / earlier / always, straight-ahead arrow always / from 5, 3, 1 km / never | below |
| 0.5.2.12 (work state on `main`) | 2027-01-02 | Music in the cluster is always on; its three switches and the page "Music" are gone | below |
| 0.5.2.11 (work state on `main`) | 2027-01-02 | The menu always speaks the language of the radio; the row "Language" is gone | below |
| 0.5.2.10 (work state on `main`) | 2027-01-02 | Map view "Automatic": no instruction card of the phone while the radio shows its arrows (experiment) | below |
| 0.5.2.9 (work state on `main`) | 2027-01-02 | The speed limit sign of the phone is no longer offered | below |
| 0.5.2.8 (work state on `main`) | 2027-01-02 | The speed limit sign no longer pushes the displays down (12.3 inch) | below |
| 0.5.2.7 (work state on `main`) | 2027-01-02 | Debug only: record of the radio's screens, first step of moving the menu | below |
| 0.5.2.6 (work state on `main`) | 2027-01-02 | Menu row "Reset settings" | below |
| 0.5.2.5 (work state on `main`) | 2027-01-02 | The menu says which map apps zoom | below |
| 0.5.2.4 (work state on `main`) | 2027-01-02 | Menu row "Position of the displays": left, centre or right | below |
| 0.5.2.3 (work state on `main`) | 2027-01-02 | Display scaling of the radio's own screen (iOS 26 and later) | below |
| 0.5.2.2 (work state on `main`) | 2027-01-02 | Card 1: a picture of its own on a logs-only start | below |
| 0.5.2.1 (work state on `main`) | 2027-01-02 | Card 1: the system log is no longer on the card many times | below |
| **0.5.1 Public Beta** | 2027-01-01 | Corrections from tester reports and logs: day/night during the drive, edges on the 12.3 inch cluster, 12 pictures/s, update from 0.5.0 | below |
| 0.5.1.13 (work state, part of 0.5.1) | 2027-01-01 | Map colours "Automatic" follow the car during the drive | below |
| 0.5.1.12 (work state, part of 0.5.1) | 2027-01-01 | Cards follow the view of the 12.3 inch cluster (debug file only for now) | below |
| 0.5.1.11 (work state, part of 0.5.1) | 2027-01-01 | Record of the cluster's view, debug file only | below |
| 0.5.1.10 (work state, part of 0.5.1) | 2027-01-01 | Edges of the cards on the 12.3 inch cluster, menu row "Lower edge of the map" | below |
| 0.5.1.9 (work state, part of 0.5.1) | 2027-01-01 | Steering wheel zoom named in all menu languages, update guide for 0.5.x | below |
| 0.5.1.8 (work state, part of 0.5.1) | 2027-01-01 | Standard 12 pictures/s on the 12.3 inch cluster | below |
| 0.5.1.7 (work state, part of 0.5.1) | 2027-01-01 | Documents tidied, old tester texts archived | below |
| 0.5.1.6 (work state, part of 0.5.1) | 2027-01-01 | Debug record: brightness of the first picture of a connection | below |
| 0.5.1.5 (work state, part of 0.5.1) | 2027-01-01 | Cluster picture asked for a second time per connection | below |
| 0.5.1.4 (work state, part of 0.5.1) | 2027-01-01 | Build: standard start path with arrows | below |
| 0.5.1.3 (work state, part of 0.5.1) | 2027-01-01 | Menu: colour test removed | below |
| 0.5.1.2 (work state, part of 0.5.1) | 2027-01-01 | Debug record four times as long, reason for missing processor values | below |
| 0.5.1.1 (work state, part of 0.5.1) | – | Third size of the map view, clearer texts for the steering wheel keys | below |
| **0.5.0 Public Beta** | 2026-12-31 | New line: package without any file of the radio; older versions must be uninstalled first; updates from here on | below |
| **beta.51** | 2026-12-31 | Boot protection: mark left after confirmed drives fixed; debug file search; log tool names crashes; French texts | below |
| **beta.50** | 2026-12-31 | Map colours: second way "Car directly (DSI)" to compare, and day/night in the debug record | below |
| **beta.49** | 2026-12-31 | Menu: upper edge of the map, to set by yourself | below |
| **beta.48** | 2026-12-31 | 12.3 inch cluster: speed limit sign no longer under the header | below |
| **beta.47** | 2026-12-31 | Menu in 24 more languages (French, Spanish, Italian, Portuguese ...) | below |
| **beta.46** | 2026-12-31 | Map colours follow the car (no clock), speed limit sign as a menu choice | below |
| **beta.45** | 2026-12-30 | Privacy of the log folders, measurement asks the debug switch less often | below |
| **beta.44** | 2026-12-30 | Measurement over time (debug file only), menu logs readable | below |
| **beta.43** | 2026-12-30 | Boot protection counts short starts only after a crash | below |
| **beta.42** | 2026-12-30 | Update without uninstalling (from beta.41), uninstaller for any version | below |
| **beta.41** | 2026-12-30 | Boot protection tolerates short wake-ups | below |
| **beta.40** | 2026-12-30 | Second software train P0883D | below |
| **beta.39** | 2026-12-30 | Clearer screens of the SD cards, documentation rewritten | below |
| **beta.38** | 2026-12-28 | Two faults of beta.37 fixed, frame rate by picture way | below |
| **beta.37** | 2026-12-28 | Follow-up for both clusters after the hints in issue 7 | below |
| **beta.36** | 2026-12-28 | Both clusters in one package (AID 1 and AID 2) | below |
| **beta.35** | 2026-12-28 | One version: the state that drove in cars, arrow start path as default | below |
| **beta.34** | 2026-12-26 | Decoder as its own program, test stages with a result list | below |
| **beta.33** | 2026-12-26 | Four switches for testing the decoder | below |
| **beta.32** | 2026-12-26 | Decoder corrections | below |
| beta.31 | 2026-12-25 | Menu in the radio and cover art in the cluster (experiment) | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.30 | 2026-12-25 | Title and artist in the cluster | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.29 | 2026-12-25 | Factory arrows on, picture size 800×480 | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.28 | 2026-12-16 | Phone picture through the factory encoder; first map picture in a car | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.27 | 2026-12-14 | Test picture in the factory format | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.26 | 2026-12-12 | Display values, carrier limits and start path after the reference behaviour | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.25 | 2026-12-11 | Evaluation of the runs beta.19 to beta.24 in the project owner's vehicle | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.19–24 | 2026-12-08 – 12-11 | Test runs in the vehicle; described in the entry of beta.25 | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.18 | 2026-12-08 | Third radio test evaluated: factory CarPlay first, hooks in levels | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.17 | 2026-12-08 | Second radio test evaluated: hooks through the GOT slot | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.16 | 2026-12-07 | First radio test evaluated, CarPlay hook and factory-like stream | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.15 | 2026-12-03 | Clear diagnosis and a factory-like video stream | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.14 | 2026-12-03 | Protection against boot loops and foreign processes | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.13 | 2026-12-02 | Capture of the factory stream (read-only) | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.12 | 2026-12-02 | Installation that keeps the checksums of the radio | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.11 | 2026-11-12 | Stability: no threads at load time, kill switch, crash marks | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.10 | 2026-11-12 | Video path: two faults fixed that only a real stream showed | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.9 | 2026-11-12 | Description of the second display switchable ("schema B") | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.8 | 2026-11-12 | Start message `0x5200` the iPhone waits for before it sends route data | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.7 | 2026-11-06 | Route-guidance component no longer offered after a rejection | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.6 | 2026-11-05 | Uninstall with verified source, roll-back and final check (checked in a vehicle) | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.5 | 2026-11-03 | Crash of the NavigationServer at start fixed | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.4 | 2026-11-03 | SD package reduced to install and uninstall (checked in a vehicle) | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.2–3 | 2026-11-03 | Installer copes with the small tool set of the radio | [archive](docs/archive/CHANGELOG-beta1-31.md) |
| beta.1 | 2026-11-02 | First public version for the EU unit | [archive](docs/archive/CHANGELOG-beta1-31.md) |

## 0.5.3.25 – work state on `main` – the tile "CarPlay AID" opens the new menu directly, also with a phone connected

0.5.3.24 reached the menu only without a phone: it asked for the App-Connect overview and pressed its button "Settings"; with a phone connected that overview is not shown, the CarPlay picture is. Now the tile uses the way the radio itself has for this.

- **The radio's own way.** The radio can open App-Connect directly on its settings page; its MirrorLink part does that for its key "Settings". It writes the value 2 into one place of the radio's own data store and fires the event of the App-Connect tile of the main menu. The App-Connect part then shows the settings page instead of the overview or the phone's picture, sets the value back itself, and after "back" goes on where it would have gone anyway: to the CarPlay picture with a phone connected, to the overview without one. The tile does exactly these two things, and our part then opens "CarPlay settings" on that page.
- **Read, not guessed.** The way is written in the radio's table of states and transitions and in the program of its MirrorLink, phone and main menu parts. The three table files involved are the same files, byte for byte, in P0879D and P0883D.
- **Kept safe.** Nothing is asked while the radio is on such a way itself (the value is not 0). If the settings page does not come within eight seconds, our 2 is taken back, so that a later press on App-Connect leads where it always led; a value the radio wrote meanwhile is never overwritten. If the radio shows its overview instead, its own button "Settings" is pressed once, as in 0.5.3.24.
- The two additions of 0.5.3.24 in the cluster part (asking for the App-Connect content) are removed again; they are not needed any more.
- **Checked on a computer:** the rule alone and the whole way over stand-ins of the radio's pages (116 checks in the page test); five checks were proven by breaking the code once each. **Not seen in a car.**

## 0.5.3.24 – work state on `main` – the tile "CarPlay AID" leads on to the new menu

The tile "CarPlay AID" of the main menu showed a note only since 0.5.3.23: the menu lives in the App-Connect settings. Now the tile goes there by itself.

- **How.** The radio has no address for its settings page; only the button "Settings" on the App-Connect page leads there. So the tile asks the radio for the App-Connect page (the way the radio's own parts ask for a content), our part then lets that page's own button "Settings" report "released" – once – and on the settings page it opens "CarPlay settings". The note stays on the screen until the radio changes the page.
- **Limits.** With a phone connected the tile does not jump: the App-Connect content is the CarPlay screen itself then, so the note stays and names the way. A button that is hidden or switched off is never pressed. After eight seconds without the expected page nothing more is done. Only on the two HMI builds this package knows.
- **Debug record.** With the debug file each step writes one line starting with `tile:`.
- **Checked on a computer:** the rule alone (button once and never twice, nothing without the tile, end after eight seconds) and the whole way over stand-ins of the two pages of the radio; each check was proven by breaking the code once. **Not seen in a car.**
- The tile stays only during the public beta; in the long run the old entry disappears.

## 0.5.3.23 – work state on `main` – The tile "CarPlay AID" in the main menu shows one note: where the menu is now

Wish from issue 13 (thanks dennisb1): the quick way from the main menu should not just disappear.

- **The tile keeps its name "CarPlay AID"** and stays in the main menu during the public beta.
- **What it shows now:** one note instead of the older pages: "The menu has moved: App-Connect > CarPlay settings. This tile stays only for the time being." In all 27 languages, with the name of the page in that language.
- **Why not a direct jump:** the new menu is drawn inside the radio's own App-Connect settings page. We have not found a proven way yet to make the radio open that page from the tile, and we do not send unproven commands into a radio.
- **The tile will go** once everything runs well; the menu then has one place only.
- The credit line of the original menu stays on the page.
- Test: `MenuSettingsCheck` (the note names App-Connect and the page in eight languages). The page itself is drawn with the radio's classes and cannot be run on a computer; **not seen in a car yet**.

## 0.5.3.22 – work state on `main` – Menu: the row "Instruction position" is gone - its choices are in "Display position"

The second step of putting the rows about the phone's displays together (0.5.3.21 was the first).

- **Gone:** the row "Instruction position" (Top, Left, Right) on the main page. "Left" and "Right" are choices of "Display position" on the page "Advanced"; the instruction itself stands at the top of the chosen area.
- **Cleaned out:** a stored choice of that row and its file are removed at the next start. The CarPlay part no longer reads the file of an earlier version.
- The main page has nine settings now. Texts of the row left all 27 languages.
- Tests: `MenuSettingsCheck` (no row, no setting, the kept value and its file are gone), `StockPageCheck` (17 rows), language test (counts).
- Not driven in a car yet.

## 0.5.3.21 – work state on `main` – Menu: one row for the place of the phone's displays - Small, Large, Left, Right, Off

No cluster names its view to the radio (0.5.3.20), so the place of the phone's turn card and arrival time is now a plain choice by hand, the same for both cluster sizes.

- **Row "Display position"** (page "Advanced"), new choices:
  - **Small** (as delivered): between the round dials. Every view of the cluster shows it. 12.3 inch: columns 127 to 673 (as before). 10.25 inch: columns 365 to 645.
  - **Large**: the wide area of the full map view. 12.3 inch: columns 64 to 736. 10.25 inch: columns 154 to 858.
  - **Left**, **Right**: one half, as before.
  - **Off**: the phone draws the map alone, whatever "Map view" says.
- **Gone:** the choices "Automatic" and "Centre" of this row (a stored one counts as "Small"), and the switch "Follow the cluster view (test)" - it has had no effect in any car. Its stored value and its file are removed at the next start.
- The choice needs a new connection of CarPlay, which the radio makes by itself, as before.
- Texts: "Small" and "Large" in all 27 languages; the translations are not reviewed by native speakers.
- **Not driven in a car yet.** "Large" on the 12.3 inch cluster is estimated from a video of the factory map; on the 10.25 inch cluster it is the area tetesh/mst2-delphi-mod describes.
- The row "Instruction position" stays for now; merging it is the next work state.
- Tests: `display_host.c` (large on both clusters, off), `MenuSettingsCheck` (five choices, old values count as small, the removed switch is cleaned out).

## 0.5.3.20 – work state on `main` – 10.25 inch cluster: the phone's displays sit between the round dials

Report with photos from a car with the 10.25 inch cluster (issue 13, thanks dennisb1): in the view with the round dials the phone's turn card lay behind the left dial, because the phone placed it at the left edge of the whole picture.

- **What the logs of all cars show:** no cluster has named its view to the radio so far (three cars, both cluster sizes). So the row "Follow the cluster view (test)" has had no effect in any car, and the view cannot be followed this way.
- **What changes:** on the 10.25 inch cluster, with "Display position: Automatic", the phone is told the window between the dials as the place for turn card and arrival time: columns 365 to 645 of 1010. Both views of the cluster show this window. Upper and lower edge and the picture itself stay as they were.
- **Where the numbers come from:** the values tehfalcon/mst2-nar-carplay-maps drove on this cluster (365, width 280); tetesh/mst2-delphi-mod names nearly the same window (376 to 636). Thanks to both.
- **For the full map view:** "Left" and "Right" of the same row place the displays beside the middle, as before.
- **12.3 inch cluster:** nothing changes.
- **Not driven in a car yet.** The navigation app still decides what it draws; a window this narrow can make an app leave a display out.
- Tests: `display_host.c` (the window, a menu choice stays, the 12.3 inch cluster is not touched), proven by breaking the rule once.

## 0.5.3.19 – work state on `main` – map view "Automatic": now really switches

Reported from a car with 0.5.2 (issue 14, with logs): with map view "Automatic" the instruction box of the phone stayed on the map beside the arrow of the cluster for the whole drive.

- **What the log shows:** the radio drew its arrow, the choice said "auto", but the small file in which our part tells the CarPlay part "map only now" was never there, and the note of its first write is missing. The CarPlay part therefore never asked the phone for the map alone (`mode_url_changes=0`).
- **Cause, most likely:** that file was written through a temporary file and a rename, and the RAM folder of the radio cannot rename a file. On a computer the rename works, so every test was green. Our other writers in that folder write directly or fall back to it; this one did not.
- **Now:** where the rename does not work the file is written directly. It is two bytes; the reader takes the first one.
- **This means:** "Automatic" has probably never switched in any car since it exists (0.5.2). With this state the phone should show the map alone as soon as the cluster draws the arrow, and its instruction cards again ten seconds after the arrows stop.
- **Not verified in a car.** Test: with the rename switched off the letter arrives and nothing is left behind. Counter-proof: without the direct write the test fails.
- Thanks to worth1g for the drive, the photos and the exact observation.

## 0.5.3.18 – work state on `main` – title in the cluster: repeated regularly

One car reported that the title in the cluster did not follow a new track. We looked at how the other MST2 project with title and cover in the cluster does it (xPaiiN/mst2-carplay-vc, read only, nothing copied - thank you for the open documentation).

- **There:** the title is not only sent on a change; a ticker lets the radio send its status again at least once a second. A status the cluster missed or dropped is made up for at once.
- **Here until now:** sent on a change, and since 0.5.3.13 once more after the source switch of the cover part.
- **Now:** while CarPlay plays and a title is known, the radio's own function sends its status again every third second, also when nothing changed. Nothing else changes: same texts, same source, the radio's own function does the sending.
- With the debug file the repeats are counted in `track_resent`.
- **Not verified in a car.** Tests: the rule for every condition. Counter-proof: without the condition "CarPlay plays" the test fails.

## 0.5.3.17 – work state on `main` – map colours: the way of the other projects

Two cars reported: map on the radio light by day, map in the cluster dark. We compared with the other projects that show a CarPlay map in a cluster (read only, nothing copied; thanks to luka-dev and costyn33l for publishing their work).

- **What they do:** two things. The flag `nightMode` as a real yes/no in the cluster display's entry of `/info`, and the command `setNightMode` repeated with the ID of the cluster display. The stable release of luka-dev/mib2q-carplay-rgi does exactly this, and so does costyn33l's package for this radio.
- **What we did on top:** four appearance fields in that entry and the commands `mapAppearanceUpdate` / `uiAppearanceUpdate`. No other project sends them. They came in on 2026-12-27 in the same step as the `nightMode` flag, so the two things above never ran alone in a car with our package.
- **Now:** the appearance part is **off as delivered**. Day and night reach the phone by the two things above only. A file `/dev/shmem/mst2-eu-feat-appear` that starts with `1` turns the appearance part on again (then with the fixed marking of 0.5.3.16).
- **Honest:** not verified in a car. With the appearance part on and the phone's CarPlay appearance on "Automatic" both maps followed the lights in one car (issue 11); whether they do so without it, and what "Always Dark" on the phone does then, must be seen in a car.
- **Correction to 0.5.3.11 and 0.5.3.15:** the tester's report was a dark cluster map by day, not a light map at night. We had read the brightness number of the picture wrongly (about 60 to 90 is a dark map, about 195 to 230 a light one).
- Tests: off without the file, off with `0`, on only with `1`. Counter-proof: with "on unless 0" the test fails.

## 0.5.3.16 – work state on `main` – map colours: fixed for the cluster map

Reports from two cars: map on the radio light by day, map in the cluster dark, although our part sent "day" and the phone accepted it.

- **Before:** the colour of the cluster map went to the phone marked "the user's" (value 1). A phone may then prefer its own CarPlay appearance; with "Always Dark" it kept the cluster map dark while the radio's map followed the lights.
- **Now:** it goes out marked "always" (value 2), so the cluster map shall show what the car says: the day/night value and, since 0.5.3.15, the low beam. In the event log the value reads 4 (light) or 5 (dark) instead of 2 or 3.
- **Honest:** the meaning of the numbers is our reading of Apple's description; that "always" wins against the phone's own choice has not been seen in a car. Someone who set "Always Dark" on purpose gets a light cluster map by day with this state.
- Tests: the value sent in both cases. Counter-proof: with the old value the test fails.

## 0.5.3.15 – work state on `main` – map colours: low beam on = dark map

Owner's rule: the lights of the car decide the colours of the map. Until now our part followed the radio's day/night value alone (the value the factory map in the cluster uses). A tester reported that day and night did nothing (corrected in 0.5.3.17: it was a dark cluster map by day); in his logs that value said "day" while the map was on.

- **New rule:** the map gets the night design when the day/night value says night **or the low beam is on**. It gets the day design when the value says day and the low beam is off.
- **A car that does not deliver the low beam changes nothing:** then the day/night value alone counts, as before. The factory software of this radio does not ask for the low beam, so no car has shown yet whether it arrives.
- **Good to know:** with the low beam on by day the map is dark by day as well. Daytime running lights are not the low beam.
- **No menu row.** CarPlay's own appearance setting on the phone ("Always Dark") still wins, as before.
- **With the debug file** every change of both values is written to the event log, and the low beam with the radio's validity number to `mst2-eu-light.car`.
- **Not verified in a car.** Tests: the rule for every pair of values; on by day; off while the value says night; not known any more; before the service answered; a failed write is made up for. Counter-proof: without the low beam in the rule the first test fails.

## 0.5.3.14 – work state on `main` – menu rows "Zoom cluster map in / out"

Found in a log folder from a car with 0.5.2: the tester pressed the keys of the steering wheel, but the cluster never asked the radio for a zoom step (counter 0 in two drives; in another car the same counter shows the steps and the zoom works). Our part only passes on what the cluster asks for. Not every steering wheel has a zoom key.

- **New in "CarPlay settings", under "Keys":** two rows, "Zoom cluster map in" and "Zoom cluster map out". One press is one step for the phone's map in the cluster, on the same way as the keys of the steering wheel.
- **An action, not a setting:** it acts at once, the page stays, nothing is stored, no new connection.
- **"In" always zooms in**, also when the row "Steering wheel zoom" is set to "Reversed". With "Off" both rows are grey.
- **Limits:** the phone knows steps only, no fixed level. Waze does not react to zoom commands, as before.
- **Texts in all 27 languages** of the menu (24 text files, 123 texts each now). **New debug counter** `zoom_menu`.
- **Not verified on a radio:** how the two rows look on the page. They use the same building block as "Reset settings".
- **Tests:** both rows below the wheel row; a press is one step, the page is not left; grey and without effect while the zoom is off; the step is turned first when the wheel keys are reversed. Counter-proofs fail as they should.

## 0.5.3.13 – work state on `main` – the title goes out again after a source change

A tester reported that the title in the cluster does not follow the music. His log shows the first title and eight covers handed over without an error - and at every new track this order: first the new title goes to the cluster, then our cover part tells the cluster the source anew ("CarPlay", a moment later "USB" again, so that the cluster asks for the cover).

- **The suspicion:** a cluster that empties its title line when the source changes stays empty, because the title went out before the change. We cannot see the cluster, so this is not proven.
- **Now:** after every such change of the source the radio's own title function is asked to send once more. It sends at once or notes it for its own short pause, as with every title.
- **New debug counter** `track_resent`: how often that happened. With `track_changes` and `track_handed` (0.5.3.10) the next log shows whether the titles reach the cluster function.
- **Nothing else changed:** picture, arrows and the cover itself are as before. Radio, USB, Bluetooth and Android Auto are untouched, as before.
- **Not verified in a car.** Test: the rule (only after a source change, only while our text is used and CarPlay plays), and the list of counters.

## 0.5.3.12 – work state on `main` – debug: every setting in one file

Owner's wish after reading log folders from cars: a wrong setting must be visible at once. Until now a log folder held the settings as single files, and a row nobody had changed left no file at all.

- **New file** `mst2-eu-settings.txt` in the log folder: every row of the menu with the value that counts right now, also the rows nobody changed, one `name=value` per line, and the cluster the radio recognised (`aid=`).
- **Looked at once a minute**, written only when something changed. Fixed words and numbers only.
- **Only with the debug file** `mst2-eu-debug`. No setting is changed by it.
- **Not in it:** the settings of the phone (for example CarPlay's appearance "Always Dark") and of the radio itself. The phone does not tell them; please keep asking for them.
- **Tests:** one line per row and each row once; rows nobody changed carry their built-in value; after a restart the saved values; written once, again on a change. Counter-proofs fail as they should.

## 0.5.3.11 – work state on `main` – debug: the low beam next to the day/night value

A tester reported a light map in the cluster at night. The logs of his drives show the car's day/night value as "day" while the map was on, so our part sent "day" - correctly for that value. Open question: is this value the right one in every car?

- **What the map colours follow (unchanged):** the radio's own day/night value, the same one the factory map in the cluster uses.
- **New, a record only:** the radio also knows the low beam as a value of its own. The factory software of this radio does not ask for it, so nobody knows yet whether a car delivers it. With the debug file our part now asks for it once and writes every change to `mst2-eu-light.car` and to the event log, together with the day/night value of that moment.
- **Nothing is switched by it.** A log from a car will show whether the two values agree. Only then is it decided whether the map colours should follow the low beam.
- **Without the debug file** nothing is asked and nothing is written.
- **Tests:** content, written once, every change written, the day/night file untouched, a failed write is tried again. Counter-proof: without the "same value" rule the second test fails.

## 0.5.3.10 – work state on `main` – debug: how many titles were handed to the cluster

A log from a car with 0.5.2 showed the first title and eight covers handed to the cluster, yet the tester saw no title there. The record could not say whether the later titles were handed over too: only the first one was noted.

- **New counters** in the debug state of the HMI part: `track_changes` (how often the title, artist, album, cover or play state of the phone changed), `track_handed` (how often our text went out to the cluster function instead of "Apple CarPlay") and `track_errors`.
- **Numbers only.** No title, no artist, no album is written anywhere.
- **Nothing else changed.** The way of the title to the cluster is as in 0.5.3.9.
- **Tests:** the list of counters and the state file are pinned with the three new names at the end; nothing before them moved.

## 0.5.3.9 – work state on `main` – debug: an idle radio no longer wipes the record of a drive

Found in a log folder from a car with 0.5.2: the phone sent every turn with its distance, our part wrote 423 sets of values to the cluster without an error - but the record of which arrow and which distance were written (`mst2-eu-hmi.trace`) held nothing of the drive.

- **Cause:** while nothing is published the record repeated its "nothing shown" line every 10 seconds as a sign of life. The radio stayed on after the drive; after about half an hour the file reached its limit of 16 KiB and was emptied.
- **Now:** while nothing is published the sign of life comes every 5 minutes. While values are published it stays at 10 seconds. And a full file is kept as `mst2-eu-hmi.trace.1` before it starts again, so the card gets both.
- **Only with the debug file** `mst2-eu-debug`, as before. Numbers and fixed words only, no street, no place.
- **Tests:** no sign of life in 20 idle seconds, two in ten idle minutes; four lines in 30 s while values are published; a full file is kept with the first lines of the drive. Counter-proof: with the old rule the first of them fails.

## 0.5.3.8 – work state on `main` – straight-ahead arrow switched off: the phone's card stands in for it

Decided by the owner, found while writing the list of situations; not seen in a car.

- **Before:** with the menu choice "Straight-ahead arrow: never" (or "from 5, 3, 1 km") the cluster shows no symbol while the turn is far - that is what the choice is for. With the map view "Automatic" the map showed no card either, so the next turn was nowhere.
- **Now:** for that stretch the phone is asked for the map with its instruction card. As soon as the arrow of the turn is written to the cluster, the map alone comes back at once. The change to the card waits ten seconds, as every change back does.
- **Unchanged:** the delivered choice "always" (the cluster then always has a symbol), the values written to the cluster, and the other map views.
- **Tests:** six new rows in the list of situations (always / never / from 3 km, far and near), each checked against the real plan, and the whole way far → near. Counter-proof: without the new rule the row "never, turn far" fails.
- [docs/SITUATIONEN.md](docs/SITUATIONEN.md) has the new rows; its open point 2 is done.

## 0.5.3.7 – work state on `main` – a statement of the phone is in the cluster or in the map, never nowhere

Found by reading, not in a car. With the map view "Automatic" the phone was asked for the map alone as soon as turn data arrived. In two cases the radio then had nothing to draw, so the statement was neither in the cluster nor in the map.

- **The cases:** a route whose maneuver type is not known yet or is one the radio has no symbol for; and a rerouting or an ended route when nothing had been drawn before (there is no last frame to hold).
- **Now:** the automatic view asks whether the radio has a symbol to draw. If not, the cards of the phone stay. The cluster values themselves are unchanged.
- **The list of all situations** is a public page now: [docs/SITUATIONEN.md](docs/SITUATIONEN.md), with the open work for arrows, distances and texts.
- **Tests:** a table of 17 situations, each checked twice (the rule, and what the real plan writes for the cluster - the two must agree), plus the order of states. Counter-proof: with the old rule the table fails at "type not known yet".
- **Not changed, to be decided:** with "Straight-ahead arrow: never / from 5, 3, 1 km" the cluster shows no symbol while the turn is far, by the driver's own choice, and the map shows no card either.

## 0.5.3.6 – work state on `main` – information page: the version is readable again

Reported from a car with 0.5.2 ([issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11#issuecomment-8306314989)): the line "Radio and package" of the information page showed "MST2_EU_VW_P087" and no version.

- **Cause:** the value is "MST2_EU_VW_P0879D 0.5.2". The value column of the radio's own row is narrower than the old page was, so the text ended before the version.
- **Now:** the version stands first, then the short name of the software train, for example "0.5.2 P0879D". The longest value fits the column.
- **Tests:** two new checks in the menu settings test (version first; a bare version stays; the longest value fits). Counter-proof: with the old text the test fails.
- **Not seen in a car yet.** From the same report, unchanged: the dark headings (corrected in 0.5.3.2) and the two rows about the place of the phone's displays (main page "Instruction position", page Advanced "Display position") - they are two different things, their names will be made clearer.

## 0.5.3.5 – work state on `main` – menu: shorter names for the rows with a choice, in all 27 languages

Work state on `main`; no download. Fourth correction from the first photos of 0.5.2 in a car. **Checked on a computer only.**

- **What the photos showed:** in a row with a choice the name has only the left half of the row. "Change the view with OK", "Map zoom of the steering wheel" and "Radio screen: scaling (%, iOS 26+)" were cut off ("Change the view with", "Map zoom of", "Radio screen:").
- **Now, names:** every name that stands beside a value has at most 20 characters, every value at most 18, in all 27 languages (142 names and 16 values were shortened). Examples: "OK key: view", "Steering wheel zoom", "Upper map edge", "Lower map edge", "Display position", "Instruction position"; on the information page "Arrow data".
- **Now, the radio's own screen:** the row is called "Scaling (%)" and stands under its own heading "Radio screen (iOS 26+)". As before it works only from iOS 26 on.
- **The French texts** that a contributor corrected are shortened in the same way where they were too long.
- **Not known before a car shows it:** the exact width of the two halves. The limits come from the photos (a name of 22 narrow letters fitted, one of 22 wide letters did not).
- **Checked on a computer:** a new test reads all 27 languages and fails on any longer name or value; with a tighter limit it fails, as it should.

## 0.5.3.4 – work state on `main` – debug only: where the radio puts the rows and their parts

Work state on `main`; no download. Only with the debug file `mst2-eu-debug` on the card; without it nothing is written. **Checked on a computer only.**

- **Why:** on the first photos of 0.5.2 from a car our row "CarPlay settings" sits too high on the App-Connect page, close to the title. The photos do not tell why, and the logs so far hold names only, no places. We do not correct this on a guess.
- **What is written:** once per start of the radio for the App-Connect page and once for the first page of ours: the place and size of the list, of each of its rows (shown or hidden), and of the parts of our first two rows - the names the maker of the radio gave them, and numbers. No texts, nothing of the car, the phone or the drive.
- **What we need:** one log folder of card 1 with the debug file, after the App-Connect settings and "CarPlay settings" were opened once.
- **Checked on a computer:** two more checks in the page test; without the record it fails.

## 0.5.3.3 – work state on `main` – menu: a row to a further page is a plain button

Work state on `main`; no download. Third correction from the first photos of 0.5.2 in a car. **Checked on a computer only.**

- **What the photos showed:** "Advanced", "System", "Information" and our row "CarPlay settings" on the radio's App-Connect page carried the small arrow that stands for a list of values. On the App-Connect page that arrow even stood apart from the row.
- **Now:** a row that leads to a further page is a plain button, as in the radio's own menus. The arrow stays with the rows that have a choice.
- **Still open:** on the App-Connect page our row sits too high, close to the title. The photos do not tell why; see 0.5.3.4.
- **Checked on a computer:** the page test expects the plain button; with the old rule it fails.

## 0.5.3.2 – work state on `main` – menu: headings in the colour of the page title

Work state on `main`; no download. Second correction from the first photos of 0.5.2 in a car. **Checked on a computer only.**

- **What the photos showed:** the headings of our pages ("Map in the cluster", "Arrows and texts", "Steering wheel keys", "Further", "Picture and speed") could hardly be read. A heading is a row of the radio without its frame; the name kept the colour a row has on its frame, and without the frame that colour stands on the dark page.
- **Now:** a heading is written in the colour the radio uses for the title of the page.
- **Unchanged:** every other row keeps the colour the radio gave it; rows that cannot be changed stay grey.
- **Not known before a car shows it:** whether the colour alone makes the headings as clear as the radio's own (for example "MirrorLink" on the same page).
- **Checked on a computer:** one more check in the page test; without the new rule it fails. After leaving the page the colour is the radio's again.

## 0.5.3.1 – work state on `main` – menu: the name of a row with nothing on its right uses the whole row

Work state on `main`; no download. First correction from the first photos of 0.5.2 in a car. **Checked on a computer only.**

- **What the photos showed:** a row of the radio has two halves, the name on the left and a value on the right, with a thin line between them. Our rows used the left half for the name also where nothing stands on the right. Longer names were cut off ("Arrival time in", "Picture directly,", "Reset"), and the thin line stood in the middle of switches, of rows that lead to a further page and of headings.
- **Now:** a row with nothing on its right - a switch, a row to a further page, a heading, the row "Reset settings" - gives its whole width to the name, up to the place where the value of the radio's row ends, and the thin line is hidden there.
- **Unchanged:** rows with a choice keep the look of the radio: name, line, value, arrow. Their names are still too long in places; that is the next step.
- **As before:** everything changed is put back when the page is left.
- **Checked on a computer:** the page test has three more checks (heading, switch, choice); with the new rule switched off it fails.

## 0.5.2 Public Beta – 2027-01-02 – the menu where it belongs, map view "Automatic", the cluster always gets its values

**Thank you** to everybody who sent drives, photos, settings and log folders, here in the issues and in the Telegram group. Most of this version answers what you reported or asked for.

**Honest note:** nothing of 0.5.2 has run on a radio yet. It is a big step (22 work states). It was rehearsed on a computer with the real packages for both software trains: new installation, update from the released 0.5.0 and 0.5.1, the same card again, uninstall, card 2 across the versions, and the way back to 0.5.1. **0.5.1 Public Beta stays available** as the version that runs in cars.

**How to get it**

- **New installation:** with card 1 (radio free of every earlier version up to beta.51 and of other packages).
- **Update from 0.5.0 or 0.5.1 Public Beta:** card 1 of 0.5.2 updates in place. Nothing is uninstalled, the menu settings stay (except the removed rows; the map view is set to "Automatic" once), the backup of the original files is not touched, the four system files are the same and are left alone.
- **Uninstall:** card 2. Nothing remains. Card 2 of 0.5.2 also fits 0.5.0 and 0.5.1, and their cards 2 fit 0.5.2.
- Work states built from `main` (0.5.2.1 to 0.5.2.22) are updated in the same way.

**Back to 0.5.1, if something does not work**

0.5.2 is a big step. If something does not run cleanly in your car, go back like this - and please tell us what happened:

1. Uninstall 0.5.2 with **card 2** (steps below). The radio is then on its original files; nothing of 0.5.2 remains. Your menu settings are gone with it.
2. Install [0.5.1 Public Beta](https://github.com/Matze89x/mst2d-carplay-aid/releases/tag/v0.5.1) with its card 1, like a new installation.

Do not put card 1 of 0.5.1 onto a radio that still carries 0.5.2: a package only updates upwards and refuses (RED, nothing changed). This way back was rehearsed on a computer with the real packages.

**What is new** (every single step: the sections 0.5.2.1 to 0.5.2.22 below)

**The menu moved to where it belongs**

- **New place:** Menu > App-Connect > Settings, as one more row **"CarPlay settings"** on the radio's own page. It is drawn with the radio's own rows (frame, font, arrow, tick), so it looks like the other settings of the car. Name and rows in all 27 languages.
- **A choice acts at once.** No "Save", no "Discard".
- **Tidied:** one main page with the headings "Map in the cluster", "Arrows and texts", "Steering wheel keys", and the pages "Advanced" and "System". "Reset settings" asks before it resets.
- **The old tile "CarPlay AID" in the main menu stays for now** as the way back, until cars confirm the new place. Please tell us whether the new row appears and send a photo of it.
- The idea of putting own rows onto the radio's page comes from [xPaiiN/mst2-carplay-vc](https://github.com/xPaiiN/mst2-carplay-vc) (MIT) - thank you. The code is our own; the package still holds no file of the radio.

**New choices**

- **Map view "Automatic" - now the delivered setting, also after an update:** as soon as the phone sends turn data, it is asked for the map alone; arrow, street, lanes, remaining distance and arrival then stand in the dials and in the line above the map, and nothing stands twice. Without turn data (for example Waze) the phone shows its own cards in the map. Who chooses another view by hand keeps it; "Reset settings" gives Automatic.
- **The cluster gets its values on every drive with turn data**, whatever the map shows - also in the view "With instructions" (arrow and street then stand twice there, by your own choice).
- **The row "Arrival time" is now called "Arrival time in the map":** it only switches the field the phone draws inside the map picture. The arrival time in the line above the map comes from the cluster.
- **For fault finding (only with the debug file):** a small record says with Y/N marks which values reached the cluster, and which app guided (`hook_mst2-eu-hmi.flags`). No street names in it.
- **Turn arrow:** standard / earlier / always. **Straight-ahead arrow:** always / from 5, 3 or 1 km / never.
- **Position of the displays:** automatic / left / centre / right.
- **Follow the cluster view (test), 12.3 inch:** with small dials and the wide map the phone may put its displays further out. On as delivered; it acts only when the cluster names its view, otherwise everything is as before. If the displays sit wrong, switch it off and tell us.
- **Display scaling of the radio's own screen** (100 to 125 %): the phone draws smaller, more fits on the screen. **Works only from iOS 26 on**; older versions ignore it. Idea: xPaiiN/mst2-carplay-vc.

**Gone**

- **The speed limit sign of the phone** is no longer offered; the radio and the car show the limit themselves. With it went the rule that pushed the displays down on the 12.3 inch cluster.
- **The row "Language":** the menu always speaks the language of the radio.
- **The three music switches:** title, artist and cover in the cluster are always on.
- **The row "Map colours":** the colours of the map go by the car, as the factory navigation does. Who wants the map always dark sets that on the phone, in the CarPlay settings ("Appearance").
- Stored values of the removed rows are cleaned out at the update.

**Cards**

- Card 1 left in: the system log is no longer on the card many times.
- A start that only writes logs shows its own picture "LOGS ONLY" instead of green.

**Good to know:** the zoom keys of the steering wheel work in Apple Maps and Google Maps, not in Waze (the phone takes the command, Waze does not act on it).

## 0.5.2.22 – work state, part of 0.5.2 Public Beta – the cluster gets its values also in the map view "With instructions"

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.**

- **Until now:** while the phone drew its own instruction cards in the map (view "With instructions"), our arrow part held everything back - no arrow, no street, and also no remaining distance and arrival in the line above the map.
- **Now:** the values for the cluster are written whatever the map shows: arrow, distance, street, lanes, remaining time, remaining distance, route state. The line above the map and the dials are filled on every drive with turn data.
- **What that means for "With instructions":** arrow and street stand twice there - in the map from the phone and in the dial from the radio. That is the choice of whoever sets this view by hand. The delivered view "Automatic" asks the phone for the map alone as soon as turn data arrive, so nothing stands twice there; "Map only" likewise.
- **Unchanged:** nothing is written while the factory navigation guides, with the switch "Arrows of the radio" off, or without turn data from the app.
- **Checked on a computer:** the test of the whole circle (all 24 combinations of the menu) now expects the values in the cluster for all three views; with the hold-back put back it fails.

## 0.5.2.21 – work state, part of 0.5.2 Public Beta – fault fixed: map view "Automatic" never left the cards of the phone

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.**

- **The fault (in the work states 0.5.2.10 to 0.5.2.20, found by reading our own source, no car has shown it):** "Automatic" starts with the cards of the phone. While the phone draws cards, our arrow part holds its values back (so that nothing is shown twice). "Automatic" waited until the radio *showed* its arrows before it asked for the map alone - but they were held back for exactly that reason. The two rules waited for each other: the cards stayed for ever, and the cluster got neither arrows nor the values of the line above the map (remaining distance, arrival).
- **It weighed more since 0.5.2.18,** because "Automatic" became the delivered value there.
- **Now:** "Automatic" asks for the map alone as soon as turn data of the phone arrive *that may be drawn* - whether they are held back at that moment does not count. With the map alone nothing is held back any more: arrows, street, lanes, remaining distance and arrival go to the cluster.
- **Unchanged:** back to the cards of the phone after ten seconds without turn data; the choices "With instructions" and "Map only" work as before.
- **Checked on a computer:** the whole circle (cards - turn data - map alone - arrows free - no data - cards again) as a test; with the old rule put back the test fails.
- **New test of the whole circle for every combination of the menu** (`CircleCheck`, 126 checks): the three map views x arrows of the radio on/off x turn data yes/no x factory navigation guides or not, run through the real rules together, tick by tick. It checks: never the cards of the phone and our values in the cluster at the same time; who shows the guidance; that arrow, distance, street, remaining time, remaining distance and route state are all written when the cluster is served; that nothing flips. With the old rule it fails too.
- **Still to be seen in a car:** whether the phone redraws at once when it is told the other form during a drive.

## 0.5.2.20 – work state, part of 0.5.2 Public Beta – menu row "Arrival time" is now called "Arrival time in the map"

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.** Only a name changes.

- **Why:** the row was misread as the switch for the arrival time in the line above the map. It is not: it only switches the small arrival field the phone draws **inside the map picture** (in the view with instructions).
- **The arrival time in the line above the map** comes from the cluster itself, fed by our arrow part (switch "Arrows of the radio"). This row does not touch it.
- **Renamed in all 27 languages.** The setting, its stored value and what it does are unchanged.

## 0.5.2.19 – work state, part of 0.5.2 Public Beta – debug: a yes/no record of what reached the cluster, with the app that guides

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.** Nothing changes in what is shown.

- **Why:** when a tester writes "no arrows" or "the line above the map is empty", we had to guess which app was used and whether a route was running at all.
- **New, only with the debug file `mst2-eu-debug` on the card:** a small record `hook_mst2-eu-hmi.flags` beside the number trace. One line per change (at most one a second) and one every 60 seconds, never more than 8 KiB:
  `c=100000 nav=y ps=1 app=Google_Maps arg=y st=y sg=n ln=n rs=y cp=y map=n`
- **What the marks say** (y = yes, n = no, - = not known):
  - `nav` the guidance of the phone is to be shown; `ps` the route state of the phone as a number (0 none, 1 set, 2 arrived, 3 loading, 4 locating, 5 rerouting, 6 on the way to the route)
  - `app` the app that sends the route data; `arg` that app says it gives turn data
  - `st` a street, `sg` a sign text, `ln` lanes were handed to the cluster; `rs` the cluster was told "a route is shown"
  - `cp` the radio was told "the phone guides" (its note "navigation on the mobile device"); `map` the phone owns the map place of the cluster
- **Where app and `arg` come from:** two fields of the phone's route message that our reader knew but did not take (19 and 20). They are passed on in the state file as `app=` and `apprg=`. **Whether every phone and every app sends them is not known;** without them the record says `app=- arg=-`.
- **Privacy:** no street, no destination, no position - yes/no marks, one number and the name of the app. Of the name only letters, digits, dot and dash pass, at most 31 characters.
- **Without the debug file nothing is written.** Card 2 removes the file like every other RAM file of ours.
- **Not in the record:** whether the factory navigation knows the current street (the middle of the line above the map). Asking that service from the reader thread is a risk we do not take without a car.

## 0.5.2.18 – work state, part of 0.5.2 Public Beta – map view "Automatic" as delivered, and for everybody once at the update

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.**

- **What "Automatic" does** (built in 0.5.2.10, until now an experiment that had to be chosen): while the radio shows its own arrows - the line above the map with distance, street and arrival time, and the arrow in the dial - the phone is asked for the map alone. Its instruction card and its arrival field would say the same a second time. Without turn data (a map app that sends none, the arrows switched off, no route) the phone shows its own cards again.
- **New: it is the delivered value.** A new installation starts with "Automatic".
- **New: at the update everybody is set to "Automatic" once.** A view kept by an earlier version ("With instructions" or "Map only", also from the OK key of the steering wheel) is taken out of the store at the first start. The other settings stay.
- **An own choice afterwards counts and is kept:** who sets "With instructions" or "Map only" again in the menu, or changes the view with the OK key, keeps that over restarts and later updates.
- **"Reset settings"** gives "Automatic".
- **What stays in the picture in any case:** what the map app draws into the map itself - the route, small arrows on the road, street names.
- **Honest state:** no car has shown "Automatic" yet. If the cards are missing where you want them, choose "With instructions" and tell us, with a photo if possible.

## 0.5.2.17 – work state, part of 0.5.2 Public Beta – the menu row "Map colours" is gone

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.**

- **Removed:** the row "Map colours" (Automatic, Car directly (DSI), Always light, Always dark) with its texts in all 27 languages. The menu has one row less on its first page.
- **Why:** the phone has this choice itself. In the CarPlay settings of the phone (the Settings app on the CarPlay screen, "Appearance") the map can be set to always dark or to automatic. A second row in the radio for the same thing only confused.
- **What applies now:** the colours of the map go by the car, as the factory navigation does (its day/night design: lights, light sensor, tunnel). Never a clock, a date or a place. The radio still reads the car's day/night value and passes it on to the phone; nothing of that part changed.
- **A stored choice is cleaned out:** what an earlier version kept for this row leaves the store at the next start, and its switch file is removed. A radio that was set to "Always light" or "Always dark" follows the car again after the update.
- **Not known:** whether the phone's own setting "always dark" also reaches the map in the cluster, or only the radio's screen. No car has shown that yet.
- **For fault finding** the switch file `/dev/shmem/mst2-eu-feat-night` is still read by the CarPlay part when somebody puts it there by hand (see `docs/SCHALTER.md`); the menu does not write it any more and removes it at the next start.

## 0.5.2.16 – work state, part of 0.5.2 Public Beta – 12.3 inch: the phone's displays follow the two views of the cluster (test, with a menu switch)

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.**

- **What it is for:** the 12.3 inch cluster has two views - big dials with a narrow map, and small dials with a wide map. With the wide view the phone may put its turn card and arrival time further out. Picture size, resolution and rate stay the same; only the area the phone keeps free changes.
- **New menu switch "Follow the cluster view (test)"** (Advanced, under "Display area"), in all 27 languages. **On as delivered.** Changing it connects CarPlay again.
- **Switched off, everything is as before:** the radio does not ask the cluster for its view and the phone is told one area.
- **Switched on, nothing changes either unless the cluster names its view:** the radio asks its cluster service once for the view. Only when the cluster has answered with "normal" or "large" is the phone told a second, wider area at the next connection, and asked to use it while the cluster shows the wide view. A cluster that says nothing leaves everything as before.
- **Until now** this part needed the debug file and a second file `mst2-eu-viewtest` on the card. That file is no longer needed and no longer looked for. The record `mst2-eu-clusterview.log` is still written with the debug file only.
- **10.25 inch cluster:** the phone's displays use the whole width already; the switch changes nothing there.
- **Honest state:** no car has shown yet whether the cluster names its view, nor which number belongs to which view. It is a test; if the displays sit wrong with it, switch it off and tell us, with a photo of both views if possible.
- **Checked on a computer:** the rule (menu off, no answer, unknown number: one area) and the menu row with its file, each with a deliberate fault that the tests catch.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.15 – work state, part of 0.5.2 Public Beta – the menu moves to where it belongs: the App-Connect settings, with the radio's own rows

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Not tested in a car.**

- **Where:** Menu → App-Connect → settings (the page where the radio lists the phone and its own switches). There is one more row there: **"CarPlay settings"**.
- **How it looks:** every row of our pages is a copy of a row of that very page. Frame, font, arrow, tick box, grey for a locked row, scrolling and the rotary knob are the radio's own; nothing is painted by this project. The title of the page shows the name of our page, and the back arrow of the page goes one page back.
- **A choice acts at once.** There is no "Save" and no "Discard" here. A switch changes with one press; a choice opens its values, the current one is ticked, a press takes it and returns. Where the radio must connect CarPlay again for a change, it does so right away.
- **"Reset settings" asks first:** it opens a page with "Reset settings" and "Back"; one press alone changes nothing.
- **Pages:** the same as in 0.5.2.14 – main page with the headings "Map in the cluster", "Arrows and texts", "Steering wheel keys", "More"; then "Advanced" and "System" with "Information".
- **Careful by design:** while the page is open we only lend the radio's hidden row "connection type" our texts. Leaving the page puts back every single thing that was changed. If the page is not exactly as expected – the row missing, or the radio using that row itself – nothing is touched.
- **The tile "CarPlay AID" in the main menu stays for now** and opens the older pages. It goes once a car has shown the new place working.
- **Thanks** to xPaiiN (mst2-carplay-vc, MIT): the idea of using this very row of the settings page comes from there. The code here is written for this project.
- **Checked on a computer:** against a stand-in of the page (71 checks: opening, switching, choosing, resetting, going back, leaving, everything put back); five deliberate faults are each caught. The page has the needed parts in all five skins of software 0879 and of software 0883 (names read from the original packages). **Not checked:** a real radio, how the rows look.
- **What a tester can tell us:** a photo of the App-Connect settings with the new row, and of the page behind it.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.14 – work state, part of 0.5.2 Public Beta – the menu is called "CarPlay settings" and is tidied

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **No setting changes its meaning or its value; only the places of the rows change.**

- **Name:** the page is called "CarPlay settings" (German "CarPlay Einstellungen"), in all 27 languages of the menu. The tile in the main menu still says "CarPlay AID" until the entry moves into the App-Connect settings.
- **One main page** with everything that is used often, under headings:
  - *Map in the cluster:* map on/off, map view, map colours, arrival time, place of the instructions.
  - *Arrows and texts:* arrows of the radio, text for the arrow, turn arrow, straight-ahead arrow.
  - *Steering wheel keys:* change the view with OK, map zoom.
  - *More:* the pages "Advanced" and "System".
- **Page "Advanced":** display area (map section, upper and lower edge, place of the displays), picture and speed (picture directly, pictures per second, scaling from iOS 26 on), long texts.
- **Page "System":** reset settings, information.
- The four former pages (map, arrows, keys, picture) are gone; every row of them is still there.
- **Still to come, as own steps:** rows that look like the radio's own settings pages and act at once without "Save", and the entry inside the App-Connect settings.
- **Not tested in a car.** Checked on a computer: every setting has exactly one row, every page can be reached, the name in the languages.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.13 – work state, part of 0.5.2 Public Beta – two rows for the arrows of the radio: when the turn arrow appears, and the straight-ahead arrow

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Nothing changes unless you choose something.**

- **How it was, and still is by default:** far from the maneuver the cluster shows the symbol "follow the road" with the distance; the turn arrow appears 200 m before (town), 400 m (slow traffic) or 500 m (fast roads, motorway exits).
- **New row "Turn arrow"** (Arrows and texts):
  - *Standard:* as above.
  - *Earlier:* every width twice as far (400 m, 800 m, 1000 m).
  - *Always:* the next maneuver at any distance, also 120 km before.
- **New row "Straight-ahead arrow"** – what is shown while the maneuver is still far:
  - *Always:* the symbol "follow the road" (as before).
  - *From 5 km / 3 km / 1 km:* nothing until that distance, then the symbol.
  - *Never:* nothing until the turn arrow comes.
  - "Nothing" means: no symbol and no distance to the maneuver. Street, remaining time and distance to the destination stay.
- A "keep straight" or "follow the road" that the phone itself sends as a maneuver is always shown.
- **Not tested in a car.** In particular nobody has seen how the cluster looks with the empty symbol. Checked on a computer: the widths, the empty row, the files of the menu.
- Texts in all 27 languages of the menu.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.12 – work state, part of 0.5.2 Public Beta – music in the cluster is always on, its three switches are gone

Work state; it was never a download of its own and is part of 0.5.2 Public Beta.

- **The page "Music" is gone** with its three switches (title and artist, cover art, CarPlay on the MEDIA screen). All three are always on now, as they were by default.
- **A switch that somebody had turned off is on again:** at the next start of the radio its line leaves the stored settings and its small file in the memory is deleted. All other settings stay as they are.
- **What a car has shown:** title, artist and cover art in the cluster (with Spotify, 12.3 inch cluster). **Not seen in a car:** the track of the iPhone on the MEDIA screen of the radio.
- **Not tested in a car in this state.** Checked on a computer: no rows, no page, switches kept "off" are gone after a start and the other stored values are put back.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.11 – work state, part of 0.5.2 Public Beta – the menu always speaks the language of the radio

Work state; it was never a download of its own and is part of 0.5.2 Public Beta.

- **The row "Language" is gone.** The menu takes the language that is set in the radio, as every menu of the radio does. Where we have no texts for a language, it is English.
- **A language chosen in an earlier version is removed:** at the next start of the radio its line leaves the stored settings and its small file in the memory is deleted. All other settings stay as they are.
- **Not tested in a car.** Checked on a computer: no row, a stored choice is gone after a start and the other stored values are put back, the language follows the radio.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.10 – work state, part of 0.5.2 Public Beta – map view "Automatic": no instruction card of the phone while the radio shows its arrows

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **An experiment to be checked in cars; the standard stayed "With instructions" until 0.5.2.18.**

- **The thought:** when the arrows of the radio work, the cluster already shows arrow, distance and street. The instruction card of the phone then says the same a second time, in the middle of the map.
- **New choice under "Map in the cluster → Map view": Automatic.**
  - Turn data arrive and the radio shows its arrows: the phone is asked for the map alone.
  - No turn data (a map app that sends none, for example Waze; the arrows switched off; no route): the phone is asked for the map with its instruction cards.
  - To the map alone at once; back to the cards only after ten seconds without arrows, so that a new route or a silent stretch does not flip the picture.
- **How it is done:** with the two forms of the cluster picture that the phone knows ("map with instructions" and "map only"), the same way the OK key of the steering wheel uses. The safe area is not made too narrow to force it.
- **What is not known yet:** whether the phone redraws at once when it is told the other form during a drive. In logs from a car the phone accepted every such message; one tester reports that Google Maps showed a change only after unplugging and plugging in again. **Please test:** choose Automatic, start a route in Apple Maps, and say whether the instruction card disappears without unplugging; with the debug file the log says "automatic view: …".
- **Arrival time:** stays its own switch. Who wants nothing at all in the picture switches it off.
- **Not tested in a car.** Checked on a computer: the rule (at once to the map, ten seconds back), nothing is written with another choice, the receiver part takes the view from the choice and, with Automatic, from the file of the HMI part.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.9 – work state, part of 0.5.2 Public Beta – the speed limit sign of the phone is no longer offered

Work state; it was never a download of its own and is part of 0.5.2 Public Beta.

- **The menu row "Speed limit sign" is gone**, and the phone is always asked for "no sign". The radio and the car show the speed limit themselves; the sign of the phone sat in the way of the other displays and needed its own edge (see 0.5.2.8).
- **Who had it switched on:** after the update the sign is off. The stored choice of an earlier version is not read any more; nothing has to be changed by hand.
- **What stays:** arrival time, position of the instruction, upper and lower edge, position of the displays.
- **Not tested in a car.** Checked on a computer: the row is not in the menu, a stored "on" switches nothing on, and the receiver part asks the phone for `showSpeedLimit=no` even with an old switch that says "on".
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.8 – work state, part of 0.5.2 Public Beta – the speed limit sign no longer pushes the displays down (12.3 inch)

Work state; it was never a download of its own and is part of 0.5.2 Public Beta.

- **What was wrong:** on the 12.3 inch cluster, "Upper edge of the map: Automatic" kept 60 picture rows free, but **108 as soon as the speed limit sign was switched on** (rule since beta.48, so that the sign stays clear of the second header line the cluster shows during route guidance). Photos from cars show the price: the turn card sits far down in the map.
- **Now:** the switch of the sign moves no edge. "Automatic" is 60 rows on the 12.3 inch cluster, with or without the sign. The 10.25 inch cluster was never touched by the rule and stays as it is.
- **What this can mean with the sign switched on:** during route guidance the sign may sit partly under the second header line of the cluster again. Who sees that chooses a row under "Upper edge of the map" (100 or 120 is about where the old rule put it). Please send a photo of what looks best.
- **A row chosen in the menu stays as chosen**; only "Automatic" with the sign on changes (108 becomes 60).
- **Not tested in a car.** Checked on a computer, also in the receiver part itself with the sign switched on: the safe area stays 127/60/546/318.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.7 – work state, part of 0.5.2 Public Beta – first step of moving the menu into the App-Connect settings

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **Nothing changes for the driver in this step.**

- **The aim:** the entry of our menu is to sit where one expects CarPlay settings, in the App-Connect settings of the radio, and to look like the radio's own menus. Today it sits in the main menu.
- **What is missing for that:** what that screen is called while it is shown and whether it is built from a list with row templates like the main menu. The firmware alone does not say it for sure, and an entry hung into the wrong place of a factory screen is a risk we do not take on a guess.
- **This step, only with the debug file `mst2-eu-debug` on the card:** each screen of the radio that is opened is written once per start into the log of the menu: its short name and, per list, the design names and kinds of its rows (at most 40 screens, 6 lists, 8 rows each). These are names the maker gave the parts. **No text of a screen is read**, so nothing the driver sees or typed gets into the record; odd signs and long names are cut. Nothing of the radio is changed. Without the debug file this part does nothing.
- **What testers can do:** with the debug file on the card, open the App-Connect settings (where CarPlay, Android Auto and MirrorLink are chosen) once, then save the logs as usual.
- **Not tested in a car.** Checked on a computer with stand-ins of the radio's parts: nothing without the debug file, each screen once, also after voice control was used, names cut, the record ends after 40 screens.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.6 – work state, part of 0.5.2 Public Beta – menu row "Reset settings"

Work state; it was never a download of its own and is part of 0.5.2 Public Beta.

- **New row "Reset settings"** on the first page of the menu. It sets every row back to the value this package starts with (map with instructions, colours by the car, 12 pictures a second, edges automatic, scaling 100 and so on). **Nothing is written until you press Save**; Discard takes it back. The language of the menu stays as chosen. In all 27 menu languages.
- **Why:** with more and more rows it is the quick way back when a combination of settings gave a worse picture, and a clear starting point for a report.
- **Not tested in a car.** Checked on a computer: every row goes back to its starting value, nothing is written before Save, after Save the files hold the starting values, the language stays.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.5 – work state, part of 0.5.2 Public Beta – the menu says which map apps zoom

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. Only a text of the menu changed.

- **The hint under "Map zoom of the steering wheel" now says: works with Apple Maps and Google Maps, not with Waze.** The logs of a tester ([issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)) show the whole way working: four steps of the keys, four commands sent, four accepted by the phone. What the phone does with the command is up to the map app: Apple Maps and Google Maps zoom, Waze does not react. Through a wireless adapter the command does not reach the phone. In all 27 menu languages.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.4 – work state, part of 0.5.2 Public Beta – menu row "Position of the displays": left, centre or right

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. The numbers behind it follow the inset table of [tetesh/mst2-delphi-mod](https://github.com/tetesh/mst2-delphi-mod/blob/main/docs/en/PROJECT-projection-settings.md#map-insets): thank you.

- **New menu row "Position of the displays"** on the page of the map: **Automatic** (as before, nothing changes), **Left**, **Centre**, **Right**. It tells the iPhone in which part of the picture it should put its turn card, the arrival time and the speed limit sign: the left half, the middle or the right half of the band between the dials. The picture, its size and the rows chosen with "Upper edge" and "Lower edge" stay. Save connects CarPlay again. In all 27 menu languages.
- **The numbers:** on the 12.3 inch cluster the band is columns 127 to 673 (left 127–400, centre 263–536, right 400–673); on the 10.25 inch cluster columns 154 to 858 (left 154–506, centre 330–682, right 506–858).
- **What it cannot do:** the navigation app decides in the end where it draws and where it puts the vehicle. Apple Maps, Google Maps and Waze may react differently.
- **Not tested in a car.** The halves are calculated, not measured on a cluster; please send a photo with your setting. Checked on a computer: the rule for both clusters (10 checks), the menu row (written, read back, other values refused).
- With a chosen position the second, wider area of the test for the cluster view (`mst2-eu-viewtest`) is not offered.
- **In the logs** (only with the debug file): `display_side` (0 = automatic, 108 = left, 112 = centre, 114 = right).
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place; the setting starts at Automatic. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.3 – work state, part of 0.5.2 Public Beta – display scaling of the radio's own screen (iOS 26 and later)

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. **The idea and the numbers come from [xPaiiN/mst2-carplay-vc](https://github.com/xPaiiN/mst2-carplay-vc) (MIT), wiki page [Main Display](https://github.com/xPaiiN/mst2-carplay-vc/wiki/Main-Display#display-scaling), where it runs in cars on MST2 units. Thank you very much, xPaiiN.** No code was taken over; our package holds no file of the radio, so the same two numbers are changed at another place.

- **New menu row "Radio screen: scaling (%, iOS 26+)"** on the page "Picture and speed": 100 (as from the factory, nothing is touched), 110, 115, 120 or 125. The radio tells the iPhone a larger screen size **in millimetres**; the pixels stay 800 × 480, so the video, the touch positions and the load of the radio do not change. iOS 26 and later then draw smaller, and more fits on the radio's screen (more icons per page, more map). **iOS 18 and earlier ignore the value.** It applies from the next connection on; Save connects CarPlay again. In all 27 menu languages.
- **How:** our CarPlay part rewrites the description of the displays for the phone anyway (for the cluster picture). With a choice other than 100 it now also replaces the size in millimetres of the first display, the radio's own screen: `(mm × per cent + 50) / 100`. A size that is not plausible is left alone, and any value other than the four steps counts as 100. It also works with the cluster picture switched off.
- **In the logs** (only with the debug file): `mainscale_percent`, `mainscale_answers`, `mainscale_not_possible` and the millimetres told.
- **Not tested in a car with our package.** Checked on a computer: the rule (host test, 10 checks), the change inside the real CarPlay part with a stand-in for the phone (6 checks: only a copy of the first display changes, the radio's own data and the other displays stay), the menu row (all steps written, read back, kept over a restart, other values refused), the texts of all languages. What iOS 26 shows at each step is described with photos in the wiki named above.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place; the setting starts at 100. Card 2 removes every version from 0.5.0 on, as always.

## 0.5.2.2 – work state, part of 0.5.2 Public Beta – card 1: a picture of its own on a logs-only start

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. A wish from a tester's report ([issue 14](https://github.com/Matze89x/mst2d-carplay-aid/issues/14)). The programs on the radio are those of 0.5.1; only the script of card 1 and one picture on the card are new.

- **New: a picture of its own on a logs-only start.** With card 1 left in, every start showed the radio's green picture for about ten seconds, which looked like another installation. Now our own picture says **"LOGS ONLY – Nothing was installed or changed"** and takes itself away after a few seconds. If anything needed for it is missing, everything stays as before. **This picture has not been seen on a radio yet.**
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state since in place. Card 2 removes every version from 0.5.0 on, as always.
- **Not checked yet:** the check for it (the picture is shown and removed again, the radio is unchanged by such a start) is written into the card rehearsal, but the rehearsal with freshly built card folders has not run on this state yet; it runs before the next release.

## 0.5.2.1 – work state, part of 0.5.2 Public Beta – card 1: the system log is no longer on the card many times

Work state; it was never a download of its own and is part of 0.5.2 Public Beta. Found by a tester ([issue 14](https://github.com/Matze89x/mst2d-carplay-aid/issues/14)). **The programs on the radio are those of 0.5.1** (the native parts byte for byte, the HMI bundle with the same content, built again); only the script of card 1 changed.

- **Fixed: `sloginfo_aktuell.txt` was on the card many times.** The logger of card 1 wrote the system log into a helper file and renamed it onto `sloginfo_aktuell.txt`, once per round. On the radio's FAT file system the old entry stayed every time, so a run with 205 rounds left 205 entries of the same name (all of one run identical). Harmless for the radio, but it cost card space and made the folder awkward to copy. The file is now written directly, like the other files of the logger, which never had this. Cards written by 0.5.0 or 0.5.1 keep their old repeats; they can be deleted or skipped when copying.
- **Updating:** card 1 of this state updates 0.5.0, 0.5.1 and every work state of 0.5.1 in place. Card 2 removes every version from 0.5.0 on, as always.
- **Not checked yet:** the check for it (each run holds exactly one `sloginfo_aktuell.txt` and no helper file) is written into the card rehearsal, but the rehearsal with freshly built card folders has not run on this state yet; it runs before the next release. Whether the repeats are gone on a radio needs a report from a car.

## 0.5.1 Public Beta – 2027-01-01 – Corrections from the reports and logs of the testers

**Thank you.** More than 20 testers helped on this day alone, here in the issues and in the Telegram group: with drives, photos, settings and log folders. Every point below comes from such a report or was found in such a log. It is a great pleasure to see it work in your cars.

**How to get it**

- **New installation:** as before with card 1 (radio free of every earlier version up to beta.51 and of other packages).
- **Update from 0.5.0 Public Beta:** card 1 of 0.5.1 updates in place. Nothing is uninstalled, the menu settings stay, the backup of the original files on the radio is not touched. The four system files are the same as in 0.5.0 and are left alone; only our own files are replaced, each checked by SHA-256.
- **Uninstall:** card 2, as before. Nothing remains. **Card 2 of 0.5.1 also fits a radio with 0.5.0** (and card 2 of 0.5.0 a radio with 0.5.1). From now on this is a fixed rule: every card 2 from 0.5.0 on removes every version from 0.5.0 on.
- Work states built from `main` (0.5.1.1 to 0.5.1.13) are updated in the same way.

**What is better for everybody**

- **Map colours "Automatic" follow the car during the drive.** Before, the map kept the day/night value of the moment of connection (found in a tester's log: the car changed to its day design, the map stayed dark). No clock, no place.
- **12.3 inch cluster: edges of the phone's cards corrected.** The cards (turn instruction, arrival time, sign) now stand between row 60 and row 378, so nothing lies under the header or is cut off at the bottom. New menu row **"Lower edge of the map"** next to "Upper edge of the map".
- **12 pictures a second are the standard on both clusters** (the factory encoder passes on about 12; more only made gaps). The menu still offers other rates.
- **The cluster picture is asked for a second time per connection.** Helps when the map stayed black after the first connection.
- **A third size of the map view** ("More map +", also centred). Picture size and rate are unchanged.
- **Steering wheel keys:** the menu page says clearly what the zoom does, in all 27 languages.
- **Menu:** the colour test is gone (it was a tool to find a fault).
- **Logs saved from the menu name the installed version** (`mst2-eu-version.txt`).
- **Build:** the standard start path is the one with arrows; the build no longer falls back to the old way.

**Only with the debug file `mst2-eu-debug` on the card (for testers)**

- The record is four times as long, names why processor values are missing and says how light the first picture of a connection is.
- **12.3 inch cluster, first step:** the phone's cards follow the view of the cluster (big dials = narrow map, small dials = wide map), without a menu and without changing the picture size. **It is off in the package as delivered**, because the debug file lies on card 1: it needs the debug file and a second, empty file `mst2-eu-viewtest` in the top folder of card 1. It stays that way until a car has shown that the value arrives and the numbers fit.

**Checked, and what is not**

- Rehearsed on a computer with the real packages for both software trains: new installation, update from the released 0.5.0, the same version again, every refusal, uninstall after an update, card 2 of 0.5.1 on a radio with 0.5.0 and card 2 of 0.5.0 on a radio with 0.5.1 (radio afterwards bit for bit as before).
- The base (0.5.0) is confirmed in cars. At the release 0.5.1 itself had not run on a radio; **since 2027-01-02 the update from 0.5.0 is confirmed in one car** ([report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258)). On red nothing is changed; please send the folder of the card. **A drive with 0.5.1 is reported from one car (2027-01-02, 12.3 inch cluster, [report](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8305643373)):** the map colours follow the car's lights in Apple Maps, Google Maps and Waze, also while driving with automatic headlights; the steering wheel zoom works in Apple Maps and Google Maps (not in Waze); holding OK changes the map view; no stutter, and the logs show no lost picture.
- Still open: "Always light" / "Always dark" changed nothing in one car (no log yet); wireless adapters between phone and radio; `P0883D` and the 10.25 inch cluster have no report with our own package; "Picture directly" does not work on the 12.3 inch cluster.
- The single steps are the entries 0.5.1.1 to 0.5.1.13 below.

## 0.5.1.13 – work state, part of 0.5.1 Public Beta – map colours "Automatic" follow the car during the drive

Found by reading all logs from cars again ([issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11) and others):

- **The fault:** with "Map colours: Automatic" the map took the day/night value the radio gave at the connection and kept it. A later change reached our part only if the phone asked the radio again; the radio's own call for a change was seen in one log of all we have. In one drive of 45 minutes the car went from night design to day design and the map in the cluster stayed dark.
- **The fix:** "Automatic" now takes the car's day/night design read directly from the radio's day/night service (looked at every 5 seconds), as soon as that value is known. Until then, and if it is never known, the radio's value counts as before. No clock, no place.
- **In the three logs that hold both values they agree** at the connection (night design = night, day design = day).
- **The menu:** "Car directly (DSI)" now does the same as "Automatic". The row is left as it is for now. "Always light" and "Always dark" are unchanged.
- **Not changed and not explained by this:** map programs that pick their colours themselves. Photos from one car show Apple Maps light and Google Maps dark in the same hour.
- **The main screen is not touched** by any of this.
- **Logs saved from the menu now name the installed version:** a small file `mst2-eu-version.txt` (software train and package version, nothing else) is put into every `logs-from-menu/run-N` folder. Until now only the folders of the card logger named it; a report made from the menu did not.
- Not run on a radio.

## 0.5.1.12 – work state, part of 0.5.1 Public Beta – the cards follow the view of the 12.3 inch cluster (first step: debug file only)

The 12.3 inch cluster has two views, changed with the OK key of the steering wheel: big dials with a narrow map, and small dials with a wide map. Until now the phone's cards (instruction, arrival time, speed limit sign) always stayed inside the narrow middle.

- **New:** at the connection the phone is told two areas for its cards: the narrow one as before (picture columns 127 to 673) and a wide one (columns 64 to 736). Upper and lower edge are the same in both. While the cluster shows the wide view, the phone is asked to use the wide area; back in the other view, the narrow one. The phone then arranges its cards itself. No new connection, no menu row.
- **The picture does not change:** same size (800 x 480), same rate, same way to the cluster. Only the room for the cards differs.
- **How the view is known:** from the value recorded since 0.5.1.11 (factory names: 1 normal, 2 large). "Large" is taken as the wide view. If the car delivers no value, nothing is sent and everything stays as before.
- **First step, on purpose:** all of this is active only with the debug file `mst2-eu-debug` on the card. Without it the phone is told exactly what it was told before. It is opened for everybody once a car has shown that the value arrives, that "large" is the wide view, and that the wide numbers fit.
- **Not for:** the 10.25 inch cluster (its cards use the whole width already), the menu choice with the cards in the middle, and own numbers in `mst2-eu-display.conf`.
- **In the log:** `updateViewArea sent …` and `updateViewArea answered, status` in the events, counters `view_area_*` in the state file, the view itself in `mst2-eu-clusterview.log`.
- **Not known yet:** whether a car delivers the value; whether this radio's CarPlay software passes the command on as another MST2 project reports from a car; the wide numbers are estimated from a video of the factory map, not measured.
- **Wanted from testers (12.3 inch, with the debug file and the file `mst2-eu-viewtest`):** change the view with the OK key a few times while a route runs, a photo of each view, and the log folder.
- Not run on a radio.

## 0.5.1.11 – work state, part of 0.5.1 Public Beta – record of the cluster's view (debug file only)

The instrument cluster has two views: big dials with a narrow map between them, and small dials with a wide map. The upper and lower edge are the same in both (0.5.1.10); at the sides the wide view has room the phone's cards do not use yet.

- **New, only with the debug file `mst2-eu-debug`:** the radio asks its own cluster service once for the view of the cluster (factory value "display view configuration"; the factory names are 0 unknown, 1 normal, 2 large) and writes every change to `mst2-eu-clusterview.log` (on the card: `hook_mst2-eu-clusterview.log`). The file holds numbers only.
- **Nothing else changes in 0.5.1.11.** The value is not used for the picture or for what the phone is told (from 0.5.1.12 on it is, see above). Without the debug file nothing is asked and the part is not even loaded.
- **Why a record first:** the factory software of this radio never asks for this value, so nobody knows yet whether a car delivers it, and which number belongs to which view. No other project we know uses it.
- **Wanted from testers (with the debug file and, from 0.5.1 on, the file `mst2-eu-viewtest`):** during a drive, switch the cluster between the two views a few times with the OK key of the steering wheel, and send the log folder.
- **Planned after that, not built:** tell the phone the wider area while the wide view is shown, without a new connection.
- Not run on a radio.

## 0.5.1.10 – work state, part of 0.5.1 Public Beta – edges of the cards on the 12.3 inch cluster, new menu row "Lower edge of the map"

From the first photos of 0.5.0 from a car ([issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)), 12.3 inch cluster, view with the two large dials:

- **Upper edge:** with "Automatic" and the speed limit sign off, the area for the phone's cards now starts at picture row **60** (was 52). At 52 the instruction card touched the frame of the cluster's window; at 60 it is just clear of it.
- **Lower edge:** the area now ends at row **378** (was 398). The arrival time panel was cut at the lower edge.
- **New menu row "Lower edge of the map"** (Map in the cluster), like the one for the upper edge: "Automatic", or 0 to 160 picture rows kept free at the bottom. For both clusters, in all 27 menu languages (the 24 further ones not checked by native speakers). The radio connects CarPlay again after Save.
- **The large map view of the cluster** (small dials) shows more of the picture at the sides and below, and the same at the top, as a tester reports. So edges that fit the view with the large dials fit both.
- **Unchanged:** an own choice for the upper edge, row 108 with the speed limit sign on, the automatic edges of the 10.25 inch cluster, the sides.
- **After an update:** who never chose an edge gets the new automatic values; an own choice stays.
- **Not run on a radio.** Measured on photos, not on the cluster itself.

## 0.5.1.9 – work state, part of 0.5.1 Public Beta – steering wheel zoom named in all menu languages, update guide for the 0.5.x line

- **Menu texts:** the row for the zoom and its hint now say in all 24 further languages that the **steering wheel** zoom is meant (English, German and Polish have said so since 0.5.1.1). These translations were not checked by native speakers and their widths were not seen on a radio; corrections are welcome by pull request.
- **Documentation:** [`docs/UPDATE.md`](docs/UPDATE.md) now explains updating with the versions of today (0.5.0 Public Beta and later) instead of beta.41/42. The procedure itself is unchanged.
- **Unchanged:** every native program. Checked on a computer only.

## 0.5.1.8 – work state, part of 0.5.1 Public Beta – 12 pictures a second as the standard on the 12.3 inch cluster

- **What:** without an own choice the 12.3 inch cluster (AID 1) is now offered **12** pictures a second instead of 20, like the 10.25 inch cluster. One menu row for both clusters ("Pictures per second": 10, 12, 15, 20); the standard follows the cluster and the way of the picture by itself, and everybody can still choose another rate.
- **Why (measured in two cars with the 12.3 inch cluster, 0.5.0):** the factory encoder passes on only about 10 to 12 pictures a second, whatever the phone sends. With 16 to 20 from the phone the decoder worked 50 to 71 % of the time and the picture had 32 to 54 gaps longer than 0.2 s in two minutes. With 8 to 12 it was 19 to 24 % and 0 to 7 gaps. So 20 cost processor time for pictures that never reached the cluster.
- **After an update:** a radio without an own choice gets 12 by itself (on the 12.3 inch cluster 20 was the standard and was never stored). An own choice such as 15 stays. Who wants 20 back chooses it in the menu.
- **Unchanged:** with "Picture directly" the 12.3 inch cluster keeps 20 (no decoder works on that way), the 10.25 inch cluster 15.
- **Not known yet:** whether the map feels smoother with 12 in every car. Checked on a computer only.
- **Documentation:** the README now explains the first use: the cluster is recognised once at the first connection and stored, so the second connection starts right (install step 6).

## 0.5.1.7 – work state, part of 0.5.1 Public Beta – documents tidied

- **Tester page** ([`docs/TESTEN.md`](docs/TESTEN.md)) brought to today: both software trains, the condition "clean radio", the package from the releases page, photos and settings asked for.
- **Into the archive:** the instructions and the report form of the tester packages of beta.31 (`docs/archive/tester-beta31/`); the instructions of today are inside the release ZIP.
- No change to the package.

## 0.5.1.6 – work state, part of 0.5.1 Public Beta – the record says how light the first picture of a connection is

Only with the debug file `mst2-eu-debug`; without it this costs one comparison of two numbers per turn of the video part and nothing else.

- **New lines in the event log:** "brightness of the first picture of this connection" and "brightness of a picture 8 s later" (0 dark .. 255 light), for every connection of the phone.
- **Why:** the log folder of a car with a wireless adapter ([issue 13](https://github.com/Matze89x/mst2d-carplay-aid/issues/13)) shows that pictures of the phone arrived while the cluster was black. The brightness was only measured every few minutes, so the log could not say whether the phone had drawn a black picture or the cluster did not show it. Now it can.
- **Load of the record, looked through:** without the debug file the parts write no log and read no clock for it; that was already so and stays so. Nothing was found there that could be saved without a measurement from a car.
- Checked on a computer only.

## 0.5.1.5 – work state, part of 0.5.1 Public Beta – the cluster picture is asked for a second time

- **What:** in every connection the radio now asks the iPhone a second time to show the cluster display, six seconds after the first request, followed by one fresh full picture. Once per connection, never a third time.
- **Why:** a report of 0.5.0 from a car (with a wireless adapter, [issue 13](https://github.com/Matze89x/mst2d-carplay-aid/issues/13)): the cluster stayed empty after the start until the speed limit sign was switched in the menu and saved. That switch does nothing else than send this second request. It may also help the case on cable where the map stayed on "loading" at the first connection ([issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)).
- **How:** the very same way as the menu change, no new one. The address stays the same, so no sign flashes up.
- **Not known yet:** whether the iPhone treats a request with the same address like one with a changed address, and whether the map twitches for a moment at that point. Only a car can show it; with the debug file the event log says "second request for the cluster display".
- Checked on a computer only.

## 0.5.1.4 – work state, part of 0.5.1 Public Beta – tidied up: the build no longer falls back to the old way without arrows

- **For people who build the package themselves:** a target file without the entry `stage.startPath` used to give the old start path `bildtest` - a package with the map but **without the factory arrows**, the fault of the early versions. Now the standard is `kette` (with arrows), as our two target files have set it since beta.35. `bildtest` is only built when asked for by name. Our own packages do not change by this: compared with 0.5.1.3 every file of the package is the same byte for byte, except the Java part (jar), which is packed anew at every build; its source did not change.
- **Looked through for leftovers:** all tests, tools and commands. No test was found that checks nothing any more, and no tool without a user, so nothing was deleted on a guess.
- Checked on a computer only.

## 0.5.1.3 – work state, part of 0.5.1 Public Beta – one choice less in the menu

- **"Colour test" is gone from the row "Map colours".** It was a tool to find a fault and confused more than it helped. Left are: Automatic (the car's lights, the standard), Always light, Always dark, Car directly (DSI). A radio that had the colour test stored goes back to Automatic after the update.
- **Still there on purpose:** "Car directly (DSI)", "Picture directly" and "Pictures per second". Two cars report a working change between day and night, but we do not know yet with which choice; the reports decide which way stays. Nothing was removed on a guess.
- Checked on a computer only.

## 0.5.1.2 – work state, part of 0.5.1 Public Beta – the record with the debug file holds more

Only with the debug file `mst2-eu-debug` on the card; without it nothing of this runs. Checked on a computer only.

- **Event record four times as long** (96,000 instead of 24,000 bytes, in the memory of the radio). In the first report of 0.5.0 from a car the record was full after the fourth of nine connections, so the later changes of the picture rate were missing. The record of the last drive in the radio still takes the newest 24,000 bytes.
- **Measurement, line "cpu": the reason when a value is missing.** In that report every value was "-". The line now ends with `why=` and a number when a processor time could not be read: 1 = the radio does not offer the call `ClockId`, 2 = not `ClockTime`, 4 = `ClockId` refused, 8 = `ClockTime` refused (the numbers add up). A decoder program that does not run is no reason.
- Looked at and **not** changed, because the logs of that drive prove no fault: day/night (night is proven from the car to the picture; the car's "day" came after the phone had gone), the picture rate (with 12 fewer long gaps but fewer pictures, with 20 the other way round; needs a comparison in one car), the first connection after installing (not recorded).

## 0.5.1.1 – work state, part of 0.5.1 Public Beta – a third size of the map view

This is the state of `main`. Work states carry a fourth number (0.5.1.1, 0.5.1.2 ...); when they are ready they become **0.5.1 Public Beta**. No package of a work state is offered. A radio that carries one (built from `main`) is updated in place by the later work states and by 0.5.1. Checked on a computer only, nothing of it has run on a radio.

- **Menu, "Map view": a third size.** Two new choices, "More map +" and "Centre + more +". They tell the phone a still larger display in millimetres (1.6 times instead of 1.3 times), so the phone draws smaller writing and more map. The number of pixels, the rate and the way of the picture do not change. 12.3 inch cluster: 309 x 186 mm, 10.25 inch cluster: 390 x 146 mm. The numbers are computed, not tried in a car. In all 27 languages (the new choices carry a "+").
- **Menu, page "Steering wheel keys": clearer texts.** The row "Zoom" is now called "Map zoom of the steering wheel" and says what it does: the zoom of the map on the steering wheel zooms the map of the iPhone; "Reversed" turns the direction round, "Off" leaves the keys alone. The function is unchanged. The longer hint is in German, English and Polish; the other languages keep their short hint.
- **Version numbers:** the installer shows "0.5.1.1 work state"; the number stands in `package.json` (`version` = the coming release, `workState` = the fourth number).
- **Update:** from 0.5.0 with card 1 (`install.sh` of this state), new installation as before. A setting file written by this state with the new choices is refused by 0.5.0 as a whole (it then uses the numbers of the cluster); choose one of the four old views before you go back.

## 0.5.0 Public Beta – 2026-12-31 – A new line: the package holds no file of the radio

Version number: `0.5.0`. The next versions are 0.5.1, 0.5.2 and so on; 1.0.0 is kept for the release that is stable in cars. What runs in the car (picture, arrows, menu) is the same as in beta.51; the libraries and the menu are unchanged. Changed is how the package gets onto the radio and off it again.

**Why**

- Up to beta.51 the package carried four files of the radio in changed form (and the uninstall card carried the originals). Such a package cannot be offered as a public download; it was handed out privately, and people who did not get it built their own, sometimes with other tools. Several fault reports came from such builds.

**What is new**

- **No file of the radio in the package.** The package carries small recipes instead (`delta/`, 200 to 1200 bytes each): which parts of the radio's own file stay, and which bytes of ours go in between. The recipes for the way back hold the few lines we change in their original wording (about ten lines), nothing else of the radio.
- **A small program of our own does the work on the radio** (`mst2-eu-pkgtool`, 8 KB, source `native/delphi-qnx/tool/pkg_tool.c`). It reads the file of the radio, checks it (SHA-256), makes the changed file in memory, checks the result (SHA-256) and only then writes it. The result is byte for byte the file the build made before, so the two startup files keep length and CRC32 ([`docs/INTEGRITAET.md`](docs/INTEGRITAET.md)). Nothing is computed anew on the radio.
- **Every check is SHA-256 now.** The radio has no checksum program at start; earlier versions could compare copied files by size only there. The program computes its own checksum first; if that is wrong, or the program does not start (it is tried from the card, then from memory), nothing is changed.
- **Same version already installed:** every installed file and the four system files are checked; if all are the ones of this package, the installer ends with "already installed and complete" and changes nothing. If one differs, it stops and asks for an uninstall.
- **Uninstall without any backup:** the uninstaller first takes the backup on the radio (now checked by SHA-256). If it is missing or wrong, it makes the original back from the changed file with the recipe and checks it; a file that is the original already (half state) is recognised by its checksum and left as it is. The uninstall card holds no file of the radio any more.
- **Older versions (0.1.0, up to beta.51) are not updated.** Uninstall them first, best with the uninstall card of that version; the new uninstall card removes them as well as long as the backup on the radio is intact. The install card changes nothing on such a radio and says so in its log.
- **Updates from here on:** a later version of the 0.5 line updates an installed one in place, as before ([`docs/UPDATE.md`](docs/UPDATE.md)).
- The last build step (`verify.sh`) checks the new program too; `build_all.sh` builds it.

**Checked, and not checked**

- On a computer: the recipes with the real files of both software trains (there and back, byte for byte), every refusal (changed radio file, damaged or missing recipe, damaged, foreign or missing program), the program running from memory, uninstall without backup, an older version on the radio (refused by the install card, removed by the new uninstall card, then installed) for beta.41 to beta.51 on both trains.
- **Not run on a radio yet.** The program for the radio cannot run on a computer; the rehearsals use the same source built for the computer. The first real run is in a car.

## beta.51 – 2026-12-31 – Boot protection: a mark that was never cleared, and three smaller fixes from tester reports

All four points come from files testers sent (issues 7, 9 and 10). Thank you.

**Boot protection (issue 7: the parts switched themselves off while the car was charging)**
- **The fault:** when the radio reports "off" in the first seconds of a start, the menu part takes that start back from the count and notes it with a digit in the journal (at most nine in a row). A start that then stayed up for two minutes was confirmed, but the digit stayed, because the confirmation saw "nothing open" and wrote nothing. Both drives recorded in the tester's files show it. After nine drives the nine were used up for good; from then on every short start counted, and with beta.38 the fourth one switched all parts off (with beta.41 to beta.50: the thirteenth). Nothing had crashed.
- **The fix:** a confirmed start writes a clean journal, in the menu part and in the video part. The nine short starts are free again after every start that stays up two minutes, as the documentation always said.
- **Not changed, and said openly:** more than 21 short starts in a row without one start of two minutes (a long charge with a wake-up every ten minutes) can still switch the parts off. We looked at a rule "a start after a pause of five minutes does not count" and did not build it: it would also let a real restart loop without a crash file run for ever. Installing again with card 1 switches the parts on again.

**Debug file**
- In a program that has a clock, one question without a clock could end the search for the file `mst2-eu-debug` long before the three minutes were over, so that program wrote no debug data for the whole drive. Now only the clock ends the search there.
- When the menu part finds the file on the card, it leaves the RAM mark as well, so the other parts come to the same answer. Without the file nothing is written, as before.

**Log tool (`tools/diagnose.cjs`)**
- It reads the radio's system log and names a crash of the navigation program (or of another program our parts live in) as a failed step; before, such a folder was reported as fine (issue 9).
- A journal "taken back, not confirmed" is no longer shown as confirmed.

**French menu texts** corrected by a native speaker (issue 10): 19 texts.

**Build and support**
- The last step of the build (`verify.sh`) refuses a video library that leaves the maths functions open, unless the builder says it is meant (`DCC_RADIO_LIBM=1`, the real QNX compiler). The public recipe `build_all.sh` is not touched by this: it puts those functions into the decoder.
- New section "Support" in the README: we work on faults of our own packages and of unchanged builds with `build_all.sh`, newest version only. Faults of other builds, mixed builds, forks and older versions are not worked on. Improvements are welcome as pull requests.

**About issue 9 (crash of the navigation program with a self-built package):** our official files have the same layout the report names as the cause (the video library takes the maths functions from the radio, whose navigation program loads that library itself), so that layout alone is not the difference. What it is we cannot tell without the built file.

**Checked on a computer only.**

## beta.50 – 2026-12-31 – Map colours: a second way to follow the car, and day/night in the debug record

On the 12.3 inch cluster the map of the phone still stays dark by day, and the menu choices "Always light" / "Always dark" were reported to change nothing. This version does not claim to solve that. It adds a second way to compare, and it records what is needed to find the cause.

**What we found when reading again**
- "Automatic" takes the day/night value the radio's CarPlay program gives when the phone connects. Another project for a related unit documents that this value is only the one from the start of the CarPlay service, and that later changes come through a separate call of the radio. Our hook on that call was installed in 3 of the 21 logs we have from cars, and was not called once in them. So a change during the drive (lights on, tunnel) very probably never reached the map with "Automatic", and the value at the connection may be an old one.
- The value itself is the right one: the day/night design of the car, the same one every other project uses.

**New**
- **Menu "Map in the cluster" → "Map colours" → "Car directly (DSI)".** The menu part asks the radio's own day/night service every 5 seconds (the day/night design of the car, DSI) and hands every change to the CarPlay part, which tells the phone. No clock, no place. While that value is not known, the radio's value is used as with "Automatic".
- "Automatic", "Always light", "Always dark" and "Colour test" work as before; "Automatic" stays the default. So both ways can be compared in the same car.
- The new choice has a name in all 27 languages.

**More in the debug record (only with the file `mst2-eu-debug` on the card)**
- every change of the car's own day/night value, in the events of the menu part and of the CarPlay part (whatever the menu says);
- who decided the colours (menu, car directly, radio) and the value sent to the phone, as before; the answers of the phone to the first six commands instead of only the first one;
- new counter `night_car_value` (1 day design, 2 night design, 0 not known);
- **the brightness of the picture the phone really sent:** the line "pictures" of the measurement (every two minutes) has a new value `luma` = mean brightness of one picture, 0 dark to 255 light. One picture in two minutes is looked at, about 1500 points of it. With this we can see whether the phone drew a light or a dark map after it was told day or night, without anybody judging colours on a photo.
- Without the debug file nothing of this is measured or written; only the small RAM file with the car's value is kept up to date (a few bytes, on a change).

**What we would like to know from a car**
- with the debug file: one drive with "Automatic" and one with "Car directly (DSI)", by day, lights off and on. The log folder shows the value of the car, what was sent and how light the picture was.

**Not checked in a car.** Not built: changing the colours of the picture in the radio.

## beta.49 – 2026-12-31 – Menu: the upper edge of the map can be set by yourself

The number of beta.48 (row 108) was measured on one photo. Clusters, designs and map apps differ, so from now on everybody can move the edge without a file and without us guessing from photos.

**New**
- **Menu "Map in the cluster" → "Upper edge of the map":** Automatic, or the picture row 0, 20, 40, 60, 80, 100, 120, 140 or 160. The phone puts its speed limit sign and its other displays below that row; a larger number moves them down.
- **Automatic (the default) changes nothing:** 12.3 inch cluster row 52, or 108 with the speed limit sign on (beta.48); 10.25 inch cluster row 38.
- A chosen row counts whatever the sign switch says, for both clusters.
- **It is the same place in every map view.** "Vehicle centred" only makes the area narrower; "More map" only tells the phone a larger display in millimetres. The picture stays 800 × 480 (or 1010 × 376), so row 100 is row 100 in all four views. The lower edge and the sides stay as they are.
- A row that would leave fewer than 120 rows of free area is not applied (cannot happen with the rows offered). A `display.conf` of your own with `safe_*` lines still decides.
- The row is kept over a restart like the other menu choices. After Save the radio connects CarPlay again, as with the map view.
- The two new texts exist in all 27 languages of the menu.

**How to use it**
- Speed limit sign or another display half under the header of the cluster: choose a larger row (for the 12.3 inch cluster try 100 or 120). Empty strip above the sign: choose a smaller one.

**Not checked in a car.** Tests on a computer only; where exactly a phone and its map app put their elements for each row has to be seen in the car. A photo with the chosen row helps us to find better defaults.

## beta.48 – 2026-12-31 – 12.3 inch cluster: the speed limit sign no longer sits under the header

First report of beta.46 from a car with the 12.3 inch cluster: map, arrows, distance, street and arrival time are shown. Two things were reported: the speed limit sign drawn by the phone sits half under the header of the cluster, and the menu choices "Always light" / "Always dark" changed nothing.

**Changed**
- **With the speed limit sign switched on, the visible area ("safe area") of the 12.3 inch cluster is 127/108/546/290 instead of 127/52/546/346.** With route guidance this cluster shows two header lines of its own (clock and temperature; below them distance, street and arrival time). The phone draws its sign at the upper edge of the area it is told to be free; that edge was row 52, under the second line. With the sign on it is now row 108. The lower edge (398) and the sides are unchanged.
- **Without the sign nothing changes.** 127/52/546/346 is what has been driven and what the other projects for this cluster use, so it stays for everyone who leaves the sign off (the default).
- The picture itself (800 × 480, 20 pictures a second) is the same in both cases. With the sign on, the phone also places its other elements (position of the car, street label) a little lower.
- The view "Vehicle centred" of the menu keeps the upper edge that applies (52, or 108 with the sign).
- The 10.25 inch cluster is untouched. A `display.conf` of your own with `safe_*` lines still overrules these numbers.
- The phone is told the area when it connects. After switching the sign on or off, unplug the iPhone, wait 10 seconds and plug it in again.

**How the number was found, and what that means**
- From one photo of the cluster, not from a drawing: the sign started about 12 rows below the old edge, and about 105 rows of the picture were covered by the two header lines. 108 leaves a few rows of margin. If the sign still touches the header in your car, or sits too low, tell us with a photo.

**Not changed: "Always light" / "Always dark" on the 12.3 inch cluster**
- The report says the menu choice had no effect. That this cluster keeps a dark map by day was known before (see README). We have no logs of that drive yet and changed nothing on a guess.

**Checked on a computer only**
- New checks: without the sign the old numbers; with the sign 127/108/546/290, lower and right edge as before; a second call changes nothing; the centred view keeps the edge; an own file still decides; the same while the cluster is not recognised yet; the 10.25 inch cluster untouched. Counter-check on a throw-away copy (edge put back to 52) turned the test red.

## beta.47 – 2026-12-31 – The menu in 24 more languages

Asked for in issue 9 (French). Nothing else changed: the picture, the arrows, the installer and the uninstaller are those of beta.46.

**New**
- The menu "CarPlay AID" now has texts in 27 languages. German, English and Polish as before; new: Bulgarian, Croatian, Czech, Danish, Dutch, Estonian, Finnish, French, Greek, Hungarian, Italian, Latvian, Lithuanian, Norwegian, Portuguese, Romanian, Russian, Serbian (Latin letters), Slovak, Slovenian, Spanish, Swedish, Turkish and Ukrainian.
- With "Language: Automatic" the menu takes the language of the radio (`fr_FR` and `fr_CA` give French, `pt_PT` and `pt_BR` Portuguese, `es_ES` and `es_MX` Spanish). A radio set to Bosnian gets the Croatian texts. The list under "Language" shows every language by its own name.
- The translations are plain text files, one per language, one line per text: [`third_party/tetesh-mod-menu/texts`](third_party/tetesh-mod-menu/texts). `node tools/menu-languages.cjs` turns them into the Java table. **Corrections by native speakers are welcome** - change a line in the text file and open an issue or a pull request.

**Fixed**
- The chosen language was read back from its file by the first letter only. That was enough for three languages; with 27 it would have mixed up, for example, Spanish, Estonian and Greek. The whole word is compared now.

**Not translated, stays English**
- Arabic, Japanese and Chinese (three variants): the radio has them, the menu does not. Right-to-left text and the letters of these languages in the menu font have not been checked on a radio.
- The names "CarPlay AID", "Skin", "px" and the credit line are the same in every language.

**Checked on a computer only**
- A test compares every language with the list of texts: none may be missing or empty, the fixed words (CarPlay, MEDIA, Waze, the folder name of the logs) must still be there, and the Java table must be exactly what the text files give. Each language is saved, read back from the settings file and found again. Counter-checks on throw-away copies (first letter instead of the whole word; further languages ignored; one French text emptied; translation not used) each turned the tests red.
- Not checked on a radio: whether every text fits its row (some languages are longer than English), and whether the menu font shows Cyrillic and Greek letters. The radio itself has these languages, which is why we expect it to; nobody has seen it yet. If letters are missing, set "Language" to English and tell us.
- The translations were written by us, not by native speakers. They follow the English texts; wording may be unusual in places.

**Looked at, not built: vehicle data for the phone (range, outside temperature, fuel warning)**
- The radio's own configuration for the phone link has a section for it (`[vehicle]`, with `statustypes=range,outsidetemp,rangewarn`), switched **off** from the factory (`enable=no`). The phone driver knows the messages. We have not found the place where the radio would hand the values to that driver, and the interface between the radio's screen software and CarPlay has no call for it. Switching the section on without values behind it would promise the phone something the radio does not deliver. Nothing was changed.

## beta.46 – 2026-12-31 – Map colours follow the car, speed limit sign as a choice

Checked on a computer only, not yet run on a radio.

- **Map colours follow the car, not a clock.** Up to beta.45 the package reckoned the height of the sun from the clock of the car for one fixed place in the middle of Europe. That was wrong everywhere else (about half an hour in Germany, up to an hour and a half in Spain) and in every tunnel. Now "Automatic" takes the day/night design of the car: the value that follows the lights and the light sensor of the car. The factory map in the cluster and the factory CarPlay on the main screen go by the same value (read in the radio software: `DSIGeneralVehicleStates`, attribute `DISPLAYDAYNIGHTDESIGN`). No clock, no date and no place are asked any more; the sun calculation is removed.
  - What this means in the car: with the lights on by day the map can be dark, exactly as the factory map would be. The menu still has "Always light" and "Always dark".
- **Speed limit sign: a choice in the menu, off unless chosen** (page "Map"). The phone can draw the speed limit into its picture if its map app supports it. Useful for cars without sign recognition; cars that have it show their own sign. The option existed before only as a file (`speedlimit.mode`); nothing changes for anybody who does not switch it on. A settings file of a much older version that still holds a speed limit entry does not switch it on.
- **Vehicle data to the phone, checked, nothing built.** The radio already sends the phone the position together with wheel speed and turn rate from the factory (seen as sentence counts in the radio's own connection log). Range, outside temperature and the fuel warning are known to the radio's phone driver but are not sent; the values are available in the radio (`DSICarKombi`, `DSIGeneralVehicleStates`, each with a state and a unit). Sending them means changes inside the radio's own phone driver. That is not built.
- **Tests:** the decision between menu and car in `night_host` (both directions, menu wins, nothing decided before the car's value is known), the new menu row in `MenuSettingsCheck`. Each proven by a deliberately broken copy.
- **Changed programs:** `libmst2_eu_airplay.so` and `mst2-eu-rgi-hmi.jar` (it holds the menu). **Update** from beta.41 to beta.45 in place with card 1.

## beta.45 – 2026-12-30 – Privacy of the log folders, measurement asks the debug switch less often

Checked on a computer only, not yet run on a radio. This version is about the privacy of everybody who tests.

- **Privacy: a log folder no longer carries personal data.** We went through every file that can reach a card. What we found and changed:
  - **Street names.** The working file of the arrows (`mst2-eu-rgi.state`) holds the name of the current road, of the next road and the whole instruction while a route runs. Both ways of saving logs (the menu entry "Save logs to card" and the tester card) copied it as it was. Now these three lines (`street=`, `after=`, `say=`) are left out of every copy. The file inside the radio stays as it is, the arrows need it.
  - **Position of the car and name of the phone.** The tester card also copied the radio's own connection log (`iap2.log`). It holds the position of the car (the GPS sentences the radio sends to the phone) and the name of the phone. It is no longer copied.
  - **System log.** The system log of the radio can hold single position lines of the same kind (two in about 31,000 lines we read). Such lines are left out, and so is every line with a 17-character token shaped like a vehicle identification number. The menu entry writes the system log to the memory of the radio first; only the filtered copy reaches the card.
  - **Memory images.** Files of crashed programs (`*.core`) can hold anything the program had in memory. The tester card no longer copies them, it only notes that they exist.
- **Vehicle identification number (VIN):** none was found in any of the 2,464 log files we have from cars, and no part of this package reads it. The filter is a precaution.
- **Still written, on purpose:** the software train of the radio (for example `MST2_EU_VW_P0879D`), the version of this package, which of the two cluster sizes was recognised, the clock of the radio, counters and fixed words. These are needed to read a log and are the same for every car of that kind.
- **For the owner of the car only:** with a second file `mst2-eu-debug-full` in the top folder of the tester card, the radio's own log, the unfiltered system log and the memory images are copied as before. Such a folder is private. Never post it.
- **Please delete older log folders and archives.** A log folder made with a tester card up to beta.44 can hold the things listed above. Do not pass old folders on; if you attached one to an issue, please remove the attachment. Please delete older packages as well, so that nobody installs them by mistake.
- **Bug fixed in the measurement of beta.44:** the video part asked the rule of the debug switch on every turn of its worker. Every question counts in that rule while the marker file is not found yet, and a part without a clock ends the search after a fixed number of questions. So the search for `mst2-eu-debug` could end long before its three minutes were over when the card was ready late. Now the rule is asked every two seconds while the answer is open. The times of the measurement are as in beta.44; daily use without the debug file is unchanged.
- **Tests:** own tests for every point above, each proven by taking the filter out once (the test must then fail): street lines, position lines, 17-character tokens, overlong lines, a left-over raw system log, memory images, the radio's own log, and the late marker file in the measurement.
- Changed programs: the video part (`libmst2_eu_video_gate.so`) and the interface bundle (`mst2-eu-rgi-hmi.jar`). All other files of the package are those of beta.44.
- Update from beta.41, beta.42, beta.43 and beta.44 with card 1.

## beta.44 – 2026-12-30 – Measurement over time (debug file only), menu logs readable

- **New, only with the debug file `mst2-eu-debug`:** every two minutes the video part writes one line each about processor load, pictures and delay into `mst2-eu-measure.log` (memory of the radio). The three measurements are taken 40 seconds apart, so that none falsifies another.
  - `cpu`: processor time of the NavigationServer, of the decoder program, and the idle time of both cores.
  - `pictures`: units from the iPhone, pictures decoded, new pictures at the encoder, frames of the encoder, longest gap, time the decoder worked.
  - `delay`: time from the iPhone picture in the video part to the buffer of the factory encoder (our own share only; the radio cannot see encoder, line and cluster).
- **Without the debug file** nothing of this is read or written (a test of its own). In the picture path itself only one subtraction per picture was added.
- **`tools/diagnose.cjs`:** new section "Measurement over time" with averages, the weakest two minutes and a table. **Bug fixed:** folders saved from the menu (`logs-from-menu/run-N`) were not found by the tool at all, because the files there carry the names of the radio; now they are read.
- Not measured: the load of the graphics processor (no reliable place known) and our part inside the CarPlay program.
- The shared memory block between the video part and the decoder program has version 4 (one field added at the end); both files come from the same package.
- Update from beta.41, beta.42 and beta.43 with card 1. Checked on a computer only, not yet run on a radio.

## beta.43 – 2026-12-30 – Boot protection counts short starts only after a crash

- **Why:** the boot protection counted every start that did not run for 2 minutes. A car that wakes the radio again and again for a moment while parked (charging, unlocking) could switch all parts off although nothing had crashed (report in issue 7; beta.41 only raised the limit from 3 to 12).
- **New:** when a program crashes, the radio itself leaves a file (`/persistence/coredumps/<program>.core`). If the start before left no such file for one of our four host programs, it is taken back from the count – at most nine times in a row without a confirmed start. After that every start counts again (faults without a crash file are stopped with start 22 at the latest).
- **Unchanged:** a crash loop is stopped with the thirteenth start. The trial run after the installation (two starts, the third switches off). The journal format. If the file times cannot be read, the old rule applies.
- The names of the crash files have been seen on a radio for NavigationServer and MediaHandler; for CarPlay and mm-ipod they are assumed.
- Update from beta.41 and beta.42 with card 1. Checked on a computer only, not yet run on a radio.

## beta.42 – 2026-12-30 – Update without uninstalling (from beta.41), uninstaller for any version

the programs are unchanged, those of beta.41. Only the installer and the uninstaller are changed.

- **Update in place:** when beta.41 or later is installed, `install.sh` of the newer package updates instead of stopping. Sequence: check version and software train; check the backup of the originals on the radio (it is not touched); put the new files next to the old ones and verify; switch all parts off with the off switch; swap; fresh journals (the next start is a trial run again); off switch away. The settings stay.
- **The backup of the originals is never overwritten:** the update only reads it, puts a second copy on the card before the swap, and compares it after the swap with its state from before, before the parts are switched on again.
- **Power cut during the update:** the parts stay off, the radio runs as from the factory. Running the same card again completes the update.
- **Jumps:** a package names in `stage.conf` (`UPDATE_FROM`) the versions it updates from. Anything else is refused without changing anything: older versions (beta.40 and below), newer versions, another software train, a missing or unfitting backup, an unclear state of the system files. Then: uninstall first.
- **Uninstaller for any version:** it already took the originals from the backup on the radio and removed the whole own folder. New: in the persistence storage it removes every file whose name starts with `mst2-eu-`, also files that only a later version creates; the final check looks for them the same way.
- **Tests:** `test/update.test.cjs` plays update, refusals, a cut-off update and uninstalling across versions with `/bin/sh` on a stand-in. Cross-checks with deliberately broken scripts fail as they should.
- **Name:** installer, uninstaller, card screens and tester instructions now say "MST2 CarPlay AID" like the project. The folder on the radio keeps its name `mst2-eu-carplay-maps`, so update and uninstall still fit.
- Checked on a computer only. No update has run on a radio yet.

## beta.41 – 2026-12-30 – Boot protection tolerates short wake-ups

the reason is a report from a car ([issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7)): after three hours parked the menu and the cluster map were gone and did not come back. The boot journal from after that is not available yet, so the cause is assumed, not proven.

- **Boot protection:** after an install that was confirmed once, twelve unconfirmed starts in a row are allowed now (before: three), the thirteenth switches off. Reason: a car that wakes the radio for a moment while it is parked (charging, timer, app) starts it again and again for less time than our part in the interface needs to come up. Such starts could neither be confirmed nor recognised as "switched off normally", and the fourth switched everything off although nothing had crashed. The trial run right after an install is as strict as before (two starts, the third switches off). Faults of a phone connection are still caught by the ladder of the CarPlay hooks.
- **Debug description corrected:** the file `mst2-eu-debug` only makes the parts collect. The data get onto the card through the menu entry, through the card of the tester package, or by hand ([`docs/DIAGNOSE.md`](docs/DIAGNOSE.md)). A card built from this repository alone has no logger; that was written nowhere before.
- **Menu:** the message after "Save logs to card" named a wrong folder; the right one is `logs-from-menu`.
- **Cleaned up:** the comments on the connection counter in the picture part still described the old test sequence for unplugging and plugging in. That sequence has been off since beta.36; the counter stays because every new connection starts afresh with it.
- **New endurance test on the computer:** the picture part is unplugged and plugged in again 24 times in a row (pauses from 0.3 to 8 seconds, also pulled 0.3 seconds after plugging in, also with "stop" from the phone). After every cycle the picture has to run again and the part has to be in its starting state. Passed; it found no fault in the code.
- None of this has run in a car.

## beta.40 – 2026-12-30 – Second software train P0883D

the libraries and the decoder are byte for byte those of beta.38 and beta.39. In the HMI bundle one place in the menu is changed (see below). The behaviour on `P0879D` does not change.

- **New: `MST2_EU_VW_P0883D` (MU 0883) is supported.** Own target file `targets/MST2_EU_VW_P0883D.json`, generated with `tools/make-target.cjs`. Comparing the original packages showed: built on 22 October 2021; the CarPlay, iPhone and route guidance parts are identical byte for byte; the programs we hook differ only in the build date; all 18 checks of the hook points pass with the same addresses; all 19,400 classes of the interface have the same names and signatures; `procman_core.cfg`, `iap2.cfg` and `bundles.properties` are the same. Only `runHMI.sh` differs (the version number in two lines), so the package for 0883 carries its own prepared version of this one file.
- **Menu on 0883:** the menu attached only to the interface build of 0879 (`H29.319.115`). Now also to the one of 0883 (`H29.319.120-202003251528`), as in the original menu by tetesh; there the tile takes its look from the existing factory entry. The accepted builds live in the new small class `SkinBuilds`, with a test (`hmi/test-menuview.sh`, 14 checks). Cross-check: the bundle built against the class list of 0879 and against the one of 0883 gives the same files.
- **The version is checked as plain text:** the four system files of 0879 and 0883 have the same size. A radio has no `sha256sum` at start, there the installer compared sizes only and would have accepted the package of the other train. Now `stage.conf` carries the row `EXPECT_HMI_VERSION`, and `install.sh` reads the line `VERSION=…` from the radio's `runHMI.sh` (shell only, no helper program). No match: stop, nothing is changed. With tests, also cross-checked with the check broken on purpose.
- **One package for both trains:** the SD cards carry both versions and choose by the version line in the radio's `runHMI.sh`. After that the chosen package checks every file against its checksums as before; if anything does not match, nothing is changed.
- **Not included for 0883:** the community variant of `runHMI.sh` (NavIgnore). We know none for 0883; such a radio is refused.
- **Checked on a computer only.** The package has not run on a radio with 0883.
- **README:** build dates of three trains (0891: 2018-07, 0879: 2019-12, 0883: 2021-10), what is really new in 0883, and the advice not to change the version.

## beta.39 – 2026-12-30 – Clearer screens of the SD cards, documentation rewritten

nothing is changed in the parts inside the radio (libraries, decoder, HMI bundle) compared with beta.38; their checksums are the same.

- **SD cards of the tester package:** during installation and uninstall the radio now shows own pictures with English text: "PLEASE WAIT" (blue), "INSTALLATION COMPLETE" or "UNINSTALL COMPLETE" (green, with the next steps: remove the card, restart the radio by hand) and "STOPPED" (red). Our picture replaces the factory one only once it really runs; otherwise everything stays as before. Rehearsed on a computer only, not run on any radio.
- **Build tool:** the header comment of `tools/build-stage.cjs` called `bildtest` the default. The target sets `kette` (needed for the factory arrows); the comment says so now. No change in behaviour.
- **Documentation:** README and all pages rewritten short for today's state, English first; a diagram of all paths in `docs/ARCHITECTURE.md`; older texts in `docs/archive/`.
- **From a car (on beta.38):** map, factory arrows, remaining distance and arrival time work on a 12.3 inch cluster (issue 7).

## beta.38 – 2026-12-28 – Two faults of beta.37 fixed, frame rate by picture way

**Checked on a computer only, not run in any car.** Both faults were found by @orzech1994 reading beta.37 (issue 7); they concern the 10.25 inch cluster.

- **The menu stored a frame rate nobody chose:** a Save in the menu before the cluster was recognised wrote `settings.fps=20` permanently, even when only the language was changed. On the 10.25 inch cluster it then stayed at 20. Now the rate is stored only when the owner chose one; otherwise it follows the cluster and the picture way.
- **The menu wrote the picture size into the settings file:** a view chosen before the recognition carried the size 800×480 until the next start. Now the menu writes the view only (new key `view`, 0 to 3) and never a size; the CarPlay part puts the numbers on those of the recognised cluster.
- **The direct way did not check the picture size:** a stream with the size of the other cluster would have gone to the cluster unchanged. Now the video part keeps the size from the key frame and uses the decoder for that connection when it is not exactly the window (counter `direct_size_refused`). While the cluster is not recognised nothing is changed.
- **Frame rate of the 10.25 inch cluster by picture way:** 12 pictures/s through the factory encoder (it passes on no more), 15 with "Picture directly". beta.37 had 15 for both; but the stable drives with 15 in the Polo were all on the direct way. Switching "Picture directly" there without an own rate makes the radio connect CarPlay again, so that the phone learns the new rate. The 12.3 inch cluster stays at 20.
- **Docs:** `docs/SCHALTER.md` describes the numbers without a file per cluster and picture way, the key `view`, and for the first time the two picture ways with their counters. The comparison table in the README is corrected after the hints of @orzech1994 (new pictures only).
- **Tests:** own tests for all four points (menu, settings file, size check, a run in the stand-in of the video part); each one was cross-checked by putting the fault back in on purpose.
- **Not changed:** a `settings.fps=20` that beta.36/beta.37 or an older menu has already stored stays (it cannot be told from an own choice). Remedy: save another rate in the menu once.

## beta.37 – 2026-12-28 – Follow-up for both clusters after the hints in issue 7

**Checked on a computer only, not run in any car.**

- **Frame rate, 10.25 inch cluster:** without a file of the owner now 15 pictures/s instead of 10. The stable drives in the Polo ran with 15 (hint from @orzech1994).
- **Incomplete `display.conf`:** a file that names only some values (for example only `fps`) now builds on the numbers of the recognised cluster. Before, it fell back to a fixed 1010×376, which was wrong on a 12.3 inch cluster (hint from @orzech1994).
- **FFmpeg change:** `native/delphi-qnx/feed/README.md` still said the file is included. It is not in the repository; the link to the file in the fork and its checksum are there now.
- **Tests:** the decoder program is now checked for the 10.25 inch window as well (`veprogram_host.c`); `host_test.sh` runs the CMake tests of `native/video` and `native/rgi` too, so they cannot be missed before a push again.
- **Evaluated, no change to the program:** the counters from all attachments of issue 7 (seven drives in the Polo). All of them show the buffer size 577,536 bytes.

## beta.36 – 2026-12-28 – Both clusters in one package (AID 1 and AID 2)

**Checked on a computer only, not run in any car.**

- **Recognition:** the video part recognises the cluster by the size of the factory encoder's input buffer: 576,000 bytes = 12.3 inch (AID 1, window 800×480), 577,536 bytes = 10.25 inch (AID 2, window 1010×376 in rows of 1024 bytes). Both sizes were measured in cars (issue 7 and our drive with beta.28). With any other size nothing is written and the factory map stays.
- **Window at run time:** the decoder program and the video part work with the recognised window. Every finished picture carries the size it was fitted to; a picture for the other window is never shown (this can happen once at most, right after the first recognition).
- **Kept:** the result is in `/dev/shmem/mst2-eu-aid` and stays in `/persistence/mst2-eu-aid` (one digit, 1 or 2). The next start begins right. The uninstaller removes the file.
- **Picture size for the phone:** without a `display.conf` of the owner the CarPlay part offers the phone the numbers of the recognised cluster (12.3 inch: 800×480, 20 pictures/s; 10.25 inch: 1010×376, 10 pictures/s, the numbers driven in the Polo). The installer therefore no longer writes a `display.conf` and removes one that equals an earlier default exactly. A file the owner changed stays and decides.
- **Menu:** "View" and "Pictures per second" write the numbers of the recognised cluster.
- **Before the first recognition** (fresh installation, until the map has run in the cluster once) the 12.3 inch window applies. In a car with the 10.25 inch cluster the picture of the first connection is therefore fitted instead of exact; from the next connection on it is right.
- **New counters:** `feed_window_kind` (0 = nothing recognised yet, 1, 2), `feed_window_changes`, `display_cluster_kind`.
- **README:** the list of suitable radios and clusters is rewritten.
- **Test corrected:** `native/video/tests/feed_test.c` still checked the buffer size of the 10.25 inch cluster in beta.35 and failed (reported by @Hates1209 in issue 7). It now checks both sizes. The fault was in the test only, not in the program.

## beta.35 – 2026-12-28 – One version: the state that drove in cars, arrow start path as default

This version is built and checked on a computer. What ran in cars is **not this package** but the source it consists of: in a Polo with the 10.25" cluster (fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid), state `784a7e9`) and, with the 800×480 window, in a Passat with the 12.3" cluster `3G0 920 795 B` (report in [issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7)). beta.35 has not yet run in the project owner's car (`5NA 920 791 B`).

- **Taken over from the fork** (tried in a car there): build with `-mno-unaligned-access` for all libraries; a queue of eight picture units and a history of the last units; 1:1 copy when the phone picture already has the window size; a standing picture stays valid while the phone gives a sign of life; decoder with NEON and its own colour conversion, one priority below CarPlay; map settings without unplugging (`showUI` with the id of the cluster display, then one key frame); zoom and map view from the steering wheel; arrows and texts also without the CarPlay map; cover art through the picture server `4700002`; CarPlay on the MEDIA screen, play/pause; menu with Polish, fewer entries and "save logs to the card"; the log of the iAP2 driver is emptied at 4 MB; night mode hook taken from the library itself.
- **One way instead of a test sequence:** every connection goes through the factory encoder, the decoder runs as a program of its own with NEON and the crash guard.
- **Window of the 12.3" cluster:** 800×480, visible part 127/52/546/346, 20 pictures/s as the default, in the menu too (it had 10 and the numbers of the 10.25" cluster). The views "more map" and "centred" are computed for this window, not seen in a car. The 10.25" cluster (1010×376) is **not** served by this version; the fork is there for it.
- **Arrows – cause found:** the relay that reads the phone's instructions only runs with the start path `kette` (library on the MediaHandler). The default of the build tool was `bildtest`, without that library. A package built that way cannot show arrows: the state file never appears (`state_reads_ok=0`, `state_reads_failed` counts up, no file `mst2-eu-stage-rgi.txt`). That is what happened on our drive with beta.28. **From now on `kette` is the default of the target.** Second condition: with the map view "with instructions" the phone draws the instructions itself; the factory arrows belong to the view "map only".
- **Debug switch:** counter files, the event log, traces and the record of the drive are written only when a file `mst2-eu-debug` lies on the SD card (looked for in the first three minutes after the start). Without the file the mod writes no debug data. Details in [`docs/SCHALTER.md`](docs/SCHALTER.md).
- **Cleaned up:** the test stages and the experiment switches of the picture decoder are removed completely (video part, menu, `tools/stufen.cjs`); one fixed setting applies. The hidden menu page of the fork is removed. The back arrow of the menu is always drawn (the attempt to load a picture file this project never installs reported an error on every skin). The folder of "Save logs to card" is named `logs-from-menu/run-N`.
- **Removed:** the README of the fork and its Polish version, its tool for a release ZIP, the FFmpeg change as a file (it is given as `FF_PATCH` at build time, nothing of FFmpeg is stored in the repository).
- Tests: the range test of the picture now follows the window of the build; the colour test runs on x86-64 only and is skipped elsewhere.
- **Thank you** to everyone who helped: [@orzech1994](https://github.com/orzech1994) for the fork with 13 drives and the findings from them, [@Hates1209](https://github.com/Hates1209) for the first run with a 12.3" cluster and the precise report, [@costyn33l](https://github.com/costyn33l) for the FFmpeg change and the ideas from his project, and [tetesh](https://github.com/tetesh/mst2-delphi-mod) for the menu. This project only moves forward because everyone shares results openly.

## beta.34 – 2026-12-26 – Decoder as its own program, test stages with a result list

Checked on a computer only, not in a car. The decoder program has not run in any radio.

- **Decoder as a program of its own** (`mst2-eu-decoder`, `native/delphi-qnx/feed/ve_program.c`): the video part inside the NavigationServer starts it, hands it the phone's pictures through shared memory and takes the finished window pictures (800×480) from there. A fault inside the decoder ends that program only; the NavigationServer keeps running.
- **Watcher:** when the program stops counting for three seconds it is taken as ended and started again with the next picture, without NEON if it ran with NEON. After five ends, or two starts that never came to life, the decoder inside the NavigationServer takes over until the next start of the radio. A hanging program ends itself (alarm after 5 s), and so does one whose NavigationServer is gone (10 s).
- **Test stages** in the menu (page "Experiments", "Test stage map picture") and as the file `feat-stage`: automatic and five fixed combinations, switchable without a new card, in force from the next picture. Table in `docs/SCHALTER.md`.
- **Result list per stage:** `/dev/shmem/mst2-eu-stage-stufen.txt` (seconds with a picture, pictures, time between two pictures, stutters over 200 ms, data to the cluster, decoder faults, program ends). `node tools/stufen.cjs <folder>` reads it and names the stage that ran best.
- Installer: a sixth file `mst2-eu-decoder` (checked like the others, removed by the uninstall). A package without the file stays valid.
- New counters `feed_ext_*`, `feed_stage`, `feed_gap_*` in the diagnosis.

## beta.33 – 2026-12-26 – Four switches for testing the decoder

The remaining differences from `docs/VERGLEICH_AANAV.md` are built in and can be switched one by one (menu, page "Experiments", and `docs/SCHALTER.md`). Checked on a computer only, not in a car.

- **Fit the picture beforehand** (on by default): the phone picture is brought to 800×480 on the decoder thread; the thread of the factory encoder only copies.
- **Data limit** (off by default, menu: 3500 kbit/s): when too much goes to the cluster, the picture on show stays longer.
- **Crash guard** (on by default): a fault inside the decoder is caught and the factory map stays; after three faults the decoder stays off until the next start.
- **Fast decoder with NEON** (off by default, only with the crash guard): needs a build with a modified FFmpeg, see `native/delphi-qnx/feed/README.md`.
- New counters `feed_*` in the diagnosis. The decoder still runs inside the NavigationServer; there is no separate program for it yet.

## beta.32 – 2026-12-26 – Decoder corrections

Corrections to the picture decoder after comparing with another project on the same radio software (`docs/VERGLEICH_AANAV.md`; no code taken). Checked on a computer only, not in a car.

- **Bug fixed:** the decoder no longer gets its memory from the aligned allocation of the radio's C library (reported there as the cause of a crash after some minutes) but from its own layer on plain `malloc` (`native/delphi-qnx/feed/ve_mem.c`). `verify.sh` no longer allows `posix_memalign`.
- **Bug fixed:** the range of the iPhone picture (0–255) is converted to the cluster's (16–235).
- **Safety:** the hand-over in the NavigationServer lets in one thread at a time.
- Build: FFmpeg with `--disable-fast-unaligned`; the decoder build stops on Thumb code.
- Still open: decoder as its own program, NEON, scaling outside the hand-over, data limit.

---

# Deutsch

Neueste Version zuerst. **Mit 0.5.0 Public Beta beginnt eine neue Linie**: Das Paket enthält keine Datei des Radios mehr und kann zum Download angeboten werden. Die frühere Linie (0.1.0, beta.1 bis beta.51) steht vollständig in der Tabelle. Die vollständigen Einträge ab beta.32 folgen darunter; die von beta.1 bis beta.31 stehen in [`docs/archive/CHANGELOG-beta1-31.md`](docs/archive/CHANGELOG-beta1-31.md#deutsch) (ebenfalls Englisch und Deutsch).

Stand 2027-01-02: 0.5.0 Public Beta ist in Autos bestätigt (Berichte in den Issues 7, 11, 13, 14). **0.5.2 Public Beta ist der neueste Download; 0.5.1 Public Beta bleibt erhalten.** **Erster Bericht aus einem Auto (2027-01-02, 12,3-Zoll-Kombi, Fotos eines Testers):** 0.5.2 ist installiert und läuft – die Zeile „CarPlay Einstellungen“ steht in den App-Connect-Einstellungen und ihre Seiten öffnen sich, die Karte ist im Kombi, die Zeile über der Karte zeigt Restweg, Straße und Ankunft, das Rundinstrument zeigt Pfeil und Straße, Titel, Interpret und Cover werden gezeigt. Dort gesehen und zu korrigieren: Mehrere Zeilennamen sind abgeschnitten, die Überschriften sind schlecht lesbar, und nach der Installation blieb das grüne Bild des Radios statt unseres stehen. Zu Fahrten, zum Update-Weg und zum zweiten Software-Stand gibt es noch keinen Bericht. **0.5.1 läuft in einem Auto: Das Update von 0.5.0 mit Karte 1 wurde auf einem Radio mit `P0879D` und 12,3-Zoll-Kombi gemacht** ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258); Karte, Pfeile, Titel und Cover im Stand geprüft, Fahrbericht folgt). Zu einer Neuinstallation von 0.5.1 und zu seinem Deinstaller gibt es noch keinen Bericht aus einem Auto; sie wurden am Rechner mit den echten Paketen geprobt.

## Alle Versionen auf einen Blick

| Version | Datum | Was sich geändert hat | Einzelheiten |
|---|---|---|---|
| 0.5.3.25 (Arbeitsstand auf `main`) | 2027-01-02 | Die Kachel „CarPlay AID" öffnet das neue Menü direkt, auch mit verbundenem Telefon: der eigene Weg des Radios in seine App-Connect-Einstellungen | diese Datei |
| 0.5.3.24 (Arbeitsstand auf `main`) | 2027-01-02 | Die Kachel „CarPlay AID" führt von selbst ins neue Menü weiter, wenn kein Telefon verbunden ist | diese Datei |
| 0.5.3.23 (Arbeitsstand auf `main`) | 2027-01-02 | Die Kachel „CarPlay AID“ im Hauptmenü zeigt, wo das Menü jetzt ist | diese Datei |
| 0.5.3.22 (Arbeitsstand auf `main`) | 2027-01-02 | Menü: Die Zeile „Lage der Anweisung“ ist weg | diese Datei |
| 0.5.3.21 (Arbeitsstand auf `main`) | 2027-01-02 | Eine Zeile für den Platz der Anzeigen des Telefons: Klein, Groß, Links, Rechts, Aus | diese Datei |
| 0.5.3.20 (Arbeitsstand auf `main`) | 2027-01-02 | 10,25-Zoll-Kombi: Die Anzeigen des Telefons sitzen zwischen den Rundinstrumenten | diese Datei |
| 0.5.3.19 (Arbeitsstand auf `main`) | 2027-01-02 | Ansicht der Karte „Automatisch“: Der Wechsel zu „nur Karte“ kam nie beim Telefon an | diese Datei |
| 0.5.3.18 (Arbeitsstand auf `main`) | 2027-01-02 | Titel im Kombi: alle drei Sekunden wiederholt, solange CarPlay spielt | diese Datei |
| 0.5.3.17 (Arbeitsstand auf `main`) | 2027-01-02 | Kartenfarben: Tag und Nacht fürs Kombi so wie die anderen Projekte | diese Datei |
| 0.5.3.16 (Arbeitsstand auf `main`) | 2027-01-02 | Kartenfarben: Die Farbe der Kombi-Karte wird dem Telefon fest vorgegeben | diese Datei |
| 0.5.3.15 (Arbeitsstand auf `main`) | 2027-01-02 | Kartenfarben: Das Abblendlicht des Autos zählt mit | diese Datei |
| 0.5.3.14 (Arbeitsstand auf `main`) | 2027-01-02 | Menü: zwei Zeilen, die die Kombi-Karte zoomen, für Lenkräder ohne Zoom-Taste | diese Datei |
| 0.5.3.13 (Arbeitsstand auf `main`) | 2027-01-02 | Titel im Kombi: wird nach einem Quellenwechsel des Cover-Teils noch einmal geschickt | diese Datei |
| 0.5.3.12 (Arbeitsstand auf `main`) | 2027-01-02 | Nur Debug: Alle Einstellungen des Menüs in einer Datei des Protokollordners | diese Datei |
| 0.5.3.11 (Arbeitsstand auf `main`) | 2027-01-02 | Nur Debug: Das Abblendlicht des Autos wird neben dem Tag/Nacht-Wert aufgezeichnet | diese Datei |
| 0.5.3.10 (Arbeitsstand auf `main`) | 2027-01-02 | Nur Debug: Zähler für den Titel des Telefons im Kombi | diese Datei |
| 0.5.3.9 (Arbeitsstand auf `main`) | 2027-01-02 | Nur Debug: Die Aufzeichnung, was im Kombi ankam, übersteht ein Radio im Leerlauf | diese Datei |
| 0.5.3.8 (Arbeitsstand auf `main`) | 2027-01-02 | Kartenansicht „Automatisch“: Bei „Pfeil geradeaus: Nie / ab 5, 3, 1 km“ steht die Anweisung des Telefons in der Karte, solange die Abbiegung weit ist | diese Datei |
| 0.5.3.7 (Arbeitsstand auf `main`) | 2027-01-02 | Kartenansicht „Automatisch“: Die Anweisungen des Telefons bleiben, wenn das Radio kein Symbol zu zeichnen hat | diese Datei |
| 0.5.3.6 (Arbeitsstand auf `main`) | 2027-01-02 | Informationsseite: Die Zeile „Radio und Paket“ zeigt die Version wieder | diese Datei |
| 0.5.3.5 (Arbeitsstand auf `main`) | 2027-01-02 | Menü: kürzere Namen für die Zeilen mit Auswahl, in allen 27 Sprachen; die Skalierung des Radio-Bildschirms bekommt eine eigene Überschrift | diese Datei |
| 0.5.3.4 (Arbeitsstand auf `main`) | 2027-01-02 | Nur Debug: Aufzeichnung, wohin das Radio die Zeilen der App-Connect-Seite und ihre Teile setzt | diese Datei |
| 0.5.3.3 (Arbeitsstand auf `main`) | 2027-01-02 | Menü: Zeilen zu einer Unterseite zeigen nicht mehr den Pfeil einer Auswahlliste | diese Datei |
| 0.5.3.2 (Arbeitsstand auf `main`) | 2027-01-02 | Menü: Überschriften stehen in der Farbe des Seitentitels | diese Datei |
| 0.5.3.1 (Arbeitsstand auf `main`) | 2027-01-02 | Menü: Namen von Schaltern, Unterseiten und Überschriften werden nicht mehr abgeschnitten, und kein Strich teilt eine solche Zeile | diese Datei |
| **0.5.2 Public Beta** | 2027-01-02 | Das Menü in den App-Connect-Einstellungen, Kartenansicht „Automatisch“ als Auslieferung, das Kombi bekommt seine Werte immer; aktualisiert 0.5.0 und 0.5.1 an Ort und Stelle | diese Datei |
| 0.5.2.22 (Arbeitsstand, Teil von 0.5.2) | 2027-01-02 | Das Kombi bekommt seine Werte auch in der Kartenansicht „Mit Anweisung“ | diese Datei |
| 0.5.2.21 | 2027-01-02 | Fehler behoben: Kartenansicht „Automatisch“ verließ die Karten des Telefons nie | diese Datei |
| 0.5.2.20 | 2027-01-02 | Menüzeile „Ankunftszeit“ heißt jetzt „Ankunftszeit im Kartenbild“ | diese Datei |
| 0.5.2.19 | 2027-01-02 | Debug: Ja/Nein-Protokoll, was im Kombi ankam, mit der App, die führt | diese Datei |
| 0.5.2.18 | 2027-01-02 | Kartenansicht „Automatisch“ ab Werk, und beim Update einmal für alle | diese Datei |
| 0.5.2.17 | 2027-01-02 | Die Menüzeile „Farben der Karte“ ist weg: Die Farben richten sich nach dem Auto; „immer dunkel“ ist eine Einstellung von CarPlay am Telefon | diese Datei |
| 0.5.2.16 | 2027-01-02 | 12,3 Zoll: die Anzeigen des Telefons folgen den zwei Ansichten des Kombis; Menüschalter „Kombi-Ansicht folgen (Test)“, ab Werk an | diese Datei |
| 0.5.2.15 (Arbeitsstand auf `main`) | 2027-01-02 | Das Menü sitzt in den App-Connect-Einstellungen des Radios und wird mit den eigenen Zeilen des Radios gezeichnet; eine Wahl wirkt sofort | diese Datei |
| 0.5.2.14 (Arbeitsstand auf `main`) | 2027-01-02 | Das Menü heißt „CarPlay Einstellungen“ und ist aufgeräumt: eine Hauptseite mit Überschriften, dazu die Seiten „Erweitert“ und „System“ | diese Datei |
| 0.5.2.13 (Arbeitsstand auf `main`) | 2027-01-02 | Zwei Menüzeilen für die Pfeile des Radios: Abbiegepfeil Standard / Früher / Immer, Pfeil geradeaus Immer / ab 5, 3, 1 km / Nie | unten |
| 0.5.2.12 (Arbeitsstand auf `main`) | 2027-01-02 | Musik im Kombi ist immer an; ihre drei Schalter und die Seite „Musik" sind weg | unten |
| 0.5.2.11 (Arbeitsstand auf `main`) | 2027-01-02 | Das Menü spricht immer die Sprache des Radios; die Zeile „Sprache" ist weg | unten |
| 0.5.2.10 (Arbeitsstand auf `main`) | 2027-01-02 | Kartenansicht „Automatisch": keine Abbiegekarte des Telefons, solange das Radio seine Pfeile zeigt (Versuch) | unten |
| 0.5.2.9 (Arbeitsstand auf `main`) | 2027-01-02 | Das Tempolimit-Schild des Telefons wird nicht mehr angeboten | unten |
| 0.5.2.8 (Arbeitsstand auf `main`) | 2027-01-02 | Das Tempolimit-Schild schiebt die Anzeigen nicht mehr nach unten (12,3 Zoll) | unten |
| 0.5.2.7 (Arbeitsstand auf `main`) | 2027-01-02 | Nur Debug: Aufzeichnung der Radio-Bildschirme, erster Schritt für den Menü-Umzug | unten |
| 0.5.2.6 (Arbeitsstand auf `main`) | 2027-01-02 | Menüzeile „Einstellungen zurücksetzen" | unten |
| 0.5.2.5 (Arbeitsstand auf `main`) | 2027-01-02 | Das Menü sagt, welche Karten-Apps zoomen | unten |
| 0.5.2.4 (Arbeitsstand auf `main`) | 2027-01-02 | Menüzeile „Lage der Anzeigen": links, Mitte oder rechts | unten |
| 0.5.2.3 (Arbeitsstand auf `main`) | 2027-01-02 | Anzeige-Skalierung des Radio-Bildschirms (ab iOS 26) | unten |
| 0.5.2.2 (Arbeitsstand auf `main`) | 2027-01-02 | Karte 1: eigenes Bild beim reinen Protokoll-Start | unten |
| 0.5.2.1 (Arbeitsstand auf `main`) | 2027-01-02 | Karte 1: das Systemprotokoll liegt nicht mehr vielfach auf der Karte | unten |
| **0.5.1 Public Beta** | 2027-01-01 | Korrekturen aus Tester-Berichten und Protokollen: Tag/Nacht während der Fahrt, Ränder am 12,3-Zoll-Kombi, 12 Bilder/s, Update von 0.5.0 | unten |
| 0.5.1.13 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Kartenfarben „Automatisch" folgen dem Auto auch während der Fahrt | unten |
| 0.5.1.12 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Hinweise folgen der Ansicht des 12,3-Zoll-Kombis (vorerst nur mit Debug-Datei) | unten |
| 0.5.1.11 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Aufzeichnung der Kombi-Ansicht, nur mit Debug-Datei | unten |
| 0.5.1.10 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Ränder der Hinweise am 12,3-Zoll-Kombi, Menüzeile „Unterer Rand der Karte" | unten |
| 0.5.1.9 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Lenkrad-Zoom in allen Menüsprachen benannt, Update-Anleitung für 0.5.x | unten |
| 0.5.1.8 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Standard 12 Bilder/s am 12,3-Zoll-Kombi | unten |
| 0.5.1.7 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Dokumente aufgeräumt, alte Testertexte ins Archiv | unten |
| 0.5.1.6 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Debug-Aufzeichnung: Helligkeit des ersten Bildes einer Verbindung | unten |
| 0.5.1.5 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Kombi-Bild je Verbindung ein zweites Mal angefragt | unten |
| 0.5.1.4 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Bau: Standard-Startpfad mit Pfeilen | unten |
| 0.5.1.3 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Menü: Farbtest entfernt | unten |
| 0.5.1.2 (Arbeitsstand, Teil von 0.5.1) | 2027-01-01 | Debug-Aufzeichnung viermal so lang, Grund für fehlende Prozessorwerte | unten |
| 0.5.1.1 (Arbeitsstand, Teil von 0.5.1) | – | Dritte Größe des Kartenausschnitts, klarere Texte der Lenkradtasten | unten |
| **0.5.0 Public Beta** | 2026-12-31 | Neue Linie: Paket ohne jede Datei des Radios; ältere Versionen erst deinstallieren; ab hier Updates | unten |
| **beta.51** | 2026-12-31 | Boot-Schutz: Marke nach bestätigten Fahrten behoben; Suche nach der Debug-Datei; Auswertung nennt Abstürze; französische Texte | unten |
| **beta.50** | 2026-12-31 | Kartenfarben: zweiter Weg „Auto direkt (DSI)" zum Vergleichen, und Tag/Nacht in der Debug-Aufzeichnung | unten |
| **beta.49** | 2026-12-31 | Menü: oberer Rand der Karte, selbst einstellbar | unten |
| **beta.48** | 2026-12-31 | 12,3-Zoll-Kombi: Tempolimit-Schild nicht mehr unter der Kopfzeile | unten |
| **beta.47** | 2026-12-31 | Menü in 24 weiteren Sprachen (Französisch, Spanisch, Italienisch, Portugiesisch ...) | unten |
| **beta.46** | 2026-12-31 | Kartenfarben folgen dem Auto (keine Uhr), Tempolimit-Schild als Menüwahl | unten |
| **beta.45** | 2026-12-30 | Datenschutz der Log-Ordner, Messung fragt den Debug-Schalter seltener | unten |
| **beta.44** | 2026-12-30 | Messung im Verlauf (nur mit Debug-Datei), Menü-Protokolle lesbar | unten |
| **beta.43** | 2026-12-30 | Boot-Schutz zählt kurze Starts nur noch bei einem Absturz | unten |
| **beta.42** | 2026-12-30 | Update ohne Deinstallation (ab beta.41), Deinstaller für jede Version | unten |
| **beta.41** | 2026-12-30 | Boot-Schutz verträgt kurzes Aufwecken | unten |
| **beta.40** | 2026-12-30 | Zweiter Softwarestand P0883D | unten |
| **beta.39** | 2026-12-30 | Klarere Bildschirme der SD-Karten, Doku neu | unten |
| **beta.38** | 2026-12-28 | Zwei Fehler aus beta.37 behoben, Bildrate je Bildweg | unten |
| **beta.37** | 2026-12-28 | Nacharbeit zu beiden Kombis nach den Hinweisen aus Issue 7 | unten |
| **beta.36** | 2026-12-28 | Beide Kombis in einem Paket (AID 1 und AID 2) | unten |
| **beta.35** | 2026-12-28 | Eine Fassung: der im Auto erprobte Stand, Pfeil-Startpfad als Standard | unten |
| **beta.34** | 2026-12-26 | Decoder als eigenes Programm, Teststufen mit Ergebnisliste | unten |
| **beta.33** | 2026-12-26 | Vier Schalter zum Durchtesten des Bild-Decoders | unten |
| **beta.32** | 2026-12-26 | Korrekturen am Bild-Decoder | unten |
| beta.31 | 2026-12-25 | Menü im Radio und Titelbild im Kombi (Versuch) | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.30 | 2026-12-25 | Titel und Interpret im Kombi | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.29 | 2026-12-25 | Werks-Pfeile an, Bildgröße 800×480 | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.28 | 2026-12-16 | Telefonbild über den Werks-Encoder; erstes Kartenbild im Auto | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.27 | 2026-12-14 | Testbild im Werksformat | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.26 | 2026-12-12 | Anzeigewerte, Träger-Grenzen und Startpfad nach dem Referenzverhalten | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.25 | 2026-12-11 | Auswertung der Läufe beta.19 bis beta.24 im Fahrzeug des Projekteigners | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.19–24 | 2026-12-08 – 12-11 | Testläufe im Fahrzeug; beschrieben im Eintrag zu beta.25 | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.18 | 2026-12-08 | Dritter Radiotest ausgewertet: Werks-CarPlay zuerst, Haken in Stufen | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.17 | 2026-12-08 | Zweiter Radiotest ausgewertet: Haken über den GOT-Eintrag | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.16 | 2026-12-07 | Erster Radiotest ausgewertet, CarPlay-Haken und werksnaher Strom | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.15 | 2026-12-03 | Klare Diagnose und werksnaher Videostrom | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.14 | 2026-12-03 | Schutz vor Boot-Schleifen und fremden Prozessen | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.13 | 2026-12-02 | Mitschnitt des Werksstroms (nur lesend) | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.12 | 2026-12-02 | Installation, die die Prüfsummen des Radios erhält | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.11 | 2026-11-12 | Stabilität: keine Threads beim Laden, Kill-Switch, Absturzmarken | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.10 | 2026-11-12 | Videoweg: zwei Fehler behoben, die erst ein echter Strom zeigte | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.9 | 2026-11-12 | Beschreibung der zweiten Anzeige umschaltbar („Schema B“) | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.8 | 2026-11-12 | Start-Nachricht `0x5200`, auf die das iPhone vor den Routendaten wartet | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.7 | 2026-11-06 | Routenführungs-Komponente nach einer Ablehnung nicht mehr angeboten | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.6 | 2026-11-05 | Deinstallation mit geprüfter Quelle, Rückbau und Nachkontrolle (im Fahrzeug geprüft) | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.5 | 2026-11-03 | Absturz des NavigationServers beim Start behoben | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.4 | 2026-11-03 | SD-Paket nur noch Installieren und Deinstallieren (im Fahrzeug geprüft) | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.2–3 | 2026-11-03 | Installer kommt mit dem kleinen Werkzeugsatz des Radios zurecht | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |
| beta.1 | 2026-11-02 | Erste öffentliche Version für das EU-Gerät | [Archiv](docs/archive/CHANGELOG-beta1-31.md#deutsch) |

## 0.5.3.25 – Arbeitsstand auf `main` – die Kachel „CarPlay AID" öffnet das neue Menü direkt, auch mit verbundenem Telefon

0.5.3.24 kam nur ohne Telefon ins Menü: Es bat um die App-Connect-Übersicht und drückte deren Knopf „Einstellungen"; mit verbundenem Telefon erscheint diese Übersicht nicht, sondern das CarPlay-Bild. Jetzt nimmt die Kachel den Weg, den das Radio selbst dafür hat.

- **Der eigene Weg des Radios.** Das Radio kann App-Connect direkt auf seiner Einstellungsseite öffnen; sein MirrorLink-Teil macht das für seine Taste „Einstellungen". Er schreibt den Wert 2 an eine Stelle des radio-eigenen Datenspeichers und löst das Ereignis der App-Connect-Kachel des Hauptmenüs aus. Der App-Connect-Teil zeigt dann die Einstellungsseite statt der Übersicht oder des Telefonbilds, setzt den Wert selbst zurück und geht nach „Zurück" dorthin, wohin er ohnehin gegangen wäre: mit verbundenem Telefon zum CarPlay-Bild, ohne zur Übersicht. Die Kachel tut genau diese zwei Dinge, und unser Teil öffnet auf der Seite dann „CarPlay Einstellungen".
- **Gelesen, nicht geraten.** Der Weg steht in der Tabelle der Zustände und Übergänge des Radios und im Programm seiner Teile für MirrorLink, Telefon und Hauptmenü. Die drei beteiligten Tabellendateien sind in P0879D und P0883D Byte für Byte dieselben.
- **Abgesichert.** Es wird nichts angefragt, solange das Radio selbst auf so einem Weg ist (der Wert ist nicht 0). Kommt die Einstellungsseite nicht binnen acht Sekunden, wird unsere 2 zurückgenommen, damit ein späterer Druck auf App-Connect dorthin führt, wohin er immer führte; ein Wert, den das Radio inzwischen geschrieben hat, wird nie überschrieben. Zeigt das Radio stattdessen seine Übersicht, wird deren eigener Knopf „Einstellungen" einmal gedrückt, wie in 0.5.3.24.
- Die beiden Ergänzungen aus 0.5.3.24 im Kombi-Teil (Bitte um den App-Connect-Inhalt) sind wieder entfernt; sie werden nicht mehr gebraucht.
- **Am Rechner geprüft:** die Regel allein und der ganze Weg über Nachbauten der Radioseiten (116 Prüfpunkte im Seitentest); fünf Prüfungen wurden durch je einmaliges Kaputtmachen des Codes belegt. **Im Auto nicht gesehen.**

## 0.5.3.24 – Arbeitsstand auf `main` – die Kachel „CarPlay AID" führt ins neue Menü weiter

Die Kachel „CarPlay AID" im Hauptmenü zeigte seit 0.5.3.23 nur einen Hinweis: Das Menü liegt in den App-Connect-Einstellungen. Jetzt geht die Kachel von selbst dorthin.

- **Wie.** Das Radio hat keine Adresse für seine Einstellungsseite; nur der Knopf „Einstellungen" auf der App-Connect-Seite führt dorthin. Die Kachel bittet das Radio deshalb um die App-Connect-Seite (so, wie die eigenen Teile des Radios um einen Inhalt bitten), unser Teil lässt dann den eigenen Knopf „Einstellungen" dieser Seite „losgelassen" melden – einmal – und öffnet auf der Einstellungsseite „CarPlay Einstellungen". Der Hinweis bleibt stehen, bis das Radio die Seite wechselt.
- **Grenzen.** Mit verbundenem Telefon springt die Kachel nicht: Der App-Connect-Inhalt ist dann das CarPlay-Bild selbst, der Hinweis bleibt stehen und nennt den Weg. Ein versteckter oder abgeschalteter Knopf wird nie gedrückt. Nach acht Sekunden ohne die erwartete Seite passiert nichts weiter. Nur auf den beiden HMI-Ständen, die dieses Paket kennt.
- **Debug-Aufzeichnung.** Mit der Debug-Datei schreibt jeder Schritt eine Zeile, die mit `tile:` beginnt.
- **Am Rechner geprüft:** die Regel allein (Knopf einmal und nie zweimal, nichts ohne Kachel, Ende nach acht Sekunden) und der ganze Weg über Nachbauten der beiden Radioseiten; jede Prüfung wurde durch einmaliges Kaputtmachen des Codes belegt. **Im Auto nicht gesehen.**
- Die Kachel bleibt nur während der Public Beta; auf Dauer verschwindet der alte Eintrag.

## 0.5.3.23 – Arbeitsstand auf `main` – Die Kachel „CarPlay AID“ im Hauptmenü zeigt einen Hinweis: wo das Menü jetzt ist

Wunsch aus Issue 13 (danke dennisb1): Der schnelle Weg aus dem Hauptmenü soll nicht einfach verschwinden.

- **Die Kachel behält ihren Namen „CarPlay AID“** und bleibt während der Public Beta im Hauptmenü.
- **Was sie jetzt zeigt:** einen Hinweis statt der älteren Seiten: „Das Menü ist umgezogen: App-Connect > CarPlay Einstellungen. Diese Kachel bleibt nur vorübergehend.“ In allen 27 Sprachen, mit dem Namen der Seite in der jeweiligen Sprache.
- **Warum kein direkter Sprung:** Das neue Menü wird in die Werksseite der App-Connect-Einstellungen gezeichnet. Einen belegten Weg, diese Seite von der Kachel aus zu öffnen, haben wir noch nicht gefunden, und unbelegte Befehle schicken wir nicht in ein Radio.
- **Die Kachel fällt weg**, sobald alles rund läuft; dann hat das Menü nur noch einen Ort.
- Die Zeile mit dem Dank an das ursprüngliche Menü bleibt auf der Seite.
- Test: `MenuSettingsCheck` (der Hinweis nennt App-Connect und die Seite in acht Sprachen). Die Seite selbst wird mit Klassen des Radios gezeichnet und läuft nicht auf dem Rechner; **noch in keinem Auto gesehen**.

## 0.5.3.22 – Arbeitsstand auf `main` – Menü: Die Zeile „Lage der Anweisung“ ist weg - ihre Wahlen stehen in „Lage der Anzeigen“

Der zweite Schritt beim Zusammenlegen der Zeilen zu den Anzeigen des Telefons (0.5.3.21 war der erste).

- **Entfallen:** die Zeile „Lage der Anweisung“ (Oben, Links, Rechts) auf der Hauptseite. „Links“ und „Rechts“ sind Wahlen von „Lage der Anzeigen“ auf der Seite „Erweitert“; die Anweisung selbst steht oben im gewählten Bereich.
- **Aufgeräumt:** Eine gespeicherte Wahl dieser Zeile und ihre Datei werden beim nächsten Start entfernt. Der CarPlay-Teil liest die Datei einer früheren Version nicht mehr.
- Die Hauptseite hat jetzt neun Einstellungen. Die Texte der Zeile sind aus allen 27 Sprachen entfernt.
- Tests: `MenuSettingsCheck` (keine Zeile, keine Einstellung, der gespeicherte Wert und seine Datei sind weg), `StockPageCheck` (17 Zeilen), Sprachtest (Zählungen).
- Noch in keinem Auto gefahren.

## 0.5.3.21 – Arbeitsstand auf `main` – Menü: eine Zeile für den Platz der Anzeigen des Telefons - Klein, Groß, Links, Rechts, Aus

Kein Kombi nennt dem Radio seine Ansicht (0.5.3.20). Der Platz von Abbiegekarte und Ankunftszeit des Telefons ist deshalb jetzt eine einfache Wahl von Hand, gleich für beide Kombi-Größen.

- **Zeile „Lage der Anzeigen“** (Seite „Erweitert“), neue Wahlen:
  - **Klein** (ausgeliefert): zwischen den Rundinstrumenten. Jede Ansicht des Kombis zeigt es. 12,3 Zoll: Spalten 127 bis 673 (wie bisher). 10,25 Zoll: Spalten 365 bis 645.
  - **Groß**: die breite Fläche der Vollbild-Karte. 12,3 Zoll: Spalten 64 bis 736. 10,25 Zoll: Spalten 154 bis 858.
  - **Links**, **Rechts**: eine Hälfte, wie bisher.
  - **Aus**: Das Telefon zeichnet nur die Karte, gleich was „Ansicht der Karte“ sagt.
- **Entfallen:** die Wahlen „Automatisch“ und „Mitte“ dieser Zeile (eine gespeicherte zählt als „Klein“) und der Schalter „Kombi-Ansicht folgen (Test)“ - er hat in keinem Auto gewirkt. Sein gespeicherter Wert und seine Datei werden beim nächsten Start entfernt.
- Die Wahl braucht wie bisher eine neue Verbindung von CarPlay, die das Radio selbst herstellt.
- Texte: „Klein“ und „Groß“ in allen 27 Sprachen; die Übersetzungen sind nicht von Muttersprachlern geprüft.
- **Noch in keinem Auto gefahren.** „Groß“ am 12,3-Zoll-Kombi ist aus einem Video der Werkskarte geschätzt; am 10,25-Zoll-Kombi ist es die Fläche, die tetesh/mst2-delphi-mod beschreibt.
- Die Zeile „Lage der Anweisung“ bleibt vorerst; das Zusammenlegen ist der nächste Arbeitsstand.
- Tests: `display_host.c` (groß an beiden Kombis, aus), `MenuSettingsCheck` (fünf Wahlen, alte Werte zählen als klein, der entfernte Schalter wird aufgeräumt).

## 0.5.3.20 – Arbeitsstand auf `main` – 10,25-Zoll-Kombi: Die Anzeigen des Telefons sitzen zwischen den Rundinstrumenten

Bericht mit Fotos aus einem Auto mit dem 10,25-Zoll-Kombi (Issue 13, danke dennisb1): In der Ansicht mit den Rundinstrumenten lag die Abbiegekarte des Telefons hinter dem linken Instrument, weil das Telefon sie an den linken Rand des ganzen Bildes legte.

- **Was die Protokolle aller Autos zeigen:** Bisher hat kein Kombi dem Radio seine Ansicht genannt (drei Autos, beide Kombi-Größen). Die Zeile „Kombi-Ansicht folgen (Test)“ hat also in keinem Auto gewirkt, und auf diesem Weg lässt sich der Ansicht nicht folgen.
- **Was sich ändert:** Am 10,25-Zoll-Kombi bekommt das Telefon bei „Lage der Anzeigen: Automatisch“ das Fenster zwischen den Rundinstrumenten als Platz für Abbiegekarte und Ankunftszeit genannt: Spalten 365 bis 645 von 1010. Beide Ansichten des Kombis zeigen dieses Fenster. Oberer und unterer Rand und das Bild selbst bleiben wie bisher.
- **Woher die Zahlen kommen:** die Werte, die tehfalcon/mst2-nar-carplay-maps an diesem Kombi gefahren hat (365, Breite 280); tetesh/mst2-delphi-mod nennt fast dasselbe Fenster (376 bis 636). Danke an beide.
- **Für die Vollbild-Karte:** „Links“ und „Rechts“ derselben Zeile legen die Anzeigen wie bisher neben die Mitte.
- **12,3-Zoll-Kombi:** Es ändert sich nichts.
- **Noch in keinem Auto gefahren.** Die Navigations-App entscheidet weiter selbst, was sie zeichnet; in einem so schmalen Fenster kann eine App eine Anzeige weglassen.
- Tests: `display_host.c` (das Fenster, eine Wahl im Menü bleibt, das 12,3-Zoll-Kombi wird nicht angefasst), durch einmaliges Brechen der Regel gegengeprüft.

## 0.5.3.19 – Arbeitsstand auf `main` – Ansicht der Karte „Automatisch“: schaltet jetzt wirklich

Gemeldet aus einem Auto mit 0.5.2 (Issue 14, mit Protokollen): Bei Ansicht der Karte „Automatisch“ blieb die Anweisungskarte des Telefons die ganze Fahrt über neben dem Pfeil des Kombis in der Karte.

- **Was das Protokoll zeigt:** Das Radio zeichnete seinen Pfeil, die Wahl stand auf „auto“, aber die kleine Datei, mit der unser Teil dem CarPlay-Teil „jetzt nur Karte“ sagt, war nie da, und der Vermerk ihres ersten Schreibens fehlt. Der CarPlay-Teil hat das Telefon deshalb nie um die Karte allein gebeten (`mode_url_changes=0`).
- **Ursache, sehr wahrscheinlich:** Diese Datei wurde über eine Zwischendatei und ein Umbenennen geschrieben, und der RAM-Ordner des Radios kann keine Datei umbenennen. Auf einem Rechner geht das Umbenennen, deshalb waren alle Tests grün. Unsere anderen Schreiber in diesem Ordner schreiben direkt oder weichen darauf aus; dieser nicht.
- **Jetzt:** Wo das Umbenennen nicht geht, wird die Datei direkt geschrieben. Sie hat zwei Bytes; der Leser nimmt das erste.
- **Das heißt:** „Automatisch“ hat vermutlich in keinem Auto je umgeschaltet, seit es das gibt (0.5.2). Mit diesem Stand sollte das Telefon die Karte allein zeigen, sobald das Kombi den Pfeil zeichnet, und seine Anweisungskarten wieder zehn Sekunden nach dem Ende der Pfeile.
- **Nicht im Auto geprüft.** Test: Mit abgeschaltetem Umbenennen kommt der Buchstabe an und nichts bleibt zurück. Gegenprobe: Ohne das direkte Schreiben schlägt der Test fehl.
- Danke an worth1g für die Fahrt, die Fotos und die genaue Beobachtung.

## 0.5.3.18 – Arbeitsstand auf `main` – Titel im Kombi: regelmäßig wiederholt

Ein Auto meldete, dass der Titel im Kombi einem neuen Lied nicht folgt. Wir haben nachgesehen, wie das andere MST2-Projekt mit Titel und Cover im Kombi es macht (xPaiiN/mst2-carplay-vc, nur gelesen, nichts kopiert – danke für die offene Dokumentation).

- **Dort:** Der Titel geht nicht nur bei einer Änderung hinaus; ein Taktgeber lässt das Radio seinen Status mindestens einmal pro Sekunde neu senden. Ein Status, den das Kombi verpasst oder verworfen hat, wird sofort nachgeholt.
- **Bei uns bisher:** gesendet bei einer Änderung, und seit 0.5.3.13 noch einmal nach dem Quellenwechsel des Cover-Teils.
- **Jetzt:** Solange CarPlay spielt und ein Titel bekannt ist, sendet die radio-eigene Funktion ihren Status alle drei Sekunden neu, auch wenn sich nichts geändert hat. Sonst ändert sich nichts: gleiche Texte, gleiche Quelle, gesendet wird von der Funktion des Radios.
- Mit der Debug-Datei werden die Wiederholungen in `track_resent` gezählt.
- **Nicht im Auto geprüft.** Tests: die Regel für jede Bedingung. Gegenprobe: Ohne die Bedingung „CarPlay spielt“ schlägt der Test fehl.

## 0.5.3.17 – Arbeitsstand auf `main` – Kartenfarben: der Weg der anderen Projekte

Zwei Autos meldeten: Karte im Radio am Tag hell, Karte im Kombi dunkel. Wir haben mit den anderen Projekten verglichen, die eine CarPlay-Karte im Kombi zeigen (nur gelesen, nichts kopiert; danke an luka-dev und costyn33l, dass sie ihre Arbeit offenlegen).

- **Was sie tun:** zwei Dinge. Das Kennzeichen `nightMode` als echtes Ja/Nein im Eintrag des Kombi-Bildschirms in `/info`, und den Befehl `setNightMode` noch einmal mit der Kennung des Kombi-Bildschirms. Die stabile Version von luka-dev/mib2q-carplay-rgi macht genau das, das Paket von costyn33l für dieses Radio ebenso.
- **Was wir zusätzlich taten:** vier Darstellungs-Felder in diesem Eintrag und die Befehle `mapAppearanceUpdate` / `uiAppearanceUpdate`. Kein anderes Projekt schickt sie. Sie kamen am 27.12.2026 im selben Schritt wie das Kennzeichen `nightMode`; die zwei Dinge oben liefen mit unserem Paket also nie allein in einem Auto.
- **Jetzt:** Der Darstellungs-Teil ist **ab Werk aus**. Tag und Nacht erreichen das Telefon nur über die zwei Dinge oben. Eine Datei `/dev/shmem/mst2-eu-feat-appear`, die mit `1` beginnt, schaltet den Darstellungs-Teil wieder ein (dann mit dem festen Zusatz aus 0.5.3.16).
- **Ehrlich:** nicht im Auto geprüft. Mit dem Darstellungs-Teil und der CarPlay-Darstellung des Telefons auf „Automatisch“ folgten in einem Auto beide Karten dem Licht (Issue 11); ob sie es ohne ihn tun und was „Immer dunkel“ am Telefon dann bewirkt, muss ein Auto zeigen.
- **Berichtigung zu 0.5.3.11 und 0.5.3.15:** Der Bericht des Testers war eine dunkle Kombi-Karte am Tag, keine helle Karte nachts. Wir hatten die Helligkeitszahl des Bildes falsch gelesen (etwa 60 bis 90 ist eine dunkle Karte, etwa 195 bis 230 eine helle).
- Tests: aus ohne die Datei, aus mit `0`, an nur mit `1`. Gegenprobe: Mit „an, außer bei 0“ schlägt der Test fehl.

## 0.5.3.16 – Arbeitsstand auf `main` – Kartenfarben: fest für die Kombi-Karte

Berichte aus zwei Autos: Karte im Radio am Tag hell, Karte im Kombi dunkel, obwohl unser Teil „Tag“ gesendet und das Telefon es angenommen hat.

- **Vorher:** Die Farbe der Kombi-Karte ging mit dem Zusatz „Wahl des Nutzers“ (Wert 1) ans Telefon. Das Telefon darf dann seine eigene CarPlay-Darstellung vorziehen; mit „Immer dunkel“ blieb die Kombi-Karte dunkel, während die Radio-Karte dem Licht folgte.
- **Jetzt:** Sie geht mit dem Zusatz „immer“ (Wert 2) hinaus, damit die Kombi-Karte zeigt, was das Auto sagt: den Tag/Nacht-Wert und seit 0.5.3.15 das Abblendlicht. Im Ereignisprotokoll steht der Wert jetzt als 4 (hell) oder 5 (dunkel) statt 2 oder 3.
- **Ehrlich:** Die Bedeutung der Nummern ist unsere Lesart von Apples Beschreibung; dass „immer“ gegen die eigene Wahl des Telefons gewinnt, wurde in keinem Auto gesehen. Wer „Immer dunkel“ absichtlich eingestellt hat, bekommt mit diesem Stand am Tag eine helle Kombi-Karte.
- Tests: der gesendete Wert in beiden Fällen. Gegenprobe: Mit dem alten Wert schlägt der Test fehl.

## 0.5.3.15 – Arbeitsstand auf `main` – Kartenfarben: Abblendlicht an = dunkle Karte

Regel des Eigners: Das Licht des Autos bestimmt die Farben der Karte. Bisher folgte unser Teil allein dem Tag/Nacht-Wert des Radios (dem Wert, den die Werks-Karte im Kombi nutzt). Ein Tester meldete, Tag und Nacht reagiere nicht (berichtigt in 0.5.3.17: Es war eine dunkle Kombi-Karte am Tag); in seinen Protokollen sagte dieser Wert „Tag“, während die Karte lief.

- **Neue Regel:** Die Karte bekommt das Nacht-Design, wenn der Tag/Nacht-Wert Nacht sagt **oder das Abblendlicht an ist**. Sie bekommt das Tag-Design, wenn der Wert Tag sagt und das Abblendlicht aus ist.
- **Ein Auto, das das Abblendlicht nicht liefert, ändert nichts:** Dann zählt allein der Tag/Nacht-Wert, wie bisher. Die Werks-Software dieses Radios fragt das Abblendlicht nicht ab; noch kein Auto hat gezeigt, ob es ankommt.
- **Gut zu wissen:** Mit Abblendlicht am Tag ist die Karte auch am Tag dunkel. Tagfahrlicht ist nicht Abblendlicht.
- **Keine Menüzeile.** CarPlays eigene Darstellung am Telefon („Immer dunkel“) hat weiter Vorrang, wie bisher.
- **Mit der Debug-Datei** steht jede Änderung beider Werte im Ereignisprotokoll, das Abblendlicht mit der Gültigkeits-Nummer des Radios in `mst2-eu-light.car`.
- **Nicht im Auto geprüft.** Tests: die Regel für jedes Wertepaar; an am Tag; aus, während der Wert Nacht sagt; nicht mehr bekannt; bevor der Dienst geantwortet hat; ein fehlgeschlagenes Schreiben wird nachgeholt. Gegenprobe: Ohne das Abblendlicht in der Regel schlägt der erste Test fehl.

## 0.5.3.14 – Arbeitsstand auf `main` – Menüzeilen „Kombi-Karte vergrößern / verkleinern“

In einem Protokollordner aus einem Auto mit 0.5.2 gefunden: Der Tester drückte die Lenkradtasten, aber das Kombi bat das Radio nie um einen Zoom-Schritt (Zähler 0 in zwei Fahrten; in einem anderen Auto zeigt derselbe Zähler die Schritte, und der Zoom geht). Unser Teil gibt nur weiter, worum das Kombi bittet. Nicht jedes Lenkrad hat eine Zoom-Taste.

- **Neu in „CarPlay Einstellungen“, unter „Tasten“:** zwei Zeilen, „Kombi-Karte vergrößern“ und „Kombi-Karte verkleinern“. Ein Druck ist ein Schritt für die Karte des Telefons im Kombi, auf demselben Weg wie die Lenkradtasten.
- **Eine Aktion, keine Einstellung:** Sie wirkt sofort, die Seite bleibt, nichts wird gespeichert, keine neue Verbindung.
- **„Vergrößern“ vergrößert immer**, auch wenn die Zeile „Zoom am Lenkrad“ auf „Umgekehrt“ steht. Bei „Aus“ sind beide Zeilen grau.
- **Grenzen:** Das Telefon kennt nur Schritte, keine feste Stufe. Waze reagiert auf Zoom-Befehle nicht, wie bisher.
- **Texte in allen 27 Sprachen** des Menüs (24 Textdateien, jetzt je 123 Texte). **Neuer Debug-Zähler** `zoom_menu`.
- **Nicht an einem Radio geprüft:** wie die zwei Zeilen auf der Seite aussehen. Sie nutzen denselben Baustein wie „Einstellungen zurücksetzen“.
- **Tests:** beide Zeilen unter der Lenkrad-Zeile; ein Druck ist ein Schritt, die Seite wird nicht verlassen; grau und ohne Wirkung, solange der Zoom aus ist; der Schritt wird zuerst gedreht, wenn die Lenkradtasten umgekehrt sind. Die Gegenproben schlagen wie verlangt fehl.

## 0.5.3.13 – Arbeitsstand auf `main` – der Titel geht nach einem Quellenwechsel noch einmal hinaus

Ein Tester meldete, dass der Titel im Kombi der Musik nicht folgt. Sein Protokoll zeigt den ersten Titel und acht Cover ohne Fehler übergeben – und bei jedem neuen Lied diese Reihenfolge: Erst geht der neue Titel ans Kombi, dann meldet unser Cover-Teil dem Kombi die Quelle neu („CarPlay“, einen Moment später wieder „USB“, damit das Kombi nach dem Cover fragt).

- **Der Verdacht:** Ein Kombi, das bei einem Quellenwechsel seine Titelzeile leert, bleibt leer, weil der Titel vor dem Wechsel hinausging. Wir können das Kombi nicht sehen, belegt ist es also nicht.
- **Jetzt:** Nach jedem solchen Quellenwechsel wird die eigene Titel-Funktion des Radios gebeten, noch einmal zu senden. Sie sendet sofort oder merkt es für ihre eigene kurze Pause vor, wie bei jedem Titel.
- **Neuer Debug-Zähler** `track_resent`: wie oft das geschah. Mit `track_changes` und `track_handed` (0.5.3.10) zeigt das nächste Protokoll, ob die Titel die Kombi-Funktion erreichen.
- **Sonst nichts geändert:** Bild, Pfeile und das Cover selbst sind wie zuvor. Radio, USB, Bluetooth und Android Auto bleiben unberührt, wie bisher.
- **Nicht im Auto geprüft.** Test: die Regel (nur nach einem Quellenwechsel, nur solange unser Text genutzt wird und CarPlay spielt) und die Liste der Zähler.

## 0.5.3.12 – Arbeitsstand auf `main` – Debug: jede Einstellung in einer Datei

Wunsch des Eigners nach dem Lesen von Protokollordnern aus Autos: Eine falsche Einstellung muss sofort zu sehen sein. Bisher enthielt ein Protokollordner die Einstellungen als einzelne Dateien, und eine Zeile, die niemand geändert hatte, hinterließ gar keine Datei.

- **Neue Datei** `mst2-eu-settings.txt` im Protokollordner: jede Zeile des Menüs mit dem Wert, der gerade gilt, auch die Zeilen, die niemand geändert hat, je ein `Name=Wert` pro Zeile, dazu das Kombi, das das Radio erkannt hat (`aid=`).
- **Einmal pro Minute nachgesehen**, geschrieben nur bei einer Änderung. Nur feste Wörter und Zahlen.
- **Nur mit der Debug-Datei** `mst2-eu-debug`. Keine Einstellung wird dadurch geändert.
- **Nicht darin:** die Einstellungen des Telefons (zum Beispiel CarPlays Darstellung „Immer dunkel“) und des Radios selbst. Das Telefon teilt sie nicht mit; bitte weiter danach fragen.
- **Tests:** eine Zeile pro Menüzeile und jede Zeile einmal; nicht geänderte Zeilen tragen ihren eingebauten Wert; nach einem Neustart die gespeicherten Werte; einmal geschrieben, bei einer Änderung erneut. Die Gegenproben schlagen wie verlangt fehl.

## 0.5.3.11 – Arbeitsstand auf `main` – Debug: das Abblendlicht neben dem Tag/Nacht-Wert

Ein Tester meldete, Tag und Nacht reagiere im Kombi nicht (berichtigt in 0.5.3.17: Es war eine dunkle Kombi-Karte am Tag). Die Protokolle seiner Fahrten zeigen den Tag/Nacht-Wert des Autos als „Tag“, während die Karte lief; unser Teil hat also „Tag“ gesendet – für diesen Wert richtig. Offene Frage: Ist dieser Wert in jedem Auto der richtige?

- **Wonach sich die Kartenfarben richten (unverändert):** nach dem eigenen Tag/Nacht-Wert des Radios, demselben, den die Werks-Karte im Kombi nutzt.
- **Neu, nur eine Aufzeichnung:** Das Radio kennt auch das Abblendlicht als eigenen Wert. Die Werks-Software dieses Radios fragt ihn nicht ab, deshalb weiß noch niemand, ob ein Auto ihn liefert. Mit der Debug-Datei fragt unser Teil ihn jetzt einmal an und schreibt jede Änderung nach `mst2-eu-light.car` und ins Ereignisprotokoll, zusammen mit dem Tag/Nacht-Wert dieses Augenblicks.
- **Geschaltet wird damit nichts.** Ein Protokoll aus einem Auto zeigt, ob beide Werte übereinstimmen. Erst dann wird entschieden, ob die Kartenfarben dem Abblendlicht folgen sollen.
- **Ohne die Debug-Datei** wird nichts angefragt und nichts geschrieben.
- **Tests:** Inhalt, einmal geschrieben, jede Änderung geschrieben, die Tag/Nacht-Datei bleibt unberührt, ein fehlgeschlagenes Schreiben wird wiederholt. Gegenprobe: Ohne die Regel „gleicher Wert“ schlägt der zweite Test fehl.

## 0.5.3.10 – Arbeitsstand auf `main` – Debug: wie viele Titel ans Kombi übergeben wurden

Ein Protokoll aus einem Auto mit 0.5.2 zeigte den ersten Titel und acht Cover, die ans Kombi übergeben wurden; der Tester sah dort trotzdem keinen Titel. Ob auch die späteren Titel übergeben wurden, konnte die Aufzeichnung nicht sagen: Notiert wurde nur der erste.

- **Neue Zähler** im Debug-Zustand des HMI-Teils: `track_changes` (wie oft sich Titel, Interpret, Album, Cover oder Wiedergabezustand des Telefons geändert haben), `track_handed` (wie oft unser Text statt „Apple CarPlay“ an die Kombi-Funktion ging) und `track_errors`.
- **Nur Zahlen.** Kein Titel, kein Interpret, kein Album wird irgendwo geschrieben.
- **Sonst nichts geändert.** Der Weg des Titels ins Kombi ist wie in 0.5.3.9.
- **Tests:** Die Liste der Zähler und die Zustandsdatei sind mit den drei neuen Namen am Ende festgeschrieben; davor hat sich nichts verschoben.

## 0.5.3.9 – Arbeitsstand auf `main` – Debug: ein Radio im Leerlauf löscht die Aufzeichnung einer Fahrt nicht mehr

In einem Protokollordner aus einem Auto mit 0.5.2 gefunden: Das Telefon schickte jede Abbiegung mit ihrer Entfernung, unser Teil schrieb 423 Sätze von Werten ohne Fehler ans Kombi – aber die Aufzeichnung, welcher Pfeil und welche Entfernung geschrieben wurden (`mst2-eu-hmi.trace`), enthielt nichts von der Fahrt.

- **Ursache:** Solange nichts veröffentlicht wird, wiederholte die Aufzeichnung ihre Zeile „nichts gezeigt“ alle 10 Sekunden als Lebenszeichen. Das Radio blieb nach der Fahrt an; nach etwa einer halben Stunde erreichte die Datei ihre Grenze von 16 KiB und wurde geleert.
- **Jetzt:** Solange nichts veröffentlicht wird, kommt das Lebenszeichen alle 5 Minuten. Solange Werte veröffentlicht werden, bleibt es bei 10 Sekunden. Und eine volle Datei wird als `mst2-eu-hmi.trace.1` aufgehoben, bevor sie neu beginnt; auf der Karte liegen dann beide.
- **Nur mit der Debug-Datei** `mst2-eu-debug`, wie bisher. Nur Zahlen und feste Wörter, keine Straße, kein Ort.
- **Tests:** kein Lebenszeichen in 20 Sekunden Leerlauf, zwei in zehn Minuten Leerlauf; vier Zeilen in 30 s, solange Werte veröffentlicht werden; eine volle Datei wird mit den ersten Zeilen der Fahrt aufgehoben. Gegenprobe: Mit der alten Regel schlägt die erste davon fehl.

## 0.5.3.8 – Arbeitsstand auf `main` – Pfeil geradeaus ausgeschaltet: die Anweisung des Telefons springt ein

Vom Eigner entschieden, beim Schreiben der Situationen-Liste gefunden; nicht in einem Auto gesehen.

- **Vorher:** Bei der Menüwahl „Pfeil geradeaus: Nie“ (oder „ab 5, 3, 1 km“) zeigt das Kombi kein Symbol, solange die Abbiegung weit ist – dafür ist die Wahl da. Bei der Kartenansicht „Automatisch“ zeigte die Karte aber auch keine Anweisung, die nächste Abbiegung stand also nirgends.
- **Jetzt:** Für diese Strecke wird das Telefon um die Karte mit seiner Anweisung gebeten. Sobald der Pfeil der Abbiegung ins Kombi geschrieben ist, kommt sofort wieder die Karte allein. Der Wechsel zur Anweisung wartet zehn Sekunden, wie jeder Wechsel zurück.
- **Unverändert:** die Auslieferung „Immer“ (das Kombi hat dann immer ein Symbol), die Werte fürs Kombi und die anderen Kartenansichten.
- **Tests:** sechs neue Zeilen in der Situationen-Liste (Immer / Nie / ab 3 km, weit und nah), jede gegen den echten Plan geprüft, dazu der ganze Weg weit → nah. Gegenprobe: Ohne die neue Regel schlägt die Zeile „Nie, Abbiegung weit“ fehl.
- [docs/SITUATIONEN.md](docs/SITUATIONEN.md#deutsch) hat die neuen Zeilen; ihr offener Punkt 2 ist erledigt.

## 0.5.3.7 – Arbeitsstand auf `main` – eine Angabe des Telefons steht im Kombi oder in der Karte, nie nirgends

Beim Nachlesen gefunden, nicht in einem Auto. Bei der Kartenansicht „Automatisch“ wurde das Telefon um die Karte allein gebeten, sobald Abbiegedaten ankamen. In zwei Fällen hatte das Radio dann nichts zu zeichnen, die Angabe stand also weder im Kombi noch in der Karte.

- **Die Fälle:** eine Route, deren Manöverart noch nicht bekannt ist oder für die das Radio kein Symbol hat; und eine Neuberechnung oder beendete Route, wenn davor nichts gezeichnet war (es gibt kein letztes Bild zum Stehenlassen).
- **Jetzt:** Die Automatik fragt, ob das Radio ein Symbol zu zeichnen hat. Wenn nicht, bleiben die Anweisungen des Telefons. Die Werte fürs Kombi selbst sind unverändert.
- **Die Liste aller Situationen** ist jetzt eine öffentliche Seite: [docs/SITUATIONEN.md](docs/SITUATIONEN.md#deutsch), mit der offenen Arbeit für Pfeile, Entfernungen und Texte.
- **Tests:** eine Tabelle mit 17 Situationen, jede zweimal geprüft (die Regel und das, was der echte Plan fürs Kombi schreibt – beide müssen übereinstimmen), dazu die Reihenfolge der Zustände. Gegenprobe: Mit der alten Regel schlägt die Tabelle bei „Art noch nicht bekannt“ fehl.
- **Nicht geändert, zu entscheiden:** Bei „Pfeil geradeaus: Nie / ab 5, 3, 1 km“ zeigt das Kombi auf eigenen Wunsch des Fahrers kein Symbol, solange die Abbiegung weit ist, und die Karte zeigt auch keine Anweisung.

## 0.5.3.6 – Arbeitsstand auf `main` – Informationsseite: die Version ist wieder lesbar

Aus einem Auto mit 0.5.2 gemeldet ([Issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11#issuecomment-8306314989)): Die Zeile „Radio und Paket“ der Informationsseite zeigte „MST2_EU_VW_P087“ und keine Version.

- **Ursache:** Der Wert lautet „MST2_EU_VW_P0879D 0.5.2“. Die Wertspalte der radioeigenen Zeile ist schmaler als die alte Seite, der Text endete deshalb vor der Version.
- **Jetzt:** Die Version steht vorn, dahinter der kurze Name des Software-Stands, zum Beispiel „0.5.2 P0879D“. Der längste Wert passt in die Spalte.
- **Tests:** zwei neue Prüfungen im Test der Menü-Einstellungen (Version vorn; eine bloße Version bleibt; der längste Wert passt). Gegenprobe: Mit dem alten Text schlägt der Test fehl.
- **Noch nicht in einem Auto gesehen.** Aus demselben Bericht, unverändert: die dunklen Überschriften (in 0.5.3.2 korrigiert) und die zwei Zeilen zur Lage der Anzeigen des Telefons (Hauptseite „Lage der Anweisung“, Seite Erweitert „Lage der Anzeigen“) – das sind zwei verschiedene Dinge, ihre Namen werden klarer gemacht.

## 0.5.3.5 – Arbeitsstand auf `main` – Menü: kürzere Namen für die Zeilen mit Auswahl, in allen 27 Sprachen

Arbeitsstand auf `main`; kein Download. Vierte Korrektur nach den ersten Fotos von 0.5.2 aus einem Auto. **Nur am Rechner geprüft.**

- **Was die Fotos zeigten:** In einer Zeile mit Auswahl hat der Name nur die linke Hälfte der Zeile. „Ansicht wechseln mit OK“, „Karten-Zoom am Lenkrad“ und „Radio-Bildschirm: Skalierung (%, iOS 26+)“ wurden abgeschnitten („Ansicht wechseln mit“, „Karten-Zoom am“, „Radio-Bildschirm:“).
- **Jetzt, Namen:** Jeder Name, der neben einem Wert steht, hat höchstens 20 Zeichen, jeder Wert höchstens 18, in allen 27 Sprachen (142 Namen und 16 Werte wurden gekürzt). Beispiele: „OK-Taste: Ansicht“, „Zoom am Lenkrad“, „Oberer Kartenrand“, „Unterer Kartenrand“; auf der Informationsseite „Pfeil-Daten“.
- **Jetzt, der Bildschirm des Radios:** Die Zeile heißt „Skalierung (%)“ und steht unter einer eigenen Überschrift „Radio-Bildschirm (iOS 26+)“. Wie bisher wirkt sie erst ab iOS 26.
- **Die französischen Texte**, die ein Mitwirkender berichtigt hat, sind dort, wo sie zu lang waren, genauso gekürzt.
- **Vor einem Auto nicht bekannt:** die genaue Breite der beiden Hälften. Die Grenzen stammen aus den Fotos (ein Name aus 22 schmalen Buchstaben passte, einer aus 22 breiten nicht).
- **Am Rechner geprüft:** Ein neuer Test liest alle 27 Sprachen und schlägt bei jedem längeren Namen oder Wert fehl; mit einer engeren Grenze schlägt er an, wie er soll.

## 0.5.3.4 – Arbeitsstand auf `main` – nur Debug: wohin das Radio die Zeilen und ihre Teile setzt

Arbeitsstand auf `main`; kein Download. Nur mit der Debug-Datei `mst2-eu-debug` auf der Karte; ohne sie wird nichts geschrieben. **Nur am Rechner geprüft.**

- **Warum:** Auf den ersten Fotos von 0.5.2 aus einem Auto sitzt unsere Zeile „CarPlay Einstellungen“ auf der App-Connect-Seite zu hoch, dicht am Titel. Die Fotos sagen nicht, warum, und die Protokolle enthalten bisher nur Namen, keine Lagen. Auf Verdacht korrigieren wir das nicht.
- **Was geschrieben wird:** einmal je Start des Radios für die App-Connect-Seite und einmal für die erste Seite von uns: Lage und Größe der Liste, jeder ihrer Zeilen (gezeigt oder versteckt) und der Teile unserer ersten zwei Zeilen – die Namen, die der Hersteller des Radios ihnen gab, und Zahlen. Keine Texte, nichts vom Auto, vom Telefon oder von der Fahrt.
- **Was wir brauchen:** einen Protokollordner von Karte 1 mit der Debug-Datei, nachdem die App-Connect-Einstellungen und „CarPlay Einstellungen“ einmal geöffnet wurden.
- **Am Rechner geprüft:** zwei Prüfungen mehr im Seitentest; ohne die Aufzeichnung schlägt er fehl.

## 0.5.3.3 – Arbeitsstand auf `main` – Menü: eine Zeile zu einer Unterseite ist eine schlichte Taste

Arbeitsstand auf `main`; kein Download. Dritte Korrektur nach den ersten Fotos von 0.5.2 aus einem Auto. **Nur am Rechner geprüft.**

- **Was die Fotos zeigten:** „Erweitert“, „System“, „Information“ und unsere Zeile „CarPlay Einstellungen“ auf der App-Connect-Seite des Radios trugen den kleinen Pfeil, der für eine Auswahlliste steht. Auf der App-Connect-Seite stand dieser Pfeil sogar abseits der Zeile.
- **Jetzt:** Eine Zeile zu einer Unterseite ist eine schlichte Taste, wie in den eigenen Menüs des Radios. Der Pfeil bleibt bei den Zeilen mit einer Auswahl.
- **Noch offen:** Auf der App-Connect-Seite sitzt unsere Zeile zu hoch, dicht am Titel. Die Fotos sagen nicht, warum; siehe 0.5.3.4.
- **Am Rechner geprüft:** Der Seitentest erwartet die schlichte Taste; mit der alten Regel schlägt er fehl.

## 0.5.3.2 – Arbeitsstand auf `main` – Menü: Überschriften in der Farbe des Seitentitels

Arbeitsstand auf `main`; kein Download. Zweite Korrektur nach den ersten Fotos von 0.5.2 aus einem Auto. **Nur am Rechner geprüft.**

- **Was die Fotos zeigten:** Die Überschriften unserer Seiten („Karte im Kombi“, „Pfeile und Texte“, „Tasten am Lenkrad“, „Weiteres“, „Bild und Tempo“) waren kaum zu lesen. Eine Überschrift ist eine Zeile des Radios ohne ihren Rahmen; der Name behielt die Farbe, die eine Zeile auf ihrem Rahmen hat, und ohne Rahmen steht diese Farbe auf der dunklen Seite.
- **Jetzt:** Eine Überschrift steht in der Farbe, die das Radio für den Titel der Seite verwendet.
- **Unverändert:** Jede andere Zeile behält die Farbe, die das Radio ihr gab; nicht änderbare Zeilen bleiben grau.
- **Vor einem Auto nicht bekannt:** ob die Farbe allein die Überschriften so klar macht wie die eigenen des Radios (zum Beispiel „MirrorLink“ auf derselben Seite).
- **Am Rechner geprüft:** eine Prüfung mehr im Seitentest; ohne die neue Regel schlägt er fehl. Nach dem Verlassen der Seite ist die Farbe wieder die des Radios.

## 0.5.3.1 – Arbeitsstand auf `main` – Menü: der Name einer Zeile ohne Wert rechts nutzt die ganze Zeile

Arbeitsstand auf `main`; kein Download. Erste Korrektur nach den ersten Fotos von 0.5.2 aus einem Auto. **Nur am Rechner geprüft.**

- **Was die Fotos zeigten:** Eine Zeile des Radios hat zwei Hälften, links den Namen und rechts einen Wert, dazwischen einen dünnen Strich. Unsere Zeilen nutzten die linke Hälfte für den Namen auch dort, wo rechts nichts steht. Längere Namen wurden abgeschnitten („Ankunftszeit im“, „Bild direkt, ohne“, „Einstellungen“), und der dünne Strich stand mitten in Schaltern, in Zeilen zu einer Unterseite und in Überschriften.
- **Jetzt:** Eine Zeile ohne Wert rechts – ein Schalter, eine Zeile zu einer Unterseite, eine Überschrift, die Zeile „Einstellungen zurücksetzen“ – gibt ihre ganze Breite dem Namen, bis dorthin, wo der Wert der Radio-Zeile endet, und der dünne Strich ist dort ausgeblendet.
- **Unverändert:** Zeilen mit einer Auswahl behalten das Aussehen des Radios: Name, Strich, Wert, Pfeil. Ihre Namen sind stellenweise noch zu lang; das ist der nächste Schritt.
- **Wie bisher:** Alles Geänderte wird beim Verlassen der Seite zurückgestellt.
- **Am Rechner geprüft:** Der Seitentest hat drei Prüfungen mehr (Überschrift, Schalter, Auswahl); mit abgeschalteter neuer Regel schlägt er fehl.

## 0.5.2 Public Beta – 2027-01-02 – das Menü dort, wo es hingehört, Kartenansicht „Automatisch“, das Kombi bekommt seine Werte immer

**Danke** an alle, die Fahrten, Fotos, Einstellungen und Protokollordner geschickt haben, hier in den Issues und in der Telegram-Gruppe. Das meiste in dieser Version antwortet auf das, was ihr berichtet oder gewünscht habt.

**Ehrlicher Hinweis:** Von 0.5.2 ist noch nichts auf einem Radio gelaufen. Es ist ein großer Schritt (22 Arbeitsstände). Geprobt ist es am Rechner mit den echten Paketen für beide Software-Stände: Neuinstallation, Update vom veröffentlichten 0.5.0 und 0.5.1, dieselbe Karte noch einmal, Deinstallation, Karte 2 über die Versionen hinweg und der Rückweg auf 0.5.1. **0.5.1 Public Beta bleibt erhalten** als die Version, die in Autos läuft.

**So bekommst du es**

- **Neuinstallation:** mit Karte 1 (Radio frei von jeder früheren Version bis beta.51 und von anderen Paketen).
- **Update von 0.5.0 oder 0.5.1 Public Beta:** Karte 1 von 0.5.2 aktualisiert an Ort und Stelle. Es wird nichts deinstalliert, die Menü-Einstellungen bleiben (außer den entfernten Zeilen; die Kartenansicht wird einmal auf „Automatisch“ gestellt), die Sicherung der Originaldateien wird nicht angefasst, die vier Systemdateien sind dieselben und bleiben unberührt.
- **Deinstallation:** Karte 2. Es bleibt nichts zurück. Karte 2 von 0.5.2 passt auch zu 0.5.0 und 0.5.1, und deren Karten 2 passen zu 0.5.2.
- Arbeitsstände, die aus `main` gebaut wurden (0.5.2.1 bis 0.5.2.22), werden genauso aktualisiert.

**Zurück auf 0.5.1, falls etwas nicht geht**

0.5.2 ist ein großer Schritt. Läuft bei dir etwas nicht sauber, geht es so zurück – und sag uns bitte, was passiert ist:

1. 0.5.2 mit **Karte 2** deinstallieren (Schritte unten). Das Radio ist dann auf seinen Originaldateien; von 0.5.2 bleibt nichts zurück. Die Menü-Einstellungen sind damit weg.
2. [0.5.1 Public Beta](https://github.com/Matze89x/mst2d-carplay-aid/releases/tag/v0.5.1) mit dessen Karte 1 installieren, wie eine Neuinstallation.

Karte 1 von 0.5.1 nicht in ein Radio stecken, das noch 0.5.2 trägt: Ein Paket aktualisiert nur nach oben und lehnt ab (ROT, nichts geändert). Dieser Rückweg ist am Rechner mit den echten Paketen geprobt.

**Was neu ist** (jeder einzelne Schritt: die Abschnitte 0.5.2.1 bis 0.5.2.22 unten)

**Das Menü ist dorthin umgezogen, wo es hingehört**

- **Neuer Platz:** Menü > App-Connect > Einstellungen, als eine Zeile mehr **„CarPlay Einstellungen"** auf der Seite des Radios. Gezeichnet wird mit den eigenen Zeilen des Radios (Rahmen, Schrift, Pfeil, Haken); es sieht also aus wie die anderen Einstellungen des Autos. Name und Zeilen in allen 27 Sprachen.
- **Eine Wahl wirkt sofort.** Kein „Speichern", kein „Verwerfen".
- **Aufgeräumt:** eine Hauptseite mit den Überschriften „Karte im Kombi", „Pfeile und Texte", „Tasten am Lenkrad" und die Seiten „Erweitert" und „System". „Einstellungen zurücksetzen" fragt erst nach.
- **Die alte Kachel „CarPlay AID" im Hauptmenü bleibt vorerst** als Rückweg, bis Autos den neuen Platz bestätigen. Bitte sagt uns, ob die neue Zeile erscheint, und schickt ein Foto davon.
- Die Idee, eigene Zeilen auf die Seite des Radios zu setzen, stammt von [xPaiiN/mst2-carplay-vc](https://github.com/xPaiiN/mst2-carplay-vc) (MIT) - danke. Der Code ist unser eigener; das Paket enthält weiter keine Datei des Radios.

**Neue Auswahl**

- **Ansicht der Karte „Automatisch" – jetzt die ausgelieferte Einstellung, auch nach einem Update:** Sobald das Telefon Abbiegedaten schickt, wird es um die Karte allein gebeten; Pfeil, Straße, Spuren, Restweg und Ankunft stehen dann in den Rundinstrumenten und in der Zeile über der Karte, und nichts steht doppelt. Ohne Abbiegedaten (zum Beispiel Waze) zeigt das Telefon seine eigenen Karten im Kartenbild. Wer von Hand eine andere Ansicht wählt, behält sie; „Einstellungen zurücksetzen" ergibt Automatisch.
- **Das Kombi bekommt seine Werte bei jeder Fahrt mit Abbiegedaten**, egal was die Karte zeigt – auch in der Ansicht „Mit Anweisung" (Pfeil und Straße stehen dort dann zweimal, nach eigener Wahl).
- **Die Zeile „Ankunftszeit" heißt jetzt „Ankunftszeit im Kartenbild":** Sie schaltet nur das Feld, das das Telefon ins Kartenbild zeichnet. Die Ankunftszeit in der Zeile über der Karte kommt vom Kombi.
- **Für die Fehlersuche (nur mit der Debug-Datei):** Eine kleine Aufzeichnung sagt mit Y/N-Marken, welche Werte im Kombi ankamen und welche App geführt hat (`hook_mst2-eu-hmi.flags`). Keine Straßennamen darin.
- **Abbiegepfeil:** Standard / Früher / Immer. **Pfeil geradeaus:** Immer / Ab 5, 3 oder 1 km / Nie.
- **Lage der Anzeigen:** Automatisch / Links / Mitte / Rechts.
- **Kombi-Ansicht folgen (Test), 12,3 Zoll:** Bei kleinen Rundinstrumenten und breiter Karte darf das Telefon seine Anzeigen weiter nach außen setzen. Ab Werk an; es wirkt nur, wenn das Kombi seine Ansicht nennt, sonst ist alles wie bisher. Sitzen die Anzeigen falsch: ausschalten und uns Bescheid geben.
- **Skalierung des Radio-Bildschirms** (100 bis 125 %): Das Telefon zeichnet kleiner, es passt mehr auf den Bildschirm. **Wirkt erst ab iOS 26**; ältere Versionen beachten es nicht. Idee: xPaiiN/mst2-carplay-vc.

**Entfernt**

- **Das Tempolimit-Schild des Telefons** wird nicht mehr angeboten; Radio und Auto zeigen das Limit selbst. Damit entfällt auch die Regel, die am 12,3-Zoll-Kombi die Anzeigen nach unten schob.
- **Die Zeile „Sprache":** Das Menü spricht immer die Sprache des Radios.
- **Die drei Musik-Schalter:** Titel, Interpret und Titelbild im Kombi sind immer an.
- **Die Zeile „Farben der Karte“:** Die Farben der Karte richten sich nach dem Auto, wie beim Werksnavi. Wer die Karte immer dunkel will, stellt das am Telefon ein, in den CarPlay-Einstellungen („Darstellung“).
- Gespeicherte Werte der entfernten Zeilen werden beim Update gelöscht.

**Karten**

- Karte 1 bleibt stecken: Das Systemprotokoll liegt nicht mehr vielfach auf der Karte.
- Ein Start, der nur Protokolle schreibt, zeigt ein eigenes Bild „LOGS ONLY" statt Grün.

**Gut zu wissen:** Die Zoomtasten am Lenkrad wirken in Apple Karten und Google Maps, nicht in Waze (das Telefon nimmt den Befehl an, Waze setzt ihn nicht um).

## 0.5.2.22 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Kombi bekommt seine Werte auch in der Kartenansicht „Mit Anweisung“

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.**

- **Bisher:** Solange das Telefon eigene Anweisungskarten in die Karte zeichnete (Ansicht „Mit Anweisung“), hielt unser Pfeil-Teil alles zurück – kein Pfeil, keine Straße, und auch kein Restweg und keine Ankunft in der Zeile über der Karte.
- **Jetzt:** Die Werte fürs Kombi werden geschrieben, egal was die Karte zeigt: Pfeil, Entfernung, Straße, Spuren, Restzeit, Restweg, Routenstatus. Die Zeile über der Karte und die Rundinstrumente sind bei jeder Fahrt mit Abbiegedaten gefüllt.
- **Was das für „Mit Anweisung“ heißt:** Pfeil und Straße stehen dort zweimal – in der Karte vom Telefon und im Rundinstrument vom Radio. Das ist die Wahl dessen, der diese Ansicht von Hand einstellt. Die ausgelieferte Ansicht „Automatisch“ bittet das Telefon um die Karte allein, sobald Abbiegedaten ankommen, dort steht also nichts doppelt; bei „Nur Karte“ ebenso.
- **Unverändert:** Nichts wird geschrieben, solange das Werksnavi führt, bei ausgeschaltetem Schalter „Pfeile des Radios“ oder ohne Abbiegedaten der App.
- **Am Rechner geprüft:** Der Test des ganzen Kreises (alle 24 Kombinationen des Menüs) erwartet die Werte im Kombi jetzt für alle drei Ansichten; mit dem wieder eingebauten Zurückhalten schlägt er fehl.

## 0.5.2.21 – Arbeitsstand, Teil von 0.5.2 Public Beta – Fehler behoben: Kartenansicht „Automatisch“ verließ die Karten des Telefons nie

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.**

- **Der Fehler (in den Arbeitsständen 0.5.2.10 bis 0.5.2.20, beim Lesen des eigenen Quelltexts gefunden, kein Auto hat ihn gezeigt):** „Automatisch“ beginnt mit den Karten des Telefons. Solange das Telefon Karten zeichnet, hält unser Pfeil-Teil seine Werte zurück (damit nichts doppelt steht). „Automatisch“ wartete darauf, dass das Radio seine Pfeile *zeigt*, bevor es um die Karte allein bat – die wurden aber genau deshalb zurückgehalten. Die beiden Regeln warteten aufeinander: Die Karten blieben für immer, und das Kombi bekam weder Pfeile noch die Werte der Zeile über der Karte (Restweg, Ankunft).
- **Schwerer wog es seit 0.5.2.18,** weil „Automatisch“ dort der ausgelieferte Wert wurde.
- **Jetzt:** „Automatisch“ bittet um die Karte allein, sobald Abbiegedaten des Telefons ankommen, *die gezeichnet werden dürfen* – ob sie in dem Moment zurückgehalten werden, zählt nicht. Mit der Karte allein wird nichts mehr zurückgehalten: Pfeile, Straße, Spuren, Restweg und Ankunft gehen ans Kombi.
- **Unverändert:** zurück zu den Karten des Telefons nach zehn Sekunden ohne Abbiegedaten; die Auswahlen „Mit Anweisung“ und „Nur Karte“ arbeiten wie bisher.
- **Am Rechner geprüft:** der ganze Kreis (Karten – Abbiegedaten – Karte allein – Pfeile frei – keine Daten – wieder Karten) als Test; mit der alten Regel schlägt der Test fehl.
- **Neuer Test des ganzen Kreises für jede Kombination des Menüs** (`CircleCheck`, 126 Prüfpunkte): die drei Kartenansichten x Pfeile des Radios an/aus x Abbiegedaten ja/nein x Werksnavi führt oder nicht, durch die echten Regeln gemeinsam, Takt für Takt. Geprüft wird: nie die Karten des Telefons und unsere Werte im Kombi gleichzeitig; wer die Führung zeigt; dass Pfeil, Entfernung, Straße, Restzeit, Restweg und Routenstatus alle geschrieben werden, wenn das Kombi bedient wird; dass nichts hin- und herspringt. Mit der alten Regel schlägt auch er fehl.
- **Im Auto noch zu sehen:** ob das Telefon sofort neu zeichnet, wenn ihm während der Fahrt die andere Form gesagt wird.

## 0.5.2.20 – Arbeitsstand, Teil von 0.5.2 Public Beta – Menüzeile „Ankunftszeit“ heißt jetzt „Ankunftszeit im Kartenbild“

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.** Es ändert sich nur ein Name.

- **Warum:** Die Zeile wurde als Schalter für die Ankunftszeit in der Zeile über der Karte verstanden. Das ist sie nicht: Sie schaltet nur das kleine Ankunftsfeld, das das Telefon **in das Kartenbild** zeichnet (in der Ansicht mit Anweisung).
- **Die Ankunftszeit in der Zeile über der Karte** kommt vom Kombi selbst, gefüttert von unserem Pfeil-Teil (Schalter „Pfeile des Radios“). Diese Zeile berührt sie nicht.
- **In allen 27 Sprachen umbenannt.** Die Einstellung, ihr gespeicherter Wert und ihre Wirkung sind unverändert.

## 0.5.2.19 – Arbeitsstand, Teil von 0.5.2 Public Beta – Debug: Ja/Nein-Protokoll, was im Kombi ankam, mit der App, die führt

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.** An der Anzeige ändert sich nichts.

- **Warum:** Schreibt ein Tester „keine Pfeile“ oder „die Zeile über der Karte ist leer“, mussten wir raten, welche App lief und ob überhaupt eine Route aktiv war.
- **Neu, nur mit der Debug-Datei `mst2-eu-debug` auf der Karte:** ein kleines Protokoll `hook_mst2-eu-hmi.flags` neben der Zahlenspur. Eine Zeile je Änderung (höchstens eine pro Sekunde) und eine alle 60 Sekunden, nie mehr als 8 KiB:
  `c=100000 nav=y ps=1 app=Google_Maps arg=y st=y sg=n ln=n rs=y cp=y map=n`
- **Was die Kennzeichen sagen** (y = ja, n = nein, - = nicht bekannt):
  - `nav` die Führung des Telefons soll gezeigt werden; `ps` der Zustand der Route am Telefon als Zahl (0 keine, 1 gesetzt, 2 angekommen, 3 lädt, 4 ortet, 5 rechnet neu, 6 auf dem Weg zur Route)
  - `app` die App, die die Routendaten schickt; `arg` diese App sagt, dass sie Abbiegedaten liefert
  - `st` eine Straße, `sg` ein Schildtext, `ln` Spuren wurden ans Kombi gegeben; `rs` dem Kombi wurde „eine Route wird gezeigt“ gemeldet
  - `cp` dem Radio wurde „das Telefon führt“ gemeldet (sein Hinweis „Navigation auf dem Mobilgerät“); `map` das Telefon belegt den Kartenplatz im Kombi
- **Woher App und `arg` kommen:** zwei Felder der Routennachricht des Telefons, die unser Leseteil kannte, aber nicht übernahm (19 und 20). Sie stehen jetzt in der Zustandsdatei als `app=` und `apprg=`. **Ob jedes Telefon und jede App sie schickt, ist nicht bekannt;** ohne sie steht im Protokoll `app=- arg=-`.
- **Datenschutz:** keine Straße, kein Ziel, keine Position – Ja/Nein-Kennzeichen, eine Zahl und der Name der App. Vom Namen bleiben nur Buchstaben, Ziffern, Punkt und Strich, höchstens 31 Zeichen.
- **Ohne die Debug-Datei wird nichts geschrieben.** Karte 2 entfernt die Datei wie jede andere RAM-Datei von uns.
- **Nicht im Protokoll:** ob das Werksnavi die aktuelle Straße kennt (die Mitte der Zeile über der Karte). Diesen Dienst aus dem Leseteil heraus zu fragen ist ein Risiko, das wir ohne Auto nicht eingehen.

## 0.5.2.18 – Arbeitsstand, Teil von 0.5.2 Public Beta – Kartenansicht „Automatisch“ ab Werk, und beim Update einmal für alle

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.**

- **Was „Automatisch“ macht** (gebaut in 0.5.2.10, bisher ein Versuch, den man wählen musste): Solange das Radio seine eigenen Pfeile zeigt – die Zeile über der Karte mit Restweg, Straße und Ankunftszeit und den Pfeil im Rundinstrument –, wird das Telefon um die Karte allein gebeten. Seine Abbiegekarte und sein Ankunftsfeld würden dasselbe ein zweites Mal sagen. Ohne Abbiegedaten (eine Karten-App, die keine schickt, Pfeile ausgeschaltet, keine Route) zeigt das Telefon wieder seine eigenen Karten.
- **Neu: Das ist der ausgelieferte Wert.** Eine Neuinstallation beginnt mit „Automatisch“.
- **Neu: Beim Update werden alle einmal auf „Automatisch“ gestellt.** Eine Ansicht, die eine frühere Version behalten hat („Mit Anweisung“ oder „Nur Karte“, auch von der OK-Taste am Lenkrad), verlässt beim ersten Start den Speicher. Die anderen Einstellungen bleiben.
- **Eine eigene Wahl danach gilt und bleibt:** Wer im Menü wieder „Mit Anweisung“ oder „Nur Karte“ einstellt oder die Ansicht mit der OK-Taste wechselt, behält das über Neustarts und spätere Updates.
- **„Einstellungen zurücksetzen“** ergibt „Automatisch“.
- **Was in jedem Fall im Bild bleibt:** was die Karten-App selbst in die Karte zeichnet – die Route, kleine Pfeile auf der Straße, Straßennamen.
- **Ehrlicher Stand:** „Automatisch“ hat noch kein Auto gezeigt. Fehlen die Karten dort, wo man sie haben will: „Mit Anweisung“ wählen und uns schreiben, möglichst mit Foto.

## 0.5.2.17 – Arbeitsstand, Teil von 0.5.2 Public Beta – die Menüzeile „Farben der Karte“ ist weg

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.**

- **Entfernt:** die Zeile „Farben der Karte“ (Automatisch, Auto direkt (DSI), Immer hell, Immer dunkel) mit ihren Texten in allen 27 Sprachen. Die erste Seite des Menüs hat eine Zeile weniger.
- **Warum:** Das Telefon hat diese Wahl selbst. In den CarPlay-Einstellungen des Telefons (die App „Einstellungen“ auf dem CarPlay-Bildschirm, „Darstellung“) lässt sich die Karte auf immer dunkel oder auf automatisch stellen. Eine zweite Zeile im Radio für dasselbe hat nur verwirrt.
- **Was jetzt gilt:** Die Farben der Karte richten sich nach dem Auto, wie beim Werksnavi (sein Tag-/Nacht-Design: Licht, Lichtsensor, Tunnel). Nie nach Uhr, Datum oder Ort. Das Radio liest den Tag-/Nacht-Wert des Autos weiter und gibt ihn an das Telefon; an diesem Teil hat sich nichts geändert.
- **Eine gespeicherte Wahl wird gelöscht:** Was eine frühere Version für diese Zeile behalten hat, verlässt den Speicher beim nächsten Start, und ihre Schalterdatei wird entfernt. Ein Radio, das auf „Immer hell“ oder „Immer dunkel“ stand, folgt nach dem Update wieder dem Auto.
- **Nicht bekannt:** ob die eigene Einstellung des Telefons „immer dunkel“ auch die Karte im Kombi erreicht oder nur den Bildschirm des Radios. Das hat noch kein Auto gezeigt.
- **Zur Fehlersuche** liest der CarPlay-Teil die Schalterdatei `/dev/shmem/mst2-eu-feat-night` weiterhin, wenn jemand sie von Hand anlegt (siehe `docs/SCHALTER.md`); das Menü schreibt sie nicht mehr und entfernt sie beim nächsten Start.

## 0.5.2.16 – Arbeitsstand, Teil von 0.5.2 Public Beta – 12,3 Zoll: die Anzeigen des Telefons folgen den zwei Ansichten des Kombis (Test, mit Menüschalter)

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.**

- **Wozu:** Das 12,3-Zoll-Kombi hat zwei Ansichten – große Rundinstrumente mit schmaler Karte und kleine Rundinstrumente mit breiter Karte. Bei der breiten Ansicht darf das Telefon Abbiegekarte und Ankunftszeit weiter nach außen setzen. Bildgröße, Auflösung und Bildrate bleiben gleich; es ändert sich nur der Bereich, den das Telefon freihält.
- **Neuer Menüschalter „Kombi-Ansicht folgen (Test)“** (Erweitert, unter „Anzeigebereich“), in allen 27 Sprachen. **Ab Werk an.** Eine Änderung verbindet CarPlay kurz neu.
- **Ausgeschaltet ist alles wie bisher:** Das Radio fragt das Kombi nicht nach seiner Ansicht, und das Telefon bekommt einen Bereich genannt.
- **Eingeschaltet ändert sich ebenfalls nichts, solange das Kombi seine Ansicht nicht nennt:** Das Radio fragt seinen Kombi-Dienst einmal nach der Ansicht. Nur wenn das Kombi mit „normal“ oder „groß“ geantwortet hat, bekommt das Telefon bei der nächsten Verbindung einen zweiten, breiteren Bereich genannt und wird gebeten, ihn zu nutzen, solange das Kombi die breite Ansicht zeigt. Ein Kombi, das nichts sagt, lässt alles wie bisher.
- **Bisher** brauchte dieser Teil die Debug-Datei und eine zweite Datei `mst2-eu-viewtest` auf der Karte. Diese Datei wird nicht mehr gebraucht und nicht mehr gesucht. Das Protokoll `mst2-eu-clusterview.log` wird weiter nur mit der Debug-Datei geschrieben.
- **10,25-Zoll-Kombi:** Die Anzeigen des Telefons nutzen schon die ganze Breite; der Schalter ändert dort nichts.
- **Ehrlicher Stand:** Noch kein Auto hat gezeigt, ob das Kombi seine Ansicht nennt und welche Zahl zu welcher Ansicht gehört. Es ist ein Test; sitzen die Anzeigen damit falsch, ausschalten und uns Bescheid geben, möglichst mit einem Foto beider Ansichten.
- **Am Rechner geprüft:** die Regel (Menü aus, keine Antwort, unbekannte Zahl: ein Bereich) und die Menüzeile mit ihrer Datei, je mit einem absichtlich eingebauten Fehler, den die Tests erkennen.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.15 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Menü zieht dahin, wo es hingehört: in die App-Connect-Einstellungen, mit den eigenen Zeilen des Radios

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Nicht im Auto getestet.**

- **Wo:** Menü → App-Connect → Einstellungen (die Seite, auf der das Radio das Telefon und seine eigenen Schalter zeigt). Dort steht eine Zeile mehr: **„CarPlay Einstellungen“**.
- **Wie es aussieht:** Jede Zeile unserer Seiten ist eine Kopie einer Zeile genau dieser Seite. Rahmen, Schrift, Pfeil, Haken, Grau bei gesperrten Zeilen, Blättern und der Drehknopf sind die des Radios; dieses Projekt malt nichts selbst. Der Titel der Seite zeigt den Namen unserer Seite, der Zurück-Pfeil der Seite geht eine Seite zurück.
- **Eine Wahl wirkt sofort.** „Speichern“ und „Verwerfen“ gibt es hier nicht. Ein Schalter wechselt mit einem Druck; eine Auswahl öffnet ihre Werte, der aktuelle hat den Haken, ein Druck nimmt ihn und kehrt zurück. Wo das Radio CarPlay für eine Änderung neu verbinden muss, tut es das gleich.
- **„Einstellungen zurücksetzen“ fragt erst nach:** Es öffnet eine Seite mit „Einstellungen zurücksetzen“ und „Zurück“; ein einzelner Druck ändert nichts.
- **Seiten:** dieselben wie in 0.5.2.14 – Hauptseite mit den Überschriften „Karte im Kombi“, „Pfeile und Texte“, „Tasten am Lenkrad“, „Weiteres“; dazu „Erweitert“ und „System“ mit „Information“.
- **Vorsichtig gebaut:** Solange die Seite offen ist, leihen wir nur der versteckten Zeile „Verbindungsart“ des Radios unsere Texte. Beim Verlassen wird jede einzelne Änderung zurückgestellt. Ist die Seite nicht genau wie erwartet – fehlt die Zeile oder nutzt das Radio sie selbst –, wird nichts angefasst.
- **Die Kachel „CarPlay AID“ im Hauptmenü bleibt vorerst** und öffnet die älteren Seiten. Sie geht, sobald ein Auto den neuen Platz bestätigt hat.
- **Dank** an xPaiiN (mst2-carplay-vc, MIT): Die Idee, genau diese Zeile der Einstellungsseite zu nutzen, stammt von dort. Der Code hier ist für dieses Projekt geschrieben.
- **Am Rechner geprüft:** gegen einen Nachbau der Seite (71 Prüfungen: Öffnen, Schalten, Auswählen, Zurücksetzen, Zurück, Verlassen, alles zurückgestellt); fünf absichtlich eingebaute Fehler werden je erkannt. Die Seite hat die nötigen Teile in allen fünf Skins der Software 0879 und der Software 0883 (Namen aus den Original-Paketen gelesen). **Nicht geprüft:** ein echtes Radio, wie die Zeilen aussehen.
- **Was ein Tester uns sagen kann:** ein Foto der App-Connect-Einstellungen mit der neuen Zeile und der Seite dahinter.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.14 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Menü heißt „CarPlay Einstellungen“ und ist aufgeräumt

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Keine Einstellung ändert ihre Bedeutung oder ihren Wert; nur die Plätze der Zeilen ändern sich.**

- **Name:** Die Seite heißt „CarPlay Einstellungen“, in allen 27 Sprachen des Menüs. Die Kachel im Hauptmenü heißt weiter „CarPlay AID“, bis der Einstieg in die App-Connect-Einstellungen umzieht.
- **Eine Hauptseite** mit allem, was man oft braucht, unter Überschriften:
  - *Karte im Kombi:* Karte an/aus, Ansicht der Karte, Farben der Karte, Ankunftszeit, Lage der Anweisung.
  - *Pfeile und Texte:* Pfeile des Radios, Text zum Pfeil, Abbiegepfeil, Pfeil geradeaus.
  - *Tasten am Lenkrad:* Ansicht wechseln mit OK, Karten-Zoom.
  - *Weiteres:* die Seiten „Erweitert“ und „System“.
- **Seite „Erweitert“:** Anzeigebereich (Kartenausschnitt, oberer und unterer Rand, Lage der Anzeigen), Bild und Tempo (Bild direkt, Bilder je Sekunde, Skalierung ab iOS 26), lange Texte.
- **Seite „System“:** Einstellungen zurücksetzen, Information.
- Die vier früheren Seiten (Karte, Pfeile, Tasten, Bild) gibt es nicht mehr; jede ihrer Zeilen ist weiter da.
- **Kommt noch, als eigene Schritte:** Zeilen, die aussehen wie die eigenen Einstellungsseiten des Radios und sofort wirken, ohne „Speichern“, und der Einstieg in den App-Connect-Einstellungen.
- **Nicht im Auto getestet.** Am Rechner geprüft: Jede Einstellung hat genau eine Zeile, jede Seite ist erreichbar, der Name in den Sprachen.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.13 – Arbeitsstand, Teil von 0.5.2 Public Beta – zwei Zeilen für die Pfeile des Radios: ab wann der Abbiegepfeil kommt, und der Pfeil geradeaus

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Ohne eigene Wahl ändert sich nichts.**

- **Wie es war und als Standard bleibt:** Weit vor dem Manöver zeigt das Kombi das Zeichen „der Straße folgen" mit der Entfernung; der Abbiegepfeil erscheint 200 m davor (Ort), 400 m (zäher Verkehr) oder 500 m (schnelle Straßen, Autobahn-Ausfahrten).
- **Neue Zeile „Abbiegepfeil"** (Pfeile und Texte):
  - *Standard:* wie oben.
  - *Früher:* jede Weite doppelt so weit (400 m, 800 m, 1000 m).
  - *Immer:* stets das nächste Manöver, egal wie weit, auch 120 km davor.
- **Neue Zeile „Pfeil geradeaus"** – was gezeigt wird, solange das Manöver noch weit weg ist:
  - *Immer:* das Zeichen „der Straße folgen" (wie bisher).
  - *Ab 5 km / 3 km / 1 km:* bis dahin nichts, dann das Zeichen.
  - *Nie:* nichts, bis der Abbiegepfeil kommt.
  - „Nichts" heißt: kein Zeichen und keine Entfernung zum Manöver. Straße, Restzeit und Entfernung zum Ziel bleiben.
- Ein „geradeaus" oder „der Straße folgen", das das Telefon selbst als Manöver schickt, wird immer gezeigt.
- **In keinem Auto getestet.** Insbesondere hat niemand gesehen, wie das Kombi mit dem leeren Zeichen aussieht. Am Rechner geprüft: die Weiten, die leere Zeile, die Dateien des Menüs.
- Texte in allen 27 Sprachen des Menüs.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.12 – Arbeitsstand, Teil von 0.5.2 Public Beta – Musik im Kombi ist immer an, ihre drei Schalter sind weg

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta.

- **Die Seite „Musik" ist weg** mit ihren drei Schaltern (Titel und Interpret, Titelbild, CarPlay im Bild MEDIA). Alle drei sind jetzt immer an, wie sie es ab Installation schon waren.
- **Ein Schalter, den jemand ausgeschaltet hatte, ist wieder an:** Beim nächsten Start des Radios verschwindet seine Zeile aus den gespeicherten Einstellungen und seine kleine Datei im Speicher wird gelöscht. Alle anderen Einstellungen bleiben, wie sie sind.
- **Was ein Auto gezeigt hat:** Titel, Interpret und Titelbild im Kombi (mit Spotify, 12,3-Zoll-Kombi). **In keinem Auto gesehen:** der Titel des iPhones im Bild MEDIA des Radios.
- **In diesem Stand in keinem Auto getestet.** Am Rechner geprüft: keine Zeilen, keine Seite, „aus" gespeicherte Schalter sind nach einem Start weg und die anderen gespeicherten Werte werden zurückgelegt.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.11 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Menü spricht immer die Sprache des Radios

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta.

- **Die Zeile „Sprache" ist weg.** Das Menü nimmt die Sprache, die im Radio eingestellt ist, wie jedes Menü des Radios. Wo wir für eine Sprache keine Texte haben, ist es Englisch.
- **Eine in einer früheren Version gewählte Sprache wird entfernt:** Beim nächsten Start des Radios verschwindet ihre Zeile aus den gespeicherten Einstellungen und ihre kleine Datei im Speicher wird gelöscht. Alle anderen Einstellungen bleiben, wie sie sind.
- **In keinem Auto getestet.** Am Rechner geprüft: keine Zeile, eine gespeicherte Wahl ist nach einem Start weg und die anderen gespeicherten Werte werden zurückgelegt, die Sprache folgt dem Radio.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.10 – Arbeitsstand, Teil von 0.5.2 Public Beta – Kartenansicht „Automatisch": keine Abbiegekarte des Telefons, solange das Radio seine Pfeile zeigt

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Ein Versuch, der in Autos geprüft werden muss; der Standard bleibt „Mit Anweisung".**

- **Der Gedanke:** Wenn die Pfeile des Radios laufen, zeigt das Kombi Pfeil, Entfernung und Straße schon selbst. Die Abbiegekarte des Telefons sagt dann dasselbe ein zweites Mal, mitten in der Karte.
- **Neue Wahl unter „Karte im Kombi → Ansicht der Karte": Automatisch.**
  - Abbiegedaten kommen an und das Radio zeigt seine Pfeile: Das Telefon wird um die Karte allein gebeten.
  - Keine Abbiegedaten (eine Karten-App, die keine schickt, zum Beispiel Waze; Pfeile ausgeschaltet; keine Route): Das Telefon wird um die Karte mit seinen Abbiegekarten gebeten.
  - Zur Karte allein sofort; zurück zu den Abbiegekarten erst nach zehn Sekunden ohne Pfeile, damit eine neue Route oder ein stiller Abschnitt das Bild nicht hin- und herschaltet.
- **Wie es gemacht ist:** mit den zwei Formen des Kombi-Bilds, die das Telefon kennt („Karte mit Anweisungen" und „nur Karte"), derselbe Weg, den die OK-Taste am Lenkrad nutzt. Der sichere Bereich wird dafür nicht künstlich zu schmal gemacht.
- **Was noch nicht bekannt ist:** ob das Telefon sofort neu zeichnet, wenn ihm während der Fahrt die andere Form gesagt wird. In Protokollen aus einem Auto hat das Telefon jede solche Nachricht angenommen; ein Tester berichtet, dass Google Maps eine Änderung erst nach Ab- und Anstecken zeigte. **Bitte testen:** Automatisch wählen, in Apple Karten eine Route starten und sagen, ob die Abbiegekarte ohne Abstecken verschwindet; mit der Debug-Datei steht im Protokoll „automatic view: …".
- **Ankunftszeit:** bleibt ein eigener Schalter. Wer gar nichts im Bild will, schaltet sie aus.
- **In keinem Auto getestet.** Am Rechner geprüft: die Regel (sofort zur Karte, zehn Sekunden zurück), mit einer anderen Wahl wird nichts geschrieben, der Empfängerteil nimmt die Ansicht aus der Wahl und bei Automatisch aus der Datei des HMI-Teils.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.9 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Tempolimit-Schild des Telefons wird nicht mehr angeboten

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta.

- **Die Menüzeile „Tempolimit-Schild" ist weg**, und das Telefon wird immer um „kein Schild" gebeten. Radio und Auto zeigen das Tempolimit selbst; das Schild des Telefons saß den anderen Anzeigen im Weg und brauchte einen eigenen Rand (siehe 0.5.2.8).
- **Wer es eingeschaltet hatte:** Nach dem Update ist das Schild aus. Die gespeicherte Wahl einer früheren Version wird nicht mehr gelesen; von Hand ist nichts zu ändern.
- **Was bleibt:** Ankunftszeit, Lage der Anweisung, oberer und unterer Rand, Lage der Anzeigen.
- **In keinem Auto getestet.** Am Rechner geprüft: Die Zeile ist nicht im Menü, ein gespeichertes „an" schaltet nichts ein, und der Empfängerteil bittet das Telefon um `showSpeedLimit=no`, auch mit einem alten Schalter, der „an" sagt.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.8 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Tempolimit-Schild schiebt die Anzeigen nicht mehr nach unten (12,3 Zoll)

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta.

- **Was falsch war:** Am 12,3-Zoll-Kombi hielt „Oberer Rand der Karte: Automatisch" 60 Bildzeilen frei, aber **108, sobald das Tempolimit-Schild eingeschaltet war** (Regel seit beta.48, damit das Schild nicht unter der zweiten Kopfzeile liegt, die das Kombi bei Zielführung zeigt). Fotos aus Autos zeigen den Preis: Die Abbiegekarte sitzt weit unten in der Karte.
- **Jetzt:** Der Schalter des Schilds verschiebt keinen Rand mehr. „Automatisch" sind am 12,3-Zoll-Kombi 60 Zeilen, mit oder ohne Schild. Das 10,25-Zoll-Kombi war von der Regel nie betroffen und bleibt, wie es ist.
- **Was das mit eingeschaltetem Schild heißen kann:** Bei Zielführung kann das Schild wieder teilweise unter der zweiten Kopfzeile des Kombis liegen. Wer das sieht, wählt unter „Oberer Rand der Karte" eine Zeile (100 oder 120 ist etwa dort, wo die alte Regel es hinlegte). Bitte ein Foto schicken, was am besten aussieht.
- **Eine im Menü gewählte Zeile bleibt wie gewählt**; nur „Automatisch" mit eingeschaltetem Schild ändert sich (aus 108 wird 60).
- **In keinem Auto getestet.** Am Rechner geprüft, auch im Empfängerteil selbst mit eingeschaltetem Schild: Der sichere Bereich bleibt 127/60/546/318.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.7 – Arbeitsstand, Teil von 0.5.2 Public Beta – erster Schritt für den Umzug des Menüs in die App-Connect-Einstellungen

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Für den Fahrer ändert sich in diesem Schritt nichts.**

- **Das Ziel:** Der Eintrag unseres Menüs soll dort sitzen, wo man CarPlay-Einstellungen erwartet, in den App-Connect-Einstellungen des Radios, und aussehen wie die Menüs des Radios. Heute sitzt er im Hauptmenü.
- **Was dafür fehlt:** wie dieser Bildschirm heißt, während er gezeigt wird, und ob er wie das Hauptmenü aus einer Liste mit Zeilen-Vorlagen gebaut ist. Die Firmware allein sagt das nicht sicher, und einen Eintrag auf Verdacht an die falsche Stelle eines Werks-Bildschirms zu hängen, ist ein Risiko, das wir nicht eingehen.
- **Dieser Schritt, nur mit der Debug-Datei `mst2-eu-debug` auf der Karte:** Jeder geöffnete Bildschirm des Radios wird je Start einmal ins Protokoll des Menüs geschrieben: sein Kurzname und je Liste die Entwurfsnamen und Arten ihrer Zeilen (höchstens 40 Bildschirme, 6 Listen, je 8 Zeilen). Das sind Namen, die der Hersteller den Teilen gegeben hat. **Kein Text eines Bildschirms wird gelesen**, also gelangt nichts in die Aufzeichnung, was der Fahrer sieht oder eingegeben hat; ungewöhnliche Zeichen und lange Namen werden abgeschnitten. Am Radio wird nichts geändert. Ohne die Debug-Datei tut dieser Teil nichts.
- **Was Tester tun können:** mit der Debug-Datei auf der Karte einmal die App-Connect-Einstellungen öffnen (dort, wo CarPlay, Android Auto und MirrorLink gewählt werden), dann wie gewohnt die Protokolle sichern.
- **In keinem Auto getestet.** Am Rechner mit Stellvertretern der Radio-Teile geprüft: ohne Debug-Datei nichts, jeder Bildschirm einmal, auch nachdem die Sprachbedienung benutzt wurde, Namen abgeschnitten, die Aufzeichnung endet nach 40 Bildschirmen.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.6 – Arbeitsstand, Teil von 0.5.2 Public Beta – Menüzeile „Einstellungen zurücksetzen"

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta.

- **Neue Zeile „Einstellungen zurücksetzen"** auf der ersten Seite des Menüs. Sie setzt jede Zeile auf den Wert zurück, mit dem dieses Paket beginnt (Karte mit Anweisung, Farben nach dem Auto, 12 Bilder je Sekunde, Ränder automatisch, Skalierung 100 und so weiter). **Geschrieben wird erst mit Speichern**; Verwerfen nimmt es zurück. Die Sprache des Menüs bleibt wie gewählt. In allen 27 Menüsprachen.
- **Warum:** Mit immer mehr Zeilen ist das der schnelle Weg zurück, wenn eine Kombination das Bild schlechter gemacht hat, und ein klarer Ausgangspunkt für einen Bericht.
- **In keinem Auto getestet.** Am Rechner geprüft: jede Zeile geht auf ihren Anfangswert, vor dem Speichern wird nichts geschrieben, nach dem Speichern stehen die Anfangswerte in den Dateien, die Sprache bleibt.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.5 – Arbeitsstand, Teil von 0.5.2 Public Beta – das Menü sagt, welche Karten-Apps zoomen

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. Geändert ist nur ein Text des Menüs.

- **Der Hinweis unter „Karten-Zoom am Lenkrad" sagt jetzt: geht mit Apple Karten und Google Maps, nicht mit Waze.** Die Protokolle eines Testers ([Issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)) zeigen, dass der ganze Weg arbeitet: vier Schritte der Tasten, vier Befehle gesendet, vier vom Telefon angenommen. Was das Telefon mit dem Befehl macht, entscheidet die Karten-App: Apple Karten und Google Maps zoomen, Waze reagiert nicht. Über einen Funk-Adapter kommt der Befehl nicht beim Telefon an. In allen 27 Menüsprachen.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.4 – Arbeitsstand, Teil von 0.5.2 Public Beta – Menüzeile „Lage der Anzeigen": links, Mitte oder rechts

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. Die Zahlen dahinter folgen der Rand-Tabelle von [tetesh/mst2-delphi-mod](https://github.com/tetesh/mst2-delphi-mod/blob/main/docs/en/PROJECT-projection-settings.md#map-insets): danke.

- **Neue Menüzeile „Lage der Anzeigen"** auf der Seite der Karte: **Automatisch** (wie bisher, nichts ändert sich), **Links**, **Mitte**, **Rechts**. Sie sagt dem iPhone, in welchen Teil des Bildes es Abbiegekarte, Ankunftszeit und Tempolimit-Schild setzen soll: die linke Hälfte, die Mitte oder die rechte Hälfte des Streifens zwischen den Rundinstrumenten. Das Bild, seine Größe und die mit „Oberer Rand" und „Unterer Rand" gewählten Zeilen bleiben. Speichern verbindet CarPlay neu. In allen 27 Menüsprachen.
- **Die Zahlen:** Am 12,3-Zoll-Kombi ist der Streifen Spalte 127 bis 673 (links 127–400, Mitte 263–536, rechts 400–673); am 10,25-Zoll-Kombi Spalte 154 bis 858 (links 154–506, Mitte 330–682, rechts 506–858).
- **Was es nicht kann:** Am Ende entscheidet die Navi-App, wo sie zeichnet und wo sie das Fahrzeug hinsetzt. Apple Karten, Google Maps und Waze können verschieden reagieren.
- **In keinem Auto getestet.** Die Hälften sind gerechnet, nicht an einem Kombi gemessen; bitte ein Foto mit eurer Einstellung schicken. Am Rechner geprüft: die Regel für beide Kombis (10 Prüfungen), die Menüzeile (geschrieben, zurückgelesen, andere Werte abgelehnt).
- Mit gewählter Lage wird der zweite, breitere Bereich des Tests für die Kombi-Ansicht (`mst2-eu-viewtest`) nicht angeboten.
- **In den Protokollen** (nur mit der Debug-Datei): `display_side` (0 = automatisch, 108 = links, 112 = Mitte, 114 = rechts).
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle; die Einstellung beginnt bei Automatisch. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.3 – Arbeitsstand, Teil von 0.5.2 Public Beta – Anzeige-Skalierung des Radio-Bildschirms (ab iOS 26)

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. **Die Idee und die Zahlen stammen von [xPaiiN/mst2-carplay-vc](https://github.com/xPaiiN/mst2-carplay-vc) (MIT), Wiki-Seite [Main Display](https://github.com/xPaiiN/mst2-carplay-vc/wiki/Main-Display#display-scaling), wo es in Autos auf MST2-Geräten läuft. Herzlichen Dank, xPaiiN.** Code wurde nicht übernommen; unser Paket enthält keine Datei des Radios, deshalb werden dieselben zwei Zahlen an anderer Stelle geändert.

- **Neue Menüzeile „Radio-Bildschirm: Skalierung (%, iOS 26+)"** auf der Seite „Bild und Tempo": 100 (wie ab Werk, nichts wird angefasst), 110, 115, 120 oder 125. Das Radio nennt dem iPhone eine größere Bildschirmgröße **in Millimetern**; die Pixel bleiben 800 × 480, also ändern sich Video, Touch-Positionen und die Last des Radios nicht. iOS 26 und neuer zeichnen dann kleiner, und es passt mehr auf den Bildschirm des Radios (mehr Symbole je Seite, mehr Karte). **iOS 18 und älter ignorieren den Wert.** Es gilt ab der nächsten Verbindung; Speichern verbindet CarPlay neu. In allen 27 Menüsprachen.
- **Wie:** Unser CarPlay-Teil schreibt die Beschreibung der Anzeigen für das Telefon ohnehin um (für das Kombi-Bild). Bei einer anderen Wahl als 100 ersetzt er jetzt auch die Größe in Millimetern der ersten Anzeige, des Radio-Bildschirms: `(mm × Prozent + 50) / 100`. Eine unplausible Größe bleibt unberührt, und jeder andere Wert als die vier Stufen zählt als 100. Es wirkt auch bei abgeschaltetem Kombi-Bild.
- **In den Protokollen** (nur mit der Debug-Datei): `mainscale_percent`, `mainscale_answers`, `mainscale_not_possible` und die genannten Millimeter.
- **Mit unserem Paket in keinem Auto getestet.** Am Rechner geprüft: die Regel (Host-Test, 10 Prüfungen), die Änderung im echten CarPlay-Teil mit einem Stellvertreter für das Telefon (6 Prüfungen: nur eine Kopie der ersten Anzeige ändert sich, die Daten des Radios und die anderen Anzeigen bleiben), die Menüzeile (alle Stufen geschrieben, zurückgelesen, über einen Neustart behalten, andere Werte abgelehnt), die Texte aller Sprachen. Was iOS 26 bei jeder Stufe zeigt, steht mit Fotos im genannten Wiki.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle; die Einstellung beginnt bei 100. Karte 2 entfernt wie immer jede Version ab 0.5.0.

## 0.5.2.2 – Arbeitsstand, Teil von 0.5.2 Public Beta – Karte 1: eigenes Bild beim reinen Protokoll-Start

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. Ein Wunsch aus dem Bericht eines Testers ([Issue 14](https://github.com/Matze89x/mst2d-carplay-aid/issues/14)). Die Programme im Radio sind die von 0.5.1; neu sind nur das Skript von Karte 1 und ein Bild auf der Karte.

- **Neu: ein eigenes Bild beim reinen Protokoll-Start.** Blieb Karte 1 stecken, zeigte jeder Start etwa zehn Sekunden lang das grüne Bild des Radios; das sah nach einer weiteren Installation aus. Jetzt sagt ein eigenes Bild **„LOGS ONLY – Nothing was installed or changed"** und nimmt sich nach wenigen Sekunden selbst wieder weg. Fehlt etwas dafür, bleibt alles wie bisher. **Dieses Bild wurde noch auf keinem Radio gesehen.**
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand seither an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.
- **Noch nicht geprüft:** Die Prüfung dafür (das Bild wird gezeigt und wieder entfernt, das Radio bleibt durch einen solchen Start unverändert) steht in der Kartenprobe, aber die Probe mit frisch gebauten Kartenordnern ist auf diesem Stand noch nicht gelaufen; sie läuft vor dem nächsten Release.

## 0.5.2.1 – Arbeitsstand, Teil von 0.5.2 Public Beta – Karte 1: das Systemprotokoll liegt nicht mehr vielfach auf der Karte

Arbeitsstand; er war nie ein eigener Download und ist Teil von 0.5.2 Public Beta. Gefunden von einem Tester ([Issue 14](https://github.com/Matze89x/mst2d-carplay-aid/issues/14)). **Die Programme im Radio sind die von 0.5.1** (die nativen Teile Byte für Byte, das HMI-Paket mit gleichem Inhalt, neu gebaut); geändert ist nur das Skript von Karte 1.

- **Behoben: `sloginfo_aktuell.txt` lag vielfach auf der Karte.** Der Protokollschreiber von Karte 1 schrieb das Systemprotokoll in eine Hilfsdatei und benannte sie in `sloginfo_aktuell.txt` um, einmal je Runde. Auf dem FAT-Dateisystem des Radios blieb dabei jedes Mal der alte Eintrag stehen; ein Lauf mit 205 Runden hinterließ 205 Einträge gleichen Namens (innerhalb eines Laufs alle gleich). Für das Radio harmlos, aber es kostete Platz auf der Karte und machte das Kopieren des Ordners umständlich. Die Datei wird jetzt direkt geschrieben, wie die anderen Dateien des Protokollschreibers, die das nie hatten. Karten, die 0.5.0 oder 0.5.1 beschrieben hat, behalten ihre alten Doppelten; man kann sie löschen oder beim Kopieren überspringen.
- **Update:** Karte 1 dieses Stands aktualisiert 0.5.0, 0.5.1 und jeden Arbeitsstand von 0.5.1 an Ort und Stelle. Karte 2 entfernt wie immer jede Version ab 0.5.0.
- **Noch nicht geprüft:** Die Prüfung dafür (jeder Lauf enthält genau eine `sloginfo_aktuell.txt` und keine Hilfsdatei) steht in der Kartenprobe, aber die Probe mit frisch gebauten Kartenordnern ist auf diesem Stand noch nicht gelaufen; sie läuft vor dem nächsten Release. Ob die Doppelten auf einem Radio weg sind, braucht einen Bericht aus einem Auto.

## 0.5.1 Public Beta – 2027-01-01 – Korrekturen aus den Berichten und Protokollen der Tester

**Danke.** Allein an diesem Tag haben mehr als 20 Tester mitgeholfen, hier in den Issues und in der Telegram-Gruppe: mit Fahrten, Fotos, Einstellungen und Protokollordnern. Jeder Punkt unten stammt aus so einem Bericht oder wurde in so einem Protokoll gefunden. Es freut uns sehr, dass es in euren Autos funktioniert.

**So kommt man daran**

- **Neuinstallation:** wie bisher mit Karte 1 (Radio frei von jeder früheren Version bis beta.51 und von anderen Paketen).
- **Update von 0.5.0 Public Beta:** Karte 1 von 0.5.1 aktualisiert an Ort und Stelle. Es wird nichts deinstalliert, die Menü-Einstellungen bleiben, die Sicherung der Originaldateien im Radio wird nicht angefasst. Die vier Systemdateien sind dieselben wie in 0.5.0 und bleiben unberührt; ersetzt werden nur unsere eigenen Dateien, jede per SHA-256 geprüft.
- **Deinstallation:** Karte 2, wie bisher. Es bleibt nichts zurück. **Karte 2 von 0.5.1 passt auch zu einem Radio mit 0.5.0** (und Karte 2 von 0.5.0 zu einem Radio mit 0.5.1). Das ist ab jetzt eine feste Regel: Jede Karte 2 ab 0.5.0 entfernt jede Version ab 0.5.0.
- Aus `main` gebaute Arbeitsstände (0.5.1.1 bis 0.5.1.13) werden genauso aktualisiert.

**Was für alle besser ist**

- **Kartenfarben „Automatisch" folgen dem Auto auch während der Fahrt.** Bisher behielt die Karte den Tag-/Nacht-Wert vom Moment des Verbindens (gefunden im Protokoll eines Testers: Das Auto wechselte ins Tag-Design, die Karte blieb dunkel). Keine Uhr, kein Ort.
- **12,3-Zoll-Kombi: Ränder der Hinweise des iPhones korrigiert.** Die Hinweise (Abbiegehinweis, Ankunftszeit, Schild) stehen jetzt zwischen Zeile 60 und Zeile 378, es liegt nichts mehr unter der Kopfzeile und unten wird nichts abgeschnitten. Neue Menüzeile **„Unterer Rand der Karte"** neben „Oberer Rand der Karte".
- **12 Bilder pro Sekunde sind der Standard an beiden Kombis** (der Werks-Encoder gibt etwa 12 weiter; mehr machte nur Lücken). Das Menü bietet weiter andere Raten an.
- **Das Kombi-Bild wird je Verbindung ein zweites Mal angefragt.** Hilft, wenn die Karte nach dem ersten Verbinden schwarz blieb.
- **Eine dritte Größe des Kartenausschnitts** („Mehr Karte +", auch mittig). Bildgröße und Bildrate sind unverändert.
- **Lenkradtasten:** Die Menüseite sagt klar, was der Zoom tut, in allen 27 Sprachen.
- **Menü:** Der Farbtest ist entfernt (er war ein Werkzeug zur Fehlersuche).
- **Aus dem Menü gesicherte Protokolle nennen die installierte Version** (`mst2-eu-version.txt`).
- **Bau:** Der Standard-Startweg ist der mit Pfeilen; der Bau fällt nicht mehr auf den alten Weg zurück.

**Nur mit der Debug-Datei `mst2-eu-debug` auf der Karte (für Tester)**

- Die Aufzeichnung ist viermal so lang, nennt den Grund für fehlende Prozessorwerte und sagt, wie hell das erste Bild einer Verbindung ist.
- **12,3-Zoll-Kombi, erster Schritt:** Die Hinweise des iPhones folgen der Ansicht des Kombis (große Rundinstrumente = schmale Karte, kleine = breite Karte), ohne Menü und ohne die Bildgröße zu ändern. **Im ausgelieferten Paket ist das aus**, weil die Debug-Datei auf Karte 1 beiliegt: Es braucht die Debug-Datei und eine zweite, leere Datei `mst2-eu-viewtest` im Hauptordner von Karte 1. So bleibt es, bis ein Auto gezeigt hat, dass der Wert ankommt und die Zahlen passen.

**Geprüft, und was nicht**

- Am Rechner mit den echten Paketen für beide Softwarestände geprobt: Neuinstallation, Update vom veröffentlichten 0.5.0, dieselbe Version noch einmal, jede Ablehnung, Deinstallation nach einem Update, Karte 2 von 0.5.1 auf einem Radio mit 0.5.0 und Karte 2 von 0.5.0 auf einem Radio mit 0.5.1 (Radio danach Bit für Bit wie vorher).
- Die Grundlage (0.5.0) ist in Autos bestätigt. Zur Veröffentlichung war 0.5.1 selbst noch auf keinem Radio gelaufen; **seit 2027-01-02 ist das Update von 0.5.0 in einem Auto bestätigt** ([Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8293602258)). Bei Rot wird nichts geändert; bitte den Ordner der Karte schicken. **Eine Fahrt mit 0.5.1 ist aus einem Auto berichtet (2027-01-02, 12,3-Zoll-Kombi, [Bericht](https://github.com/Matze89x/mst2d-carplay-aid/issues/14#issuecomment-8305643373)):** Die Kartenfarben folgen dem Licht des Autos in Apple Karten, Google Maps und Waze, auch während der Fahrt mit Automatiklicht; der Lenkrad-Zoom geht in Apple Karten und Google Maps (nicht in Waze); OK halten wechselt die Kartenansicht; kein Ruckeln, und die Protokolle zeigen kein verlorenes Bild.
- Weiter offen: „Immer hell" / „Immer dunkel" änderte in einem Auto nichts (noch kein Protokoll); Funk-Adapter zwischen Telefon und Radio; zu `P0883D` und zum 10,25-Zoll-Kombi gibt es keinen Bericht mit unserem eigenen Paket; „Bild direkt" funktioniert am 12,3-Zoll-Kombi nicht.
- Die einzelnen Schritte sind die Einträge 0.5.1.1 bis 0.5.1.13 darunter.

## 0.5.1.13 – Arbeitsstand, Teil von 0.5.1 Public Beta – Kartenfarben „Automatisch" folgen dem Auto auch während der Fahrt

Gefunden beim erneuten Lesen aller Protokolle aus Autos ([Issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11) und andere):

- **Der Fehler:** Mit „Kartenfarben: Automatisch" nahm die Karte den Tag-/Nacht-Wert, den das Radio beim Verbinden nannte, und behielt ihn. Eine spätere Änderung kam bei unserem Teil nur an, wenn das iPhone das Radio erneut fragte; der eigene Änderungs-Aufruf des Radios steht in einem einzigen aller vorliegenden Protokolle. In einer Fahrt von 45 Minuten wechselte das Auto vom Nacht- ins Tag-Design, und die Karte im Kombi blieb dunkel.
- **Die Korrektur:** „Automatisch" nimmt jetzt das Tag-/Nacht-Design des Autos, direkt aus dem Tag-/Nacht-Dienst des Radios gelesen (alle 5 Sekunden), sobald dieser Wert bekannt ist. Bis dahin, und falls er nie bekannt wird, zählt wie bisher der Wert des Radios. Keine Uhr, kein Ort.
- **In den drei Protokollen, die beide Werte enthalten, stimmen sie** beim Verbinden überein (Nacht-Design = Nacht, Tag-Design = Tag).
- **Das Menü:** „Auto direkt (DSI)" tut jetzt dasselbe wie „Automatisch". Die Zeile bleibt vorerst, wie sie ist. „Immer hell" und „Immer dunkel" sind unverändert.
- **Nicht geändert und damit nicht erklärt:** Kartenprogramme, die ihre Farben selbst wählen. Fotos aus einem Auto zeigen Apple Maps hell und Google Maps dunkel in derselben Stunde.
- **Der Hauptbildschirm wird** von alledem **nicht berührt.**
- **Aus dem Menü gesicherte Protokolle nennen jetzt die installierte Version:** eine kleine Datei `mst2-eu-version.txt` (Softwarestand und Paketversion, sonst nichts) kommt in jeden Ordner `logs-from-menu/run-N`. Bisher stand sie nur in den Ordnern des Karten-Loggers; ein Bericht aus dem Menü nannte sie nicht.
- Auf keinem Radio gelaufen.

## 0.5.1.12 – Arbeitsstand, Teil von 0.5.1 Public Beta – die Hinweise folgen der Ansicht des 12,3-Zoll-Kombis (erster Schritt: nur mit Debug-Datei)

Das 12,3-Zoll-Kombi hat zwei Ansichten, die man mit der OK-Taste am Lenkrad wechselt: große Rundinstrumente mit schmaler Karte und kleine Rundinstrumente mit breiter Karte. Bisher blieben die Hinweise des iPhones (Abbiegehinweis, Ankunftszeit, Tempolimit-Schild) immer in der schmalen Mitte.

- **Neu:** Beim Verbinden bekommt das iPhone zwei Flächen für seine Hinweise genannt: die schmale wie bisher (Bildspalten 127 bis 673) und eine breite (Spalten 64 bis 736). Oberer und unterer Rand sind in beiden gleich. Zeigt das Kombi die breite Ansicht, wird das iPhone gebeten, die breite Fläche zu nehmen; in der anderen Ansicht wieder die schmale. Das iPhone ordnet seine Hinweise dann selbst an. Keine neue Verbindung, keine Menüzeile.
- **Das Bild ändert sich nicht:** gleiche Größe (800 x 480), gleiche Bildrate, gleicher Weg zum Kombi. Nur der Platz für die Hinweise ist ein anderer.
- **Woher die Ansicht bekannt ist:** aus dem Wert, der seit 0.5.1.11 aufgezeichnet wird (Werksnamen: 1 normal, 2 groß). „Groß" wird als die breite Ansicht genommen. Liefert das Auto keinen Wert, wird nichts gesendet und alles bleibt wie bisher.
- **Bewusst als erster Schritt:** Das alles ist nur mit der Debug-Datei `mst2-eu-debug` auf der Karte aktiv. Ohne sie bekommt das iPhone genau das genannt, was es bisher genannt bekam. Für alle freigeschaltet wird es, sobald ein Auto gezeigt hat, dass der Wert ankommt, dass „groß" die breite Ansicht ist und dass die breiten Zahlen passen.
- **Nicht für:** das 10,25-Zoll-Kombi (dort nutzen die Hinweise schon die ganze Breite), die Menü-Wahl mit den Hinweisen in der Mitte und eigene Zahlen in `mst2-eu-display.conf`.
- **Im Protokoll:** `updateViewArea sent …` und `updateViewArea answered, status` in den Ereignissen, Zähler `view_area_*` in der Zustandsdatei, die Ansicht selbst in `mst2-eu-clusterview.log`.
- **Noch nicht bekannt:** ob ein Auto den Wert liefert; ob die CarPlay-Software dieses Radios den Befehl so weitergibt, wie ein anderes MST2-Projekt es aus einem Auto berichtet; die breiten Zahlen sind aus einem Video der Werkskarte geschätzt, nicht gemessen.
- **Bitte an Tester (12,3 Zoll, mit Debug-Datei und der Datei `mst2-eu-viewtest`):** bei laufender Route die Ansicht ein paar Mal mit der OK-Taste wechseln, von jeder Ansicht ein Foto, dazu den Protokoll-Ordner.
- Auf keinem Radio gelaufen.

## 0.5.1.11 – Arbeitsstand, Teil von 0.5.1 Public Beta – Aufzeichnung der Kombi-Ansicht (nur mit Debug-Datei)

Das Kombiinstrument hat zwei Ansichten: große Rundinstrumente mit schmaler Karte dazwischen und kleine Rundinstrumente mit breiter Karte. Oberer und unterer Rand sind in beiden gleich (0.5.1.10); seitlich hat die breite Ansicht Platz, den die Hinweise des iPhones noch nicht nutzen.

- **Neu, nur mit der Debug-Datei `mst2-eu-debug`:** Das Radio fragt seinen eigenen Kombi-Dienst einmal nach der Ansicht des Kombis (Werkswert „display view configuration"; die Werksnamen sind 0 unbekannt, 1 normal, 2 groß) und schreibt jede Änderung nach `mst2-eu-clusterview.log` (auf der Karte: `hook_mst2-eu-clusterview.log`). In der Datei stehen nur Zahlen.
- **Sonst ändert sich in 0.5.1.11 nichts.** Der Wert wird weder für das Bild noch für das benutzt, was dem iPhone gemeldet wird (ab 0.5.1.12 schon, siehe oben). Ohne Debug-Datei wird nichts gefragt und der Teil nicht einmal geladen.
- **Warum erst eine Aufzeichnung:** Die Werks-Software dieses Radios fragt diesen Wert nie ab. Deshalb weiß noch niemand, ob ein Auto ihn liefert und welche Zahl zu welcher Ansicht gehört. Kein anderes uns bekanntes Projekt benutzt ihn.
- **Bitte an Tester (mit Debug-Datei und, ab 0.5.1, der Datei `mst2-eu-viewtest`):** während einer Fahrt das Kombi mit der OK-Taste am Lenkrad ein paar Mal zwischen den beiden Ansichten umschalten und den Protokoll-Ordner schicken.
- **Danach geplant, nicht gebaut:** dem iPhone in der breiten Ansicht die breitere Fläche melden, ohne neue Verbindung.
- Auf keinem Radio gelaufen.

## 0.5.1.10 – Arbeitsstand, Teil von 0.5.1 Public Beta – Ränder der Hinweise am 12,3-Zoll-Kombi, neue Menüzeile „Unterer Rand der Karte"

Aus den ersten Fotos von 0.5.0 aus einem Auto ([Issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)), 12,3-Zoll-Kombi, Ansicht mit den zwei großen Rundinstrumenten:

- **Oberer Rand:** Bei „Automatisch" und ausgeschaltetem Tempolimit-Schild beginnt die Fläche für die Hinweise des Telefons jetzt bei Bildzeile **60** (bisher 52). Bei 52 lag der Hinweis direkt am Rahmen des Kombi-Fensters, bei 60 ist er knapp frei.
- **Unterer Rand:** Die Fläche endet jetzt bei Zeile **378** (bisher 398). Das Feld der Ankunftszeit war am unteren Rand abgeschnitten.
- **Neue Menüzeile „Unterer Rand der Karte"** (Karte im Kombi), wie die für den oberen Rand: „Automatisch" oder 0 bis 160 Bildzeilen, die unten frei bleiben. Für beide Kombis, in allen 27 Menüsprachen (die 24 weiteren nicht von Muttersprachlern geprüft). Nach dem Speichern verbindet das Radio CarPlay kurz neu.
- **Die große Kartenansicht des Kombis** (kleine Rundinstrumente) zeigt laut einem Tester seitlich und unten mehr vom Bild und oben dasselbe. Ränder, die zur Ansicht mit den großen Rundinstrumenten passen, passen also zu beiden.
- **Unverändert:** eine eigene Wahl für den oberen Rand, Zeile 108 bei eingeschaltetem Tempolimit-Schild, die automatischen Ränder des 10,25-Zoll-Kombis, die Seiten.
- **Nach einem Update:** Wer nie einen Rand gewählt hat, bekommt die neuen automatischen Werte; eine eigene Wahl bleibt.
- **Nicht auf einem Radio gelaufen.** An Fotos gemessen, nicht am Kombi selbst.

## 0.5.1.9 – Arbeitsstand, Teil von 0.5.1 Public Beta – Lenkrad-Zoom in allen Menüsprachen benannt, Update-Anleitung für die Linie 0.5.x

- **Menütexte:** Die Zeile für den Zoom und ihr Hinweis sagen jetzt auch in den 24 weiteren Sprachen, dass der Zoom **am Lenkrad** gemeint ist (Deutsch, Englisch und Polnisch seit 0.5.1.1). Diese Übersetzungen hat kein Muttersprachler geprüft, und ihre Breite wurde auf keinem Radio gesehen; Korrekturen gern per Pull Request.
- **Dokumentation:** [`docs/UPDATE.md`](docs/UPDATE.md) erklärt das Aktualisieren jetzt mit den heutigen Versionen (0.5.0 Public Beta und später) statt mit beta.41/42. Der Ablauf selbst ist unverändert.
- **Unverändert:** alle nativen Programme. Nur am Rechner geprüft.

## 0.5.1.8 – Arbeitsstand, Teil von 0.5.1 Public Beta – 12 Bilder pro Sekunde als Standard am 12,3-Zoll-Kombi

- **Was:** Ohne eigene Wahl werden dem 12,3-Zoll-Kombi (AID 1) jetzt **12** Bilder pro Sekunde angeboten statt 20, wie dem 10,25-Zoll-Kombi. Eine Menüzeile für beide Kombis („Bilder pro Sekunde": 10, 12, 15, 20); der Standard richtet sich von selbst nach Kombi und Bildweg, und jeder kann weiter eine andere Rate wählen.
- **Warum (gemessen in zwei Autos mit dem 12,3-Zoll-Kombi, 0.5.0):** Der Werks-Encoder gibt nur etwa 10 bis 12 Bilder pro Sekunde weiter, egal was das Telefon schickt. Mit 16 bis 20 vom Telefon arbeitete der Decoder 50 bis 71 % der Zeit, und das Bild hatte 32 bis 54 Lücken über 0,2 s in zwei Minuten. Mit 8 bis 12 waren es 19 bis 24 % und 0 bis 7 Lücken. 20 kostete also Prozessorzeit für Bilder, die das Kombi nie erreicht haben.
- **Nach einem Update:** Ein Radio ohne eigene Wahl bekommt von selbst 12 (am 12,3-Zoll-Kombi war 20 der Standard und wurde nie gespeichert). Eine eigene Wahl wie 15 bleibt. Wer 20 zurück möchte, wählt es im Menü.
- **Unverändert:** Mit „Bild direkt" behält das 12,3-Zoll-Kombi 20 (auf dem Weg arbeitet kein Decoder), das 10,25-Zoll-Kombi 15.
- **Noch nicht bekannt:** ob sich die Karte mit 12 in jedem Auto flüssiger anfühlt. Nur am Rechner geprüft.
- **Dokumentation:** Die README erklärt jetzt die erste Verwendung: Das Kombi wird einmalig bei der ersten Verbindung erkannt und gespeichert, die zweite Verbindung startet damit richtig (Installationsschritt 6).

## 0.5.1.7 – Arbeitsstand, Teil von 0.5.1 Public Beta – Dokumente aufgeräumt

- **Testerseite** ([`docs/TESTEN.md`](docs/TESTEN.md)) auf den heutigen Stand gebracht: beide Softwarestände, die Bedingung „sauberes Radio", das Paket von der Release-Seite, Bitte um Fotos und Einstellungen.
- **Ins Archiv:** Anleitung und Rückmeldebogen der Tester-Pakete von beta.31 (`docs/archive/tester-beta31/`); die heutige Anleitung liegt im Release-ZIP.
- Keine Änderung am Paket.

## 0.5.1.6 – Arbeitsstand, Teil von 0.5.1 Public Beta – die Aufzeichnung sagt, wie hell das erste Bild einer Verbindung ist

Nur mit der Debug-Datei `mst2-eu-debug`; ohne sie kostet das je Runde des Bildteils einen Vergleich zweier Zahlen und sonst nichts.

- **Neue Zeilen im Ereignisprotokoll:** „brightness of the first picture of this connection" und „brightness of a picture 8 s later" (0 dunkel .. 255 hell), für jede Verbindung des Telefons.
- **Warum:** Der Protokollordner eines Autos mit WLAN-Adapter ([Issue 13](https://github.com/Matze89x/mst2d-carplay-aid/issues/13)) zeigt, dass Bilder des Telefons ankamen, während das Kombi schwarz war. Die Helligkeit wurde nur alle paar Minuten gemessen, das Protokoll konnte also nicht sagen, ob das Telefon ein schwarzes Bild gemalt hat oder das Kombi es nicht zeigte. Jetzt kann es das.
- **Last der Aufzeichnung, durchgesehen:** Ohne die Debug-Datei schreiben die Teile kein Protokoll und lesen dafür keine Uhr; das war schon so und bleibt so. Dort fand sich nichts, was man ohne eine Messung aus einem Auto einsparen könnte.
- Nur am Rechner geprüft.

## 0.5.1.5 – Arbeitsstand, Teil von 0.5.1 Public Beta – das Kombi-Bild wird ein zweites Mal angefragt

- **Was:** Bei jeder Verbindung bittet das Radio das iPhone jetzt ein zweites Mal, die Kombi-Anzeige zu zeigen, sechs Sekunden nach der ersten Anfrage; danach folgt ein frisches Vollbild. Einmal je Verbindung, nie ein drittes Mal.
- **Warum:** ein Bericht zu 0.5.0 aus einem Auto (mit WLAN-Adapter, [Issue 13](https://github.com/Matze89x/mst2d-carplay-aid/issues/13)): Das Kombi blieb nach dem Start leer, bis im Menü das Tempolimit-Schild umgeschaltet und gespeichert wurde. Dieses Umschalten tut nichts anderes, als diese zweite Anfrage zu schicken. Es kann auch dem Fall am Kabel helfen, bei dem die Karte beim ersten Anstecken auf „lädt" stehen blieb ([Issue 11](https://github.com/Matze89x/mst2d-carplay-aid/issues/11)).
- **Wie:** genau derselbe Weg wie bei der Menü-Änderung, kein neuer. Die Adresse bleibt gleich, es blitzt also kein Schild auf.
- **Noch nicht bekannt:** ob das iPhone eine Anfrage mit gleicher Adresse so behandelt wie eine mit geänderter, und ob die Karte an der Stelle kurz zuckt. Das zeigt nur ein Auto; mit der Debug-Datei steht im Ereignisprotokoll „second request for the cluster display".
- Nur am Rechner geprüft.

## 0.5.1.4 – Arbeitsstand, Teil von 0.5.1 Public Beta – aufgeräumt: der Bau fällt nicht mehr auf den alten Weg ohne Pfeile zurück

- **Für alle, die das Paket selbst bauen:** Eine Zieldatei ohne den Eintrag `stage.startPath` ergab bisher den alten Startpfad `bildtest` - ein Paket mit Karte, aber **ohne die Werks-Pfeile**, der Fehler der frühen Versionen. Jetzt ist `kette` (mit Pfeilen) der Standard, wie ihn unsere beiden Zieldateien seit beta.35 setzen. `bildtest` wird nur noch gebaut, wenn man es beim Namen nennt. Unsere eigenen Pakete ändern sich dadurch nicht: Gegenüber 0.5.1.3 ist jede Datei des Pakets Byte für Byte gleich, außer dem Java-Teil (jar), der bei jedem Bau neu gepackt wird; sein Quelltext ist unverändert.
- **Nach Resten durchgesehen:** alle Tests, Werkzeuge und Befehle. Es fand sich kein Test, der nichts mehr prüft, und kein Werkzeug ohne Nutzer; auf Verdacht wurde deshalb nichts gelöscht.
- Nur am Rechner geprüft.

## 0.5.1.3 – Arbeitsstand, Teil von 0.5.1 Public Beta – eine Wahl weniger im Menü

- **„Farbtest" ist aus der Zeile „Kartenfarben" verschwunden.** Er war ein Werkzeug zur Fehlersuche und hat mehr verwirrt als geholfen. Es bleiben: Automatisch (das Licht des Autos, der Standard), Immer hell, Immer dunkel, Auto direkt (DSI). Ein Radio, in dem der Farbtest gespeichert war, steht nach dem Update wieder auf Automatisch.
- **Absichtlich noch da:** „Auto direkt (DSI)", „Bild direkt" und „Bilder pro Sekunde". Zwei Autos melden einen funktionierenden Wechsel zwischen Tag und Nacht, aber wir wissen noch nicht, mit welcher Wahl; die Berichte entscheiden, welcher Weg bleibt. Auf Verdacht wurde nichts entfernt.
- Nur am Rechner geprüft.

## 0.5.1.2 – Arbeitsstand, Teil von 0.5.1 Public Beta – die Aufzeichnung mit der Debug-Datei fasst mehr

Nur mit der Debug-Datei `mst2-eu-debug` auf der Karte; ohne sie läuft davon nichts. Nur am Rechner geprüft.

- **Ereignisprotokoll viermal so lang** (96.000 statt 24.000 Bytes, im Arbeitsspeicher des Radios). Im ersten Bericht zu 0.5.0 aus einem Auto war das Protokoll nach der vierten von neun Verbindungen voll, die späteren Wechsel der Bildrate fehlten deshalb. Die Aufzeichnung der letzten Fahrt im Radio nimmt weiter die neuesten 24.000 Bytes.
- **Messung, Zeile „cpu": der Grund, wenn ein Wert fehlt.** In dem Bericht stand bei jedem Wert „-". Die Zeile endet jetzt mit `why=` und einer Zahl, wenn eine Prozessorzeit nicht lesbar war: 1 = das Radio bietet den Aufruf `ClockId` nicht an, 2 = `ClockTime` nicht, 4 = `ClockId` hat abgelehnt, 8 = `ClockTime` hat abgelehnt (die Zahlen addieren sich). Ein Decoder-Programm, das nicht läuft, ist kein Grund.
- Angesehen und **nicht** geändert, weil die Protokolle dieser Fahrt keinen Fehler belegen: Tag/Nacht (Nacht ist vom Auto bis ins Bild belegt; das „Tag" des Autos kam, als das Telefon schon weg war), die Bildrate (mit 12 weniger lange Lücken, aber weniger Bilder, mit 20 umgekehrt; braucht einen Vergleich in einem Auto), das erste Anstecken nach der Installation (nicht aufgezeichnet).

## 0.5.1.1 – Arbeitsstand, Teil von 0.5.1 Public Beta – eine dritte Größe des Kartenausschnitts

Das ist der Stand von `main`. Arbeitsstände tragen eine vierte Zahl (0.5.1.1, 0.5.1.2 ...); sind sie fertig, wird daraus **0.5.1 Public Beta**. Ein Paket eines Arbeitsstands wird nicht angeboten. Ein Radio, das einen trägt (aus `main` gebaut), wird von den späteren Arbeitsständen und von 0.5.1 an Ort und Stelle aktualisiert. Nur am Rechner geprüft, auf keinem Radio gelaufen.

- **Menü, „Kartenausschnitt": eine dritte Größe.** Zwei neue Auswahlen, „Mehr Karte +" und „Mittig, mehr +". Sie nennen dem Telefon eine noch größere Anzeige in Millimetern (1,6-fach statt 1,3-fach), das Telefon zeichnet dadurch kleinere Schrift und mehr Karte. Die Zahl der Bildpunkte, die Bildrate und der Bildweg ändern sich nicht. 12,3-Zoll-Kombi: 309 x 186 mm, 10,25-Zoll-Kombi: 390 x 146 mm. Die Zahlen sind gerechnet, nicht im Auto probiert. In allen 27 Sprachen (die neuen Auswahlen tragen ein „+").
- **Menü, Seite „Lenkradtasten": klarere Texte.** Die Zeile „Zoom" heißt jetzt „Karten-Zoom am Lenkrad" und sagt, was sie tut: Der Karten-Zoom am Lenkrad zoomt die Karte des iPhones; „Umgekehrt" dreht die Richtung, „Aus" lässt die Tasten in Ruhe. Die Funktion ist unverändert. Der längere Hinweis steht in Deutsch, Englisch und Polnisch; die anderen Sprachen behalten ihren kurzen Hinweis.
- **Versionsnummern:** Der Installer zeigt „0.5.1.1 work state"; die Nummer steht in `package.json` (`version` = die kommende Version, `workState` = die vierte Zahl).
- **Update:** von 0.5.0 mit Karte 1 (`install.sh` dieses Stands), Neuinstallation wie bisher. Eine Einstellungsdatei dieses Stands mit den neuen Auswahlen lehnt 0.5.0 als Ganzes ab (es nimmt dann die Zahlen des Kombis); vor dem Zurückgehen eine der vier alten Ansichten wählen.

## 0.5.0 Public Beta – 2026-12-31 – Eine neue Linie: Das Paket enthält keine Datei des Radios

Versionsnummer: `0.5.0`. Die nächsten Versionen heißen 0.5.1, 0.5.2 und so weiter; 1.0.0 bleibt dem Stand vorbehalten, der in Autos stabil läuft. Was im Auto läuft (Bild, Pfeile, Menü), ist dasselbe wie in beta.51; die Bibliotheken und das Menü sind unverändert. Geändert ist, wie das Paket auf das Radio kommt und wieder herunter.

**Warum**

- Bis beta.51 trug das Paket vier Dateien des Radios in geänderter Form (und die Deinstallationskarte die Originale). So ein Paket lässt sich nicht öffentlich zum Download anbieten; es wurde privat weitergegeben, und wer es nicht bekam, baute selbst, manchmal mit anderen Werkzeugen. Mehrere Fehlerberichte stammten aus solchen Eigenbauten.

**Was neu ist**

- **Keine Datei des Radios im Paket.** Das Paket trägt stattdessen kleine Rezepte (`delta/`, je 200 bis 1200 Byte): welche Teile der Datei des Radios bleiben und welche Bytes von uns dazwischen kommen. Die Rezepte für den Rückweg enthalten die wenigen Zeilen, die wir ändern, in ihrem Originalwortlaut (etwa zehn Zeilen), sonst nichts vom Radio.
- **Ein kleines eigenes Programm erledigt die Arbeit im Radio** (`mst2-eu-pkgtool`, 8 KB, Quelltext `native/delphi-qnx/tool/pkg_tool.c`). Es liest die Datei des Radios, prüft sie (SHA-256), baut die geänderte Datei im Speicher, prüft das Ergebnis (SHA-256) und schreibt erst dann. Das Ergebnis ist Byte für Byte die Datei, die bisher der Bau erzeugt hat; die zwei Startdateien behalten also Länge und CRC32 ([`docs/INTEGRITAET.md`](docs/INTEGRITAET.md#deutsch)). Im Radio wird nichts neu berechnet.
- **Jede Prüfung ist jetzt SHA-256.** Das Radio hat beim Start kein Prüfsummen-Programm; frühere Versionen konnten kopierte Dateien dort nur nach der Größe vergleichen. Das Programm rechnet zuerst seine eigene Prüfsumme; stimmt sie nicht oder startet das Programm nicht (versucht wird es von der Karte, dann aus dem Arbeitsspeicher), wird nichts geändert.
- **Dieselbe Version ist schon installiert:** Jede installierte Datei und die vier Systemdateien werden geprüft; sind alle die dieses Pakets, endet der Installer mit „bereits installiert und vollständig" und ändert nichts. Weicht eine ab, bricht er ab und verlangt die Deinstallation.
- **Deinstallation ohne jede Sicherung:** Der Deinstaller nimmt zuerst die Sicherung auf dem Radio (jetzt per SHA-256 geprüft). Fehlt sie oder ist sie falsch, baut er das Original mit dem Rezept aus der geänderten Datei zurück und prüft es; eine Datei, die schon das Original ist (halber Zustand), erkennt er an der Prüfsumme und lässt sie, wie sie ist. Die Deinstallationskarte trägt keine Datei des Radios mehr.
- **Ältere Versionen (0.1.0, bis beta.51) werden nicht aktualisiert.** Erst deinstallieren, am besten mit der Deinstallationskarte jener Version; die neue Deinstallationskarte entfernt sie ebenfalls, solange die Sicherung auf dem Radio in Ordnung ist. Die Installationskarte ändert an so einem Radio nichts und schreibt das ins Protokoll.
- **Ab hier Updates:** Eine spätere Version der Linie 0.5 aktualisiert eine installierte an Ort und Stelle, wie bisher ([`docs/UPDATE.md`](docs/UPDATE.md#deutsch)).
- Der letzte Bauschritt (`verify.sh`) prüft auch das neue Programm; `build_all.sh` baut es.

**Geprüft und nicht geprüft**

- Am Rechner: die Rezepte mit den echten Dateien beider Softwarestände (hin und zurück, Byte für Byte), jede Ablehnung (geänderte Radio-Datei, beschädigtes oder fehlendes Rezept, beschädigtes, fremdes oder fehlendes Programm), das Programm aus dem Arbeitsspeicher, Deinstallation ohne Sicherung, eine ältere Version auf dem Radio (von der Installationskarte abgelehnt, von der neuen Deinstallationskarte entfernt, danach installiert) für beta.41 bis beta.51 auf beiden Ständen.
- **Auf einem Radio noch nicht gelaufen.** Das Programm für das Radio kann am Rechner nicht laufen; die Proben benutzen denselben Quelltext, für den Rechner gebaut. Der erste echte Lauf ist im Auto.

## beta.51 – 2026-12-31 – Boot-Schutz: eine Marke, die nie gelöscht wurde, und drei kleinere Korrekturen aus Tester-Berichten

Alle vier Punkte stammen aus Dateien, die Tester geschickt haben (Issues 7, 9 und 10). Danke.

**Boot-Schutz (Issue 7: die Teile schalteten sich ab, während das Auto lud)**
- **Der Fehler:** Meldet das Radio in den ersten Sekunden eines Starts „aus", nimmt der Menü-Teil diesen Start aus der Zählung und merkt das mit einer Ziffer im Journal (höchstens neun in Folge). Ein Start, der danach doch zwei Minuten lief, wurde bestätigt, aber die Ziffer blieb stehen, weil die Bestätigung „nichts offen" sah und nichts schrieb. Beide Fahrten in den Dateien des Testers zeigen das. Nach neun Fahrten waren die neun dauerhaft aufgebraucht; von da an zählte jeder kurze Start, und mit beta.38 schaltete der vierte alle Teile ab (mit beta.41 bis beta.50: der dreizehnte). Abgestürzt war nichts.
- **Die Korrektur:** Ein bestätigter Start schreibt ein sauberes Journal, im Menü-Teil und im Video-Teil. Die neun kurzen Starts sind nach jedem Start, der zwei Minuten läuft, wieder frei, so wie es die Dokumentation immer sagte.
- **Nicht geändert, und offen gesagt:** Mehr als 21 kurze Starts in Folge ohne einen Start von zwei Minuten (langes Laden mit einem Weck-Start alle zehn Minuten) können die Teile weiterhin abschalten. Eine Regel „ein Start nach fünf Minuten Pause zählt nicht" haben wir geprüft und nicht gebaut: Sie ließe auch eine echte Neustart-Schleife ohne Absturzdatei endlos laufen. Neu installieren mit Karte 1 schaltet die Teile wieder ein.

**Debug-Datei**
- In einem Programm mit Uhr konnte eine Frage ohne Uhr die Suche nach der Datei `mst2-eu-debug` lange vor Ablauf der drei Minuten beenden; dieses Programm schrieb dann die ganze Fahrt keine Debug-Daten. Jetzt beendet dort nur die Uhr die Suche.
- Findet der Menü-Teil die Datei auf der Karte, legt er auch die RAM-Marke ab, damit die anderen Teile zur selben Antwort kommen. Ohne die Datei wird weiterhin nichts geschrieben.

**Auswerte-Werkzeug (`tools/diagnose.cjs`)**
- Es liest das Systemprotokoll des Radios und nennt einen Absturz des Navigationsprogramms (oder eines anderen Programms, in dem unsere Teile laufen) als fehlgeschlagenen Schritt; vorher wurde so ein Ordner als in Ordnung gemeldet (Issue 9).
- Ein Journal „zurückgenommen, nicht bestätigt" wird nicht mehr als bestätigt angezeigt.

**Französische Menütexte** von einem Muttersprachler korrigiert (Issue 10): 19 Texte.

**Bau und Unterstützung**
- Der letzte Schritt des Baus (`verify.sh`) lehnt eine Video-Bibliothek ab, die die Rechenfunktionen offen lässt, außer der Bauende sagt, dass es so gemeint ist (`DCC_RADIO_LIBM=1`, der echte QNX-Compiler). Das öffentliche Rezept `build_all.sh` ist davon nicht berührt: Es legt diese Funktionen in den Decoder.
- Neuer Abschnitt „Unterstützung" im README: Wir bearbeiten Fehler unserer eigenen Pakete und unveränderter Bauten mit `build_all.sh`, nur die neueste Version. Fehler anderer Bauten, gemischter Bauten, von Forks und älteren Versionen bearbeiten wir nicht. Verbesserungen sind als Pull Request willkommen.

**Zu Issue 9 (Absturz des Navigationsprogramms mit einem selbst gebauten Paket):** Unsere offiziellen Dateien haben denselben Aufbau, den der Bericht als Ursache nennt (die Video-Bibliothek nimmt die Rechenfunktionen vom Radio, dessen Navigationsprogramm diese Bibliothek selbst lädt); dieser Aufbau allein ist also nicht der Unterschied. Was es ist, können wir ohne die gebaute Datei nicht sagen.

**Nur am Rechner geprüft.**

## beta.50 – 2026-12-31 – Kartenfarben: ein zweiter Weg, dem Auto zu folgen, und Tag/Nacht in der Debug-Aufzeichnung

Am 12,3-Zoll-Kombi bleibt die Karte des Telefons am Tag weiterhin dunkel, und von der Menüwahl „Immer hell" / „Immer dunkel" wurde berichtet, dass sie nichts ändert. Diese Version behauptet nicht, das zu lösen. Sie bringt einen zweiten Weg zum Vergleichen und zeichnet auf, was man braucht, um die Ursache zu finden.

**Was wir beim erneuten Nachlesen gefunden haben**
- „Automatisch" nimmt den Tag-/Nacht-Wert, den das CarPlay-Programm des Radios beim Verbinden des Telefons nennt. Ein anderes Projekt für ein verwandtes Gerät dokumentiert, dass dieser Wert nur der vom Start des CarPlay-Dienstes ist und spätere Wechsel über einen eigenen Aufruf des Radios kommen. Unser Abgriff auf diesen Aufruf war in 3 der 21 Logs, die wir aus Autos haben, eingebaut und wurde darin kein einziges Mal aufgerufen. Ein Wechsel während der Fahrt (Licht an, Tunnel) hat die Karte mit „Automatisch" also sehr wahrscheinlich nie erreicht, und der Wert beim Verbinden kann ein alter sein.
- Der Wert selbst ist der richtige: das Tag-/Nacht-Design des Autos, derselbe, den jedes andere Projekt nimmt.

**Neu**
- **Menü „Karte im Kombi" → „Farben der Karte" → „Auto direkt (DSI)".** Der Menü-Teil fragt alle 5 Sekunden den eigenen Tag-/Nacht-Dienst des Radios (das Tag-/Nacht-Design des Autos, DSI) und gibt jeden Wechsel an den CarPlay-Teil, der ihn dem Telefon sagt. Keine Uhr, kein Ort. Solange dieser Wert nicht bekannt ist, gilt der Wert des Radios wie bei „Automatisch".
- „Automatisch", „Immer hell", „Immer dunkel" und „Farbtest" arbeiten wie bisher; „Automatisch" bleibt die Voreinstellung. So lassen sich beide Wege im selben Auto vergleichen.
- Die neue Wahl hat einen Namen in allen 27 Sprachen.

**Mehr in der Debug-Aufzeichnung (nur mit der Datei `mst2-eu-debug` auf der Karte)**
- jeder Wechsel des eigenen Tag-/Nacht-Werts des Autos, in den Ereignissen des Menü-Teils und des CarPlay-Teils (egal, was im Menü steht);
- wer die Farben entschieden hat (Menü, Auto direkt, Radio) und der ans Telefon gesendete Wert, wie bisher; die Antworten des Telefons auf die ersten sechs Befehle statt nur auf den ersten;
- neuer Zähler `night_car_value` (1 Tag-Design, 2 Nacht-Design, 0 nicht bekannt);
- **die Helligkeit des Bildes, das das Telefon wirklich geschickt hat:** Die Zeile „pictures" der Messung (alle zwei Minuten) hat einen neuen Wert `luma` = mittlere Helligkeit eines Bildes, 0 dunkel bis 255 hell. Angesehen wird ein Bild in zwei Minuten, davon etwa 1500 Punkte. Damit sieht man, ob das Telefon nach „Tag" oder „Nacht" eine helle oder dunkle Karte gezeichnet hat, ohne dass jemand Farben auf einem Foto beurteilen muss.
- Ohne die Debug-Datei wird nichts davon gemessen oder geschrieben; nur die kleine RAM-Datei mit dem Wert des Autos wird aktuell gehalten (ein paar Bytes, bei einem Wechsel).

**Was wir aus einem Auto wissen möchten**
- mit der Debug-Datei: eine Fahrt mit „Automatisch" und eine mit „Auto direkt (DSI)", am Tag, Licht aus und an. Der Log-Ordner zeigt den Wert des Autos, was gesendet wurde und wie hell das Bild war.

**Nicht im Auto geprüft.** Nicht gebaut: ein Umfärben des Bildes im Radio.

## beta.49 – 2026-12-31 – Menü: der obere Rand der Karte lässt sich selbst einstellen

Die Zahl aus beta.48 (Zeile 108) stammt aus einem einzigen Foto. Kombis, Designs und Karten-Apps unterscheiden sich; deshalb kann ab jetzt jeder den Rand selbst verschieben, ohne Datei und ohne dass wir aus Fotos schätzen.

**Neu**
- **Menü „Karte im Kombi" → „Oberer Rand der Karte":** Automatisch oder die Bildzeile 0, 20, 40, 60, 80, 100, 120, 140 oder 160. Das Telefon setzt sein Tempolimit-Schild und seine anderen Anzeigen unter diese Zeile; eine größere Zahl schiebt sie nach unten.
- **Automatisch (Voreinstellung) ändert nichts:** 12,3-Zoll-Kombi Zeile 52, mit eingeschaltetem Tempolimit-Schild 108 (beta.48); 10,25-Zoll-Kombi Zeile 38.
- Eine gewählte Zeile gilt unabhängig vom Schalter für das Schild, für beide Kombis.
- **Es ist in jedem Kartenausschnitt dieselbe Stelle.** „Auto mittig" macht den Bereich nur schmaler; „Mehr Karte" nennt dem Telefon nur eine größere Anzeige in Millimetern. Das Bild bleibt 800 × 480 (bzw. 1010 × 376), Zeile 100 ist also in allen vier Ausschnitten Zeile 100. Unterkante und Seiten bleiben, wie sie sind.
- Eine Zeile, die weniger als 120 Zeilen freien Bereich ließe, wird nicht angewendet (kommt mit den angebotenen Zeilen nicht vor). Eine eigene `display.conf` mit `safe_*`-Zeilen entscheidet weiterhin.
- Die Zeile bleibt über einen Neustart erhalten wie die anderen Menüwahlen. Nach dem Speichern verbindet das Radio CarPlay kurz neu, wie beim Kartenausschnitt.
- Die zwei neuen Texte gibt es in allen 27 Sprachen des Menüs.

**So benutzt man es**
- Tempolimit-Schild oder eine andere Anzeige halb unter der Kopfzeile des Kombis: eine größere Zeile wählen (am 12,3-Zoll-Kombi 100 oder 120 probieren). Leerer Streifen über dem Schild: eine kleinere wählen.

**Nicht im Auto geprüft.** Nur Tests am Rechner; wo genau ein Telefon und seine Karten-App ihre Elemente je Zeile hinsetzen, muss man im Auto sehen. Ein Foto mit der gewählten Zeile hilft uns, bessere Voreinstellungen zu finden.

## beta.48 – 2026-12-31 – 12,3-Zoll-Kombi: das Tempolimit-Schild liegt nicht mehr unter der Kopfzeile

Erster Bericht von beta.46 aus einem Auto mit dem 12,3-Zoll-Kombi: Karte, Pfeile, Entfernung, Straße und Ankunftszeit werden gezeigt. Zwei Dinge wurden gemeldet: Das Tempolimit-Schild, das das Telefon zeichnet, liegt halb unter der Kopfzeile des Kombis, und die Menüwahl „Immer hell" / „Immer dunkel" hat nichts geändert.

**Geändert**
- **Mit eingeschaltetem Tempolimit-Schild ist der sichtbare Bereich („Safe Area") des 12,3-Zoll-Kombis 127/108/546/290 statt 127/52/546/346.** Mit Zielführung zeigt dieses Kombi zwei eigene Kopfzeilen (Uhr und Temperatur; darunter Entfernung, Straße und Ankunftszeit). Das Telefon zeichnet sein Schild an die Oberkante des Bereichs, der ihm als frei genannt wird; diese Kante war Zeile 52, unter der zweiten Zeile. Mit Schild ist sie jetzt Zeile 108. Unterkante (398) und Seiten sind unverändert.
- **Ohne Schild ändert sich nichts.** 127/52/546/346 ist das, was gefahren wurde und was die anderen Projekte für dieses Kombi nehmen; es bleibt für alle, die das Schild aus lassen (Voreinstellung).
- Das Bild selbst (800 × 480, 20 Bilder je Sekunde) ist in beiden Fällen dasselbe. Mit Schild setzt das Telefon auch seine anderen Elemente (Position des Autos, Straßenschild) etwas tiefer.
- Die Ansicht „Auto mittig" des Menüs behält die Oberkante, die gerade gilt (52, oder 108 mit Schild).
- Das 10,25-Zoll-Kombi ist nicht angefasst. Eine eigene `display.conf` mit `safe_*`-Zeilen geht diesen Zahlen weiterhin vor.
- Das Telefon bekommt den Bereich beim Verbinden genannt. Nach dem Ein- oder Ausschalten des Schilds: iPhone abstecken, 10 Sekunden warten, wieder anstecken.

**Wie die Zahl gefunden wurde und was das heißt**
- Aus einem einzigen Foto des Kombis, nicht aus einer Zeichnung: Das Schild begann etwa 12 Zeilen unter der alten Kante, und etwa 105 Zeilen des Bildes waren von den zwei Kopfzeilen verdeckt. 108 lässt ein paar Zeilen Abstand. Berührt das Schild in deinem Auto noch die Kopfzeile oder sitzt es zu tief: bitte mit Foto melden.

**Nicht geändert: „Immer hell" / „Immer dunkel" am 12,3-Zoll-Kombi**
- Laut Bericht hatte die Menüwahl keine Wirkung. Dass dieses Kombi am Tag eine dunkle Karte behält, war schon bekannt (siehe README). Logs dieser Fahrt haben wir noch nicht; auf Verdacht wurde nichts geändert.

**Nur am Rechner geprüft**
- Neue Prüfungen: ohne Schild die alten Zahlen; mit Schild 127/108/546/290, Unter- und rechte Kante wie bisher; ein zweiter Aufruf ändert nichts; die mittige Ansicht behält die Kante; eine eigene Datei entscheidet weiter; dasselbe, solange das Kombi noch nicht erkannt ist; das 10,25-Zoll-Kombi unberührt. Gegenprobe an einer Wegwerf-Kopie (Kante zurück auf 52) hat den Test rot gemacht.

## beta.47 – 2026-12-31 – Das Menü in 24 weiteren Sprachen

Gewünscht in Issue 9 (Französisch). Sonst ist nichts geändert: Bild, Pfeile, Installation und Deinstallation sind die von beta.46.

**Neu**
- Das Menü „CarPlay AID" hat jetzt Texte in 27 Sprachen. Deutsch, Englisch und Polnisch wie bisher; neu: Bulgarisch, Dänisch, Estnisch, Finnisch, Französisch, Griechisch, Italienisch, Kroatisch, Lettisch, Litauisch, Niederländisch, Norwegisch, Portugiesisch, Rumänisch, Russisch, Schwedisch, Serbisch (lateinische Schrift), Slowakisch, Slowenisch, Spanisch, Tschechisch, Türkisch, Ukrainisch und Ungarisch.
- Mit „Sprache: Automatisch" nimmt das Menü die Sprache des Radios (`fr_FR` und `fr_CA` ergeben Französisch, `pt_PT` und `pt_BR` Portugiesisch, `es_ES` und `es_MX` Spanisch). Ein Radio auf Bosnisch bekommt die kroatischen Texte. Die Liste unter „Sprache" zeigt jede Sprache mit ihrem eigenen Namen.
- Die Übersetzungen sind einfache Textdateien, eine je Sprache, eine Zeile je Text: [`third_party/tetesh-mod-menu/texts`](third_party/tetesh-mod-menu/texts). `node tools/menu-languages.cjs` macht daraus die Java-Tabelle. **Korrekturen von Muttersprachlern sind willkommen** - eine Zeile in der Textdatei ändern und ein Issue oder einen Pull Request öffnen.

**Behoben**
- Die gewählte Sprache wurde aus ihrer Datei nur am ersten Buchstaben erkannt. Für drei Sprachen reichte das; bei 27 wären zum Beispiel Spanisch, Estnisch und Griechisch verwechselt worden. Jetzt wird das ganze Wort verglichen.

**Nicht übersetzt, bleibt Englisch**
- Arabisch, Japanisch und Chinesisch (drei Varianten): Das Radio hat sie, das Menü nicht. Schrift von rechts nach links und die Zeichen dieser Sprachen in der Menü-Schrift sind auf keinem Radio geprüft.
- Die Namen „CarPlay AID", „Skin", „px" und die Zeile mit dem Dank sind in jeder Sprache gleich.

**Nur am Rechner geprüft**
- Ein Test vergleicht jede Sprache mit der Liste der Texte: Keiner darf fehlen oder leer sein, die festen Wörter (CarPlay, MEDIA, Waze, der Ordnername der Logs) müssen noch da sein, und die Java-Tabelle muss genau das sein, was die Textdateien ergeben. Jede Sprache wird gespeichert, aus der Einstellungsdatei zurückgelesen und wiedergefunden. Gegenproben an Wegwerf-Kopien (erster Buchstabe statt ganzem Wort; weitere Sprachen übergangen; ein französischer Text geleert; Übersetzung nicht benutzt) haben die Tests jeweils rot gemacht.
- Nicht auf einem Radio geprüft: ob jeder Text in seine Zeile passt (manche Sprachen sind länger als Englisch) und ob die Menü-Schrift kyrillische und griechische Buchstaben zeigt. Das Radio selbst hat diese Sprachen, deshalb erwarten wir es; gesehen hat es noch niemand. Fehlen Buchstaben: „Sprache" auf Englisch stellen und uns Bescheid geben.
- Die Übersetzungen sind von uns geschrieben, nicht von Muttersprachlern. Sie folgen den englischen Texten; die Wortwahl kann stellenweise ungewohnt sein.

**Angesehen, nicht gebaut: Fahrzeugdaten für das Telefon (Reichweite, Außentemperatur, Tankwarnung)**
- Die radioeigene Konfiguration für die Telefonverbindung hat dafür einen Abschnitt (`[vehicle]`, mit `statustypes=range,outsidetemp,rangewarn`), ab Werk **ausgeschaltet** (`enable=no`). Der Telefon-Treiber kennt die Nachrichten. Die Stelle, an der das Radio die Werte an diesen Treiber übergeben würde, haben wir nicht gefunden, und die Schnittstelle zwischen der Bildschirm-Software des Radios und CarPlay hat keinen Aufruf dafür. Den Abschnitt einzuschalten, ohne dass Werte dahinterstehen, würde dem Telefon etwas zusagen, was das Radio nicht liefert. Es wurde nichts geändert.

## beta.46 – 2026-12-31 – Kartenfarben folgen dem Auto, Tempolimit-Schild als Wahl

Nur am Rechner geprüft, noch auf keinem Radio gelaufen.

- **Die Kartenfarben folgen dem Auto, nicht einer Uhr.** Bis beta.45 rechnete das Paket den Sonnenstand aus der Uhr des Autos für einen festen Ort in der Mitte Europas. Das war überall sonst falsch (etwa eine halbe Stunde in Deutschland, bis zu anderthalb Stunden in Spanien) und in jedem Tunnel. Jetzt nimmt „Automatisch“ das Tag-/Nacht-Design des Autos: den Wert, der dem Licht und dem Lichtsensor des Autos folgt. Die Werkskarte im Kombi und das Werks-CarPlay auf dem Hauptbildschirm richten sich nach demselben Wert (in der Radio-Software nachgelesen: `DSIGeneralVehicleStates`, Attribut `DISPLAYDAYNIGHTDESIGN`). Uhr, Datum und Ort werden nicht mehr gefragt; die Sonnenrechnung ist entfernt.
  - Was das im Auto heißt: Mit Licht an am Tag kann die Karte dunkel sein, genau wie die Werkskarte. Im Menü gibt es weiter „Immer hell“ und „Immer dunkel“.
- **Tempolimit-Schild: eine Wahl im Menü, aus, solange man sie nicht einschaltet** (Seite „Karte“). Das Telefon kann das Tempolimit in sein Bild zeichnen, wenn seine Karten-App das kann. Sinnvoll für Autos ohne Schilderkennung; Autos mit Schilderkennung zeigen ihr eigenes Schild. Die Option gab es bisher nur als Datei (`speedlimit.mode`); wer sie nicht einschaltet, merkt keinen Unterschied. Eine Einstellungsdatei einer viel älteren Version, die noch einen Tempolimit-Eintrag trägt, schaltet sie nicht ein.
- **Fahrzeugdaten ans Telefon, geprüft, nichts gebaut.** Das Radio schickt dem Telefon schon ab Werk die Position zusammen mit Radgeschwindigkeit und Drehrate (gesehen als Satz-Zählung im eigenen Verbindungsprotokoll des Radios). Reichweite, Außentemperatur und Tankwarnung kennt der Telefon-Treiber des Radios, sendet sie aber nicht; die Werte liegen im Radio vor (`DSICarKombi`, `DSIGeneralVehicleStates`, jeweils mit Zustand und Einheit). Sie zu senden heißt, in den Telefon-Treiber des Radios einzugreifen. Das ist nicht gebaut.
- **Tests:** die Entscheidung zwischen Menü und Auto in `night_host` (beide Richtungen, Menü gewinnt, keine Entscheidung, bevor der Wert des Autos bekannt ist), die neue Menüzeile in `MenuSettingsCheck`. Jeweils an einer absichtlich kaputten Kopie bewiesen.
- **Geänderte Programme:** `libmst2_eu_airplay.so` und `mst2-eu-rgi-hmi.jar` (darin steckt das Menü). **Update** von beta.41 bis beta.45 direkt mit Karte 1.

## beta.45 – 2026-12-30 – Datenschutz der Log-Ordner, Messung fragt den Debug-Schalter seltener

Nur am Rechner geprüft, noch auf keinem Radio gelaufen. In dieser Version geht es um den Datenschutz aller, die testen.

- **Datenschutz: Ein Log-Ordner enthält keine persönlichen Daten mehr.** Wir sind jede Datei durchgegangen, die auf eine Karte gelangen kann. Was wir gefunden und geändert haben:
  - **Straßennamen.** Die Arbeitsdatei der Pfeile (`mst2-eu-rgi.state`) enthält bei laufender Route den Namen der aktuellen Straße, der nächsten Straße und die ganze Anweisung. Beide Wege, Protokolle zu sichern (der Menüpunkt „Logs auf Karte speichern“ und die Tester-Karte), haben sie unverändert kopiert. Jetzt fehlen diese drei Zeilen (`street=`, `after=`, `say=`) in jeder Kopie. Die Datei im Radio bleibt, wie sie ist, die Pfeile brauchen sie.
  - **Position des Autos und Name des Telefons.** Die Tester-Karte hat auch das eigene Verbindungsprotokoll des Radios (`iap2.log`) kopiert. Darin stehen die Position des Autos (die GPS-Sätze, die das Radio dem Telefon schickt) und der Name des Telefons. Es wird nicht mehr kopiert.
  - **Systemprotokoll.** Das Systemprotokoll des Radios kann einzelne solche Positionszeilen enthalten (zwei in rund 31.000 gelesenen Zeilen). Diese Zeilen werden weggelassen, ebenso jede Zeile mit einer 17 Zeichen langen Folge in der Form einer Fahrgestellnummer. Der Menüpunkt schreibt das Systemprotokoll erst in den Speicher des Radios; auf die Karte kommt nur die gefilterte Kopie.
  - **Speicherabbilder.** Dateien abgestürzter Programme (`*.core`) können alles enthalten, was das Programm im Speicher hatte. Die Tester-Karte kopiert sie nicht mehr, sie vermerkt nur, dass es sie gibt.
- **Fahrgestellnummer (FIN):** In keiner der 2.464 Log-Dateien, die wir aus Autos haben, steht eine, und kein Teil dieses Pakets liest sie. Der Filter ist eine Vorsichtsmaßnahme.
- **Weiterhin geschrieben, mit Absicht:** der Softwarestand des Radios (zum Beispiel `MST2_EU_VW_P0879D`), die Version dieses Pakets, welche der zwei Kombi-Größen erkannt wurde, die Uhr des Radios, Zähler und feste Wörter. Das braucht man, um ein Protokoll zu lesen, und es ist bei jedem Auto dieser Art gleich.
- **Nur für den Besitzer des Autos:** Liegt im obersten Ordner der Tester-Karte zusätzlich die Datei `mst2-eu-debug-full`, werden das eigene Protokoll des Radios, das ungefilterte Systemprotokoll und die Speicherabbilder wie bisher kopiert. So ein Ordner ist privat. Niemals veröffentlichen.
- **Bitte ältere Log-Ordner und Archive löschen.** Ein Log-Ordner von einer Tester-Karte bis beta.44 kann das oben Genannte enthalten. Alte Ordner nicht weitergeben; wer einen an ein Issue gehängt hat, entfernt bitte den Anhang. Auch ältere Pakete bitte löschen, damit sie niemand versehentlich installiert.
- **Fehler in der Messung von beta.44 behoben:** Der Bildteil hat die Regel des Debug-Schalters bei jedem Durchlauf seines Arbeiters gefragt. Jede Frage zählt in dieser Regel, solange die Markierungsdatei noch nicht gefunden ist, und ein Teil ohne Uhr beendet die Suche nach einer festen Zahl von Fragen. So konnte die Suche nach `mst2-eu-debug` lange vor ihren drei Minuten enden, wenn die Karte spät bereit war. Jetzt wird die Regel alle zwei Sekunden gefragt, solange die Antwort offen ist. Die Zeiten der Messung sind wie in beta.44; der Alltag ohne Debug-Datei ist unverändert.
- **Tests:** eigene Tests für jeden Punkt oben, jeder einmal dadurch bewiesen, dass der Filter herausgenommen wurde (der Test muss dann scheitern): Straßenzeilen, Positionszeilen, 17-Zeichen-Folgen, überlange Zeilen, ein liegen gebliebenes rohes Systemprotokoll, Speicherabbilder, das eigene Protokoll des Radios und die späte Markierungsdatei in der Messung.
- Geänderte Programme: der Bildteil (`libmst2_eu_video_gate.so`) und das Oberflächen-Bündel (`mst2-eu-rgi-hmi.jar`). Alle anderen Dateien des Pakets sind die von beta.44.
- Update von beta.41, beta.42, beta.43 und beta.44 mit Karte 1.

## beta.44 – 2026-12-30 – Messung im Verlauf (nur mit Debug-Datei), Menü-Protokolle lesbar

- **Neu, nur mit der Debug-Datei `mst2-eu-debug`:** Der Bildteil schreibt alle zwei Minuten je eine Zeile zu Prozessorlast, Bildern und Verzögerung in `mst2-eu-measure.log` (Speicher des Radios). Die drei Messungen liegen 40 Sekunden auseinander, damit keine die andere verfälscht.
  - `cpu`: Prozessorzeit des NavigationServers, des Decoder-Programms und Leerlauf beider Kerne.
  - `pictures`: Einheiten vom iPhone, decodierte Bilder, neue Bilder am Encoder, Bilder des Encoders, längste Lücke, Arbeitszeit des Decoders.
  - `delay`: Zeit vom iPhone-Bild im Bildteil bis in den Puffer des Werks-Encoders (nur unser Anteil; Encoder, Leitung und Kombi sieht das Radio nicht).
- **Ohne Debug-Datei** wird davon nichts gelesen und nichts geschrieben (eigener Test). Im Bildweg selbst ist nur eine Subtraktion je Bild dazugekommen.
- **`tools/diagnose.cjs`:** neuer Abschnitt „Messung im Verlauf“ mit Mittelwerten, schwächsten zwei Minuten und Tabelle. **Fehler behoben:** Ordner, die aus dem Menü gespeichert wurden (`logs-from-menu/run-N`), fand das Werkzeug bisher gar nicht, weil die Dateien dort die Namen des Radios tragen; jetzt werden sie gelesen.
- Nicht gemessen: die Last des Grafikprozessors (keine verlässliche Stelle bekannt) und unser Teil im CarPlay-Programm.
- Der gemeinsame Speicherblock zwischen Bildteil und Decoder-Programm hat Version 4 (ein Feld am Ende dazu); beide Dateien kommen aus demselben Paket.
- Update von beta.41, beta.42 und beta.43 mit Karte 1. Nur am Rechner geprüft, noch auf keinem Radio gelaufen.

## beta.43 – 2026-12-30 – Boot-Schutz zählt kurze Starts nur noch bei einem Absturz

- **Warum:** Der Boot-Schutz zählte jeden Start, der keine 2 Minuten lief. Ein Auto, das das Radio im Stand immer wieder kurz aufweckt (Laden, Aufschließen), konnte so alle Teile abschalten, obwohl nichts abgestürzt war (Bericht aus Issue 7; beta.41 hatte die Grenze nur von 3 auf 12 angehoben).
- **Neu:** Das Radio legt bei einem Absturz selbst eine Datei ab (`/persistence/coredumps/<Programm>.core`). Hat der Start davor keine solche Datei für eines unserer vier Wirtsprogramme hinterlassen, wird er aus der Zählung zurückgenommen – höchstens neunmal in Folge ohne bestätigten Start. Danach zählt wieder jeder Start (Fehler ohne Absturzdatei werden so spätestens mit Start 22 gestoppt).
- **Unverändert:** Eine Absturzschleife stoppt mit dem dreizehnten Start. Der Probelauf nach der Installation (zwei Starts, der dritte schaltet ab). Das Journalformat. Lassen sich die Dateizeiten nicht lesen, gilt die alte Regel.
- Die Namen der Absturzdateien sind für NavigationServer und MediaHandler auf einem Radio gesehen; für CarPlay und mm-ipod sind sie angenommen.
- Update von beta.41 und beta.42 mit Karte 1. Nur am Rechner geprüft, noch auf keinem Radio gelaufen.

## beta.42 – 2026-12-30 – Update ohne Deinstallation (ab beta.41), Deinstaller für jede Version

Die Programme sind unverändert die von beta.41. Geändert sind nur Installer und Deinstaller.

- **Update an Ort und Stelle:** Ist beta.41 oder neuer installiert, aktualisiert `install.sh` des neueren Pakets, statt abzubrechen. Ablauf: Version und Softwarestand prüfen; die Sicherung der Originale auf dem Radio prüfen (sie wird nicht angefasst); neue Dateien neben die alten legen und prüfen; alle Teile über den Aus-Schalter abschalten; tauschen; Journale frisch (der nächste Start ist wieder ein Probelauf); Aus-Schalter weg. Die Einstellungen bleiben.
- **Die Sicherung der Originale wird nie überschrieben:** Das Update liest sie nur, legt vor dem Tausch eine zweite Kopie auf die Karte und vergleicht sie nach dem Tausch mit ihrem Zustand von vorher, bevor die Teile wieder eingeschaltet werden.
- **Stromausfall beim Update:** Die Teile bleiben aus, das Radio läuft wie ab Werk. Derselbe Lauf noch einmal führt das Update zu Ende.
- **Sprünge:** Ein Paket nennt in `stage.conf` (`UPDATE_FROM`), von welchen Versionen es aktualisiert. Alles andere wird abgelehnt, ohne etwas zu ändern: ältere Versionen (beta.40 und darunter), neuere Versionen, ein anderer Softwarestand, eine fehlende oder unpassende Sicherung, ein unklarer Zustand der Systemdateien. Dann gilt: erst deinstallieren.
- **Deinstaller für jede Version:** Er nahm die Originale schon bisher aus der Sicherung auf dem Radio und entfernte den ganzen eigenen Ordner. Neu: Im Persistenz-Speicher entfernt er jede Datei, deren Name mit `mst2-eu-` beginnt, auch solche, die erst eine spätere Version anlegt; die Schlussprüfung sucht danach genauso.
- **Tests:** `test/update.test.cjs` spielt Update, Ablehnungen, abgebrochenes Update und Deinstallation über Kreuz mit `/bin/sh` auf einem Nachbau durch. Gegenproben mit absichtlich kaputten Skripten schlagen an.
- **Name:** Installer, Deinstaller, Kartenbilder und Tester-Anleitung sagen jetzt „MST2 CarPlay AID“ wie das Projekt. Der Ordner auf dem Radio heißt unverändert `mst2-eu-carplay-maps`, damit Update und Deinstallation weiter passen.
- Nur am Rechner geprüft. Auf einem Radio ist noch kein Update gelaufen.

## beta.41 – 2026-12-30 – Boot-Schutz verträgt kurzes Aufwecken

Anlass ist ein Bericht aus einem Auto ([Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7)): Nach drei Stunden Standzeit waren Menü und Kombi-Karte weg und kamen nicht wieder. Das Start-Journal von danach liegt noch nicht vor; die Ursache ist also vermutet, nicht bewiesen.

- **Boot-Schutz:** Nach einer einmal bestätigten Installation sind jetzt zwölf unbestätigte Starts in Folge erlaubt (vorher drei), der dreizehnte schaltet ab. Grund: Ein Auto, das das Radio im Stand kurz aufweckt (Laden, Timer, App), startet es immer wieder für weniger Zeit, als unser Teil in der Oberfläche zum Hochfahren braucht. Solche Starts konnten weder bestätigt noch als „normal ausgeschaltet" erkannt werden, und der vierte schaltete alles ab, ohne dass etwas abgestürzt war. Der Probelauf direkt nach der Installation ist unverändert streng (zwei Starts, der dritte schaltet ab). Fehler einer Telefonverbindung fängt weiterhin die Stufenleiter der CarPlay-Haken.
- **Debug-Beschreibung berichtigt:** Die Datei `mst2-eu-debug` lässt die Teile nur sammeln. Auf die Karte kommen die Daten über den Menüeintrag, über die Karte des Tester-Pakets oder von Hand ([`docs/DIAGNOSE.md`](docs/DIAGNOSE.md)). Eine Karte, die nur aus diesem Repository gebaut ist, hat keinen Logger; das stand bisher nirgends.
- **Menü:** Die Meldung nach „Protokolle auf Karte" nannte einen falschen Ordnernamen; richtig ist `logs-from-menu`.
- **Aufgeräumt:** Die Kommentare zum Verbindungszähler im Bild-Teil beschrieben noch die alte Testfolge beim Ab- und Anstecken. Die Folge ist seit beta.36 aus; der Zähler bleibt, weil jede neue Verbindung damit frisch beginnt.
- **Neuer Dauertest am Rechner:** Der Bild-Teil wird 24-mal hintereinander ab- und angesteckt (Pausen von 0,3 bis 8 Sekunden, auch 0,3 Sekunden nach dem Anstecken wieder gezogen, auch mit „Stopp" vom Telefon). Nach jedem Durchgang muss das Bild wieder laufen und der Teil im Ausgangszustand sein. Bestanden; ein Fehler im Code wurde dabei nicht gefunden.
- Nichts davon ist in einem Auto gelaufen.

## beta.40 – 2026-12-30 – Zweiter Softwarestand P0883D

Die Bibliotheken und der Decoder sind Byte für Byte dieselben wie in beta.38 und beta.39. Im HMI-Bündel ist eine Stelle im Menü geändert (siehe unten). Für `P0879D` ändert sich am Verhalten nichts.

- **Neu: `MST2_EU_VW_P0883D` (MU 0883) wird unterstützt.** Eigene Zieldatei `targets/MST2_EU_VW_P0883D.json`, erzeugt mit `tools/make-target.cjs`. Der Vergleich der Original-Pakete ergab: gebaut am 22. Oktober 2021; die Teile für CarPlay, iPhone und Zielführung sind Byte für Byte gleich; die Programme, an denen wir andocken, unterscheiden sich nur im Baudatum; alle 18 Prüfungen der Andockstellen bestehen mit denselben Adressen; alle 19.400 Klassen der Bedienoberfläche haben dieselben Namen und Signaturen; `procman_core.cfg`, `iap2.cfg` und `bundles.properties` sind gleich. Anders ist nur `runHMI.sh` (die Versionsnummer in zwei Zeilen), darum trägt das Paket für 0883 eine eigene vorbereitete Fassung dieser einen Datei.
- **Menü auf 0883:** Das Menü hängte sich bisher nur an den Oberflächen-Stand von 0879 (`H29.319.115`). Jetzt auch an den von 0883 (`H29.319.120-202003251528`), so wie im Original-Menü von tetesh; dort nimmt die Kachel ihr Aussehen vom vorhandenen Werkseintrag. Die erlaubten Stände stehen in der neuen kleinen Klasse `SkinBuilds`, mit Test (`hmi/test-menuview.sh`, 14 Prüfungen). Gegenprobe: Das Bündel gegen die Klassenliste von 0879 und gegen die von 0883 gebaut ergibt dieselben Dateien.
- **Stand wird im Klartext geprüft:** Die vier Systemdateien von 0879 und 0883 sind gleich groß. Ein Radio hat beim Start kein `sha256sum`, der Installer verglich dort bisher nur Größen und hätte das Paket des anderen Stands angenommen. Jetzt steht in `stage.conf` die Zeile `EXPECT_HMI_VERSION`, und `install.sh` liest die Zeile `VERSION=…` aus der `runHMI.sh` des Radios (nur Shell, ohne Hilfsprogramm). Passt sie nicht: Abbruch, nichts wird geändert. Mit Tests, auch mit absichtlich kaputter Prüfung gegengeprobt.
- **Ein Paket für beide Stände:** Die SD-Karten tragen beide Fassungen und wählen selbst nach der Versionszeile in `runHMI.sh` des Radios. Danach prüft das gewählte Paket wie bisher jede Datei gegen seine Prüfsummen; passt etwas nicht, wird nichts geändert.
- **Nicht dabei für 0883:** die Community-Variante von `runHMI.sh` (NavIgnore). Für 0883 kennen wir keine; ein solches Radio wird abgelehnt.
- **Nur am Rechner geprüft.** Auf einem Radio mit 0883 ist das Paket nicht gelaufen.
- **README:** Baudaten von drei Ständen (0891: 2018-07, 0879: 2019-12, 0883: 2021-10), was in 0883 wirklich neu ist, und der Rat, den Stand nicht zu wechseln.

## beta.39 – 2026-12-30 – Klarere Bildschirme der SD-Karten, Doku neu

An den Teilen im Radio (Bibliotheken, Decoder, HMI-Bündel) ist gegenüber beta.38 **nichts geändert**; ihre Prüfsummen sind gleich.

- **SD-Karten des Tester-Pakets:** Während der Installation und Deinstallation zeigt das Radio jetzt eigene Bilder mit englischem Text: „PLEASE WAIT" (blau), „INSTALLATION COMPLETE" bzw. „UNINSTALL COMPLETE" (grün, mit den nächsten Schritten: Karte entfernen, Radio von Hand neu starten) und „STOPPED" (rot). Unser Bild ersetzt das Werksbild erst, wenn es wirklich läuft; sonst bleibt alles wie bisher. Nur am Rechner geprobt, an keinem Radio gelaufen.
- **Bauwerkzeug:** Der Kommentar am Kopf von `tools/build-stage.cjs` nannte `bildtest` den Standard. Das Ziel setzt `kette` (nötig für die Werks-Pfeile); der Kommentar sagt das jetzt. Kein geändertes Verhalten.
- **Dokumentation:** README und alle Seiten neu und kurz auf den heutigen Stand, Englisch zuerst; eine Grafik aller Wege in `docs/ARCHITECTURE.md`; ältere Texte in `docs/archive/`.
- **Aus einem Auto (zu beta.38):** Karte, Werks-Pfeile, Restentfernung und Ankunftszeit laufen an einem 12,3-Zoll-Kombi (Issue 7).

## beta.38 – 2026-12-28 – Zwei Fehler aus beta.37 behoben, Bildrate je Bildweg

**Nur am Rechner geprüft, in keinem Auto gelaufen.** Beide Fehler hat @orzech1994 beim Lesen von beta.37 gefunden (Issue 7); sie betreffen das 10,25-Zoll-Kombi.

- **Menü speicherte eine Bildrate, die niemand gewählt hat:** Speichern im Menü, bevor das Kombi erkannt war, schrieb `settings.fps=20` dauerhaft fest, auch wenn nur die Sprache geändert wurde. Auf dem 10,25-Zoll-Kombi blieb es danach bei 20. Jetzt wird die Bildrate nur gespeichert, wenn der Eigner selbst eine gewählt hat; sonst folgt sie Kombi und Bildweg.
- **Menü schrieb die Bildgröße in die Einstelldatei:** Eine Ansicht, die vor der Erkennung gewählt wurde, trug die Größe 800×480 bis zum nächsten Start. Jetzt schreibt das Menü nur noch die Ansicht (neuer Schlüssel `view`, 0 bis 3) und nie eine Größe; die Zahlen setzt der CarPlay-Teil aus dem erkannten Kombi ein.
- **Der direkte Weg prüfte die Bildgröße nicht:** Ein Strom mit der Größe des anderen Kombis wäre unverändert ans Kombi gegangen. Jetzt merkt sich der Videoteil die Größe aus dem Schlüsselbild und nimmt für diese Verbindung den Decoder, wenn sie nicht genau zum Fenster passt (Zähler `direct_size_refused`). Solange das Kombi nicht erkannt ist, wird nichts geändert.
- **Bildrate 10,25-Zoll-Kombi je Bildweg:** 12 Bilder/s über den Werks-Encoder (mehr reicht er nicht weiter), 15 mit „Bild direkt". beta.37 hatte 15 für beide; die stabilen 15er-Fahrten im Polo waren aber alle auf dem direkten Weg. Schaltet man dort „Bild direkt" um und hat keine eigene Bildrate gewählt, verbindet das Radio CarPlay neu, damit das Telefon die neue Rate erfährt. Das 12,3-Zoll-Kombi bleibt bei 20.
- **Doku:** `docs/SCHALTER.md` beschreibt die Werte ohne Datei je Kombi und Bildweg, den Schlüssel `view` und erstmals die zwei Bildwege mit ihren Zählern. Die Vergleichstabelle in der README ist nach den Hinweisen von @orzech1994 berichtigt (nur neue Bilder gezählt).
- **Tests:** eigene Tests für alle vier Punkte (Menü, Einstelldatei, Größenprüfung, Ablauf im Nachbau des Videoteils); jeder wurde gegengeprüft, indem der Fehler absichtlich wieder eingebaut wurde.
- **Nicht geändert:** Eine `settings.fps=20`, die beta.36/beta.37 oder ein älteres Menü schon gespeichert hat, bleibt stehen (sie ist von einer eigenen Wahl nicht zu unterscheiden). Abhilfe: im Menü einmal eine andere Bildrate speichern.

## beta.37 – 2026-12-28 – Nacharbeit zu beiden Kombis nach den Hinweisen aus Issue 7

**Nur am Rechner geprüft, in keinem Auto gelaufen.**

- **Bildrate 10,25-Zoll-Kombi:** ohne eigene Datei jetzt 15 Bilder/s statt 10. Mit 15 liefen die stabilen Fahrten im Polo (Hinweis von @orzech1994).
- **Unvollständige `display.conf`:** eine Datei, die nur einzelne Werte nennt (zum Beispiel nur `fps`), baut jetzt auf den Werten des erkannten Kombis auf. Bisher fiel sie auf feste 1010×376 zurück, was auf einem 12,3-Zoll-Kombi falsch war (Hinweis von @orzech1994).
- **FFmpeg-Änderung:** `native/delphi-qnx/feed/README.md` sagte noch, die Datei liege bei. Sie liegt nicht im Repository; dort steht jetzt der Link zur Datei im Fork und ihre Prüfsumme.
- **Tests:** das Decoder-Programm ist jetzt auch für das 10,25-Zoll-Fenster geprüft (`veprogram_host.c`); `host_test.sh` lässt die CMake-Tests von `native/video` und `native/rgi` mitlaufen, damit sie vor einem Push nicht mehr fehlen können.
- **Ausgewertet, ohne Änderung am Programm:** die Zähler aus allen Anhängen von Issue 7 (sieben Fahrten im Polo). In allen steht die Puffergröße 577.536 Byte.

## beta.36 – 2026-12-28 – Beide Kombis in einem Paket (AID 1 und AID 2)

**Nur am Rechner geprüft, in keinem Auto gelaufen.**

- **Erkennung:** Der Videoteil erkennt das Kombi an der Größe des Eingabepuffers des Werks-Encoders: 576.000 Byte = 12,3 Zoll (AID 1, Fenster 800×480), 577.536 Byte = 10,25 Zoll (AID 2, Fenster 1010×376 in Zeilen zu 1024 Byte). Beide Größen sind in Autos gemessen (Issue 7 und unsere Fahrt mit beta.28). Bei jeder anderen Größe wird nichts geschrieben, die Werkskarte bleibt.
- **Fenster zur Laufzeit:** Decoder-Programm und Videoteil arbeiten mit dem erkannten Fenster. Jedes fertige Bild trägt die Größe, für die es eingepasst wurde; ein Bild für das andere Fenster wird nie gezeigt (das kommt höchstens einmal direkt nach der ersten Erkennung vor).
- **Gemerkt:** Das Ergebnis steht in `/dev/shmem/mst2-eu-aid` und bleibt in `/persistence/mst2-eu-aid` (eine Ziffer, 1 oder 2). Der nächste Start beginnt damit gleich richtig. Die Deinstallation entfernt die Datei.
- **Bildgröße fürs Telefon:** Ohne eigene `display.conf` bietet der CarPlay-Teil dem Telefon die Werte des erkannten Kombis an (12,3 Zoll: 800×480, 20 Bilder/s; 10,25 Zoll: 1010×376, 10 Bilder/s, die im Polo gefahrenen Werte). Der Installer schreibt deshalb keine `display.conf` mehr vor und entfernt eine, die genau einer früheren Voreinstellung entspricht. Eine selbst geänderte Datei bleibt und gilt.
- **Menü:** „Ansicht" und „Bilder pro Sekunde" schreiben die Werte des erkannten Kombis.
- **Vor der ersten Erkennung** (Neuinstallation, bis die Karte einmal im Kombi lief) gilt das 12,3-Zoll-Fenster. In einem Auto mit 10,25-Zoll-Kombi ist das Bild der ersten Verbindung deshalb eingepasst statt genau passend; ab der nächsten Verbindung stimmt es.
- **Neue Zähler:** `feed_window_kind` (0 = noch nichts erkannt, 1, 2), `feed_window_changes`, `display_cluster_kind`.
- **README:** Liste der geeigneten Radios und Kombis neu geschrieben.
- **Test korrigiert:** `native/video/tests/feed_test.c` prüfte in beta.35 noch die Puffergröße des 10,25-Zoll-Kombis und schlug fehl (gemeldet von @Hates1209 in Issue 7). Er prüft jetzt beide Größen. Der Fehler lag nur im Test, nicht im Programm.

## beta.35 – 2026-12-28 – Eine Fassung: der im Auto erprobte Stand, Pfeil-Startpfad als Standard

Diese Fassung ist am Rechner gebaut und geprüft. Im Auto gelaufen ist **nicht dieses Paket**, sondern der Quelltext, aus dem es besteht: in einem Polo mit 10,25-Zoll-Kombi (Fork [`orzech1994/mst2d-carplay-aid`](https://github.com/orzech1994/mst2d-carplay-aid), Stand `784a7e9`) und, mit dem Fenster 800×480, in einem Passat mit 12,3-Zoll-Kombi `3G0 920 795 B` (Bericht in [Issue 7](https://github.com/Matze89x/mst2d-carplay-aid/issues/7)). Im Auto des Projekteigners (`5NA 920 791 B`) ist beta.35 noch nicht gelaufen.

- **Übernommen aus dem Fork** (dort im Auto erprobt): Bau mit `-mno-unaligned-access` für alle Bibliotheken; Warteschlange für acht Bildeinheiten und Rückgriff auf die letzten Einheiten; 1:1-Kopie, wenn das Telefonbild schon die Fenstergröße hat; ein stehendes Bild bleibt gültig, solange das Telefon sich meldet; Decoder mit NEON und eigener Farbwandlung, eine Stufe unter CarPlay; Karteneinstellungen ohne Abstecken (`showUI` mit der Kennung des Kombi-Displays, dann ein Schlüsselbild); Zoom und Kartenansicht vom Lenkrad; Pfeile und Texte auch ohne CarPlay-Karte; Titelbild über den Bildserver `4700002`; CarPlay auf dem MEDIA-Bildschirm, Play/Pause; Menü mit Polnisch, weniger Einträgen und „Protokolle auf die Karte"; das Protokoll des iAP2-Treibers wird bei 4 MB geleert; Nachtmodus-Haken aus der Bibliothek selbst.
- **Ein Weg statt Testfolge:** jede Verbindung läuft über den Werks-Encoder, der Decoder läuft als eigenes Programm mit NEON und Absturzschutz.
- **Fenster des 12,3-Zoll-Kombis:** 800×480, sichtbarer Teil 127/52/546/346, 20 Bilder/s als Voreinstellung, auch im Menü (dort bisher 10 und die Maße des 10,25-Zoll-Kombis). Die Ansichten „mehr Karte" und „mittig" sind für dieses Fenster gerechnet, nicht im Auto gesehen. Das 10,25-Zoll-Kombi (1010×376) wird von dieser Fassung **nicht** bedient; dafür ist der Fork da.
- **Pfeile – Ursache gefunden:** Das Relais, das die Anweisungen des Telefons liest, läuft nur mit dem Startpfad `kette` (Bibliothek am MediaHandler). Der Standard des Bauwerkzeugs war `bildtest`, ohne diese Bibliothek. Ein so gebautes Paket kann keine Pfeile zeigen: die Zustandsdatei entsteht nie (`state_reads_ok=0`, `state_reads_failed` zählt hoch, keine Datei `mst2-eu-stage-rgi.txt`). So war es bei unserer Fahrt mit beta.28. **Ab jetzt ist `kette` der Standard des Ziels.** Zweite Bedingung: Bei der Kartenansicht „mit Anweisungen" zeichnet das Telefon die Anweisungen selbst; die Werks-Pfeile gehören zur Ansicht „nur Karte".
- **Debug-Schalter:** Zähler-Dateien, Ereignisprotokoll, Spuren und Fahrt-Aufzeichnung entstehen nur noch, wenn auf der SD-Karte eine Datei `mst2-eu-debug` liegt (geprüft in den ersten drei Minuten nach dem Start). Ohne die Datei schreibt die Erweiterung keine Debug-Daten. Einzelheiten in [`docs/SCHALTER.md`](docs/SCHALTER.md).
- **Aufgeräumt:** Die Teststufen und die Versuchsschalter des Bild-Decoders sind ganz entfernt (Videoteil, Menü, `tools/stufen.cjs`); es gilt eine feste Einstellung. Die versteckte Menüseite des Forks ist entfernt. Der Zurück-Pfeil im Menü wird immer gezeichnet (der Ladeversuch einer Bilddatei, die dieses Projekt nie installiert, meldete auf jedem Skin einen Fehler). Der Ordner von „Protokolle auf Karte" heißt `logs-from-menu/run-N`.
- **Entfernt:** das README des Forks und seine polnische Fassung, sein Werkzeug für ein Release-ZIP, die FFmpeg-Änderung als Datei (sie wird beim Bau als `FF_PATCH` angegeben, nichts von FFmpeg liegt im Repository).
- Tests: der Bereichstest des Bildes folgt jetzt dem Fenster des Baus; der Farbtest läuft nur auf x86-64 und wird sonst übersprungen.
- **Danke** an alle, die mitgeholfen haben: [@orzech1994](https://github.com/orzech1994) für den Fork mit 13 Fahrten und den Befunden dazu, [@Hates1209](https://github.com/Hates1209) für den ersten Lauf mit einem 12,3-Zoll-Kombi und den genauen Bericht, [@costyn33l](https://github.com/costyn33l) für die FFmpeg-Änderung und die Ideen aus seinem Projekt, und [tetesh](https://github.com/tetesh/mst2-delphi-mod) für das Menü. Dieses Projekt kommt nur voran, weil jeder seine Ergebnisse offen teilt.

## beta.34 – 2026-12-26 – Decoder als eigenes Programm, Teststufen mit Ergebnisliste

Nur am Rechner geprüft, nicht im Auto. Das Decoder-Programm ist in keinem Radio gelaufen.

- **Decoder als eigenes Programm** (`mst2-eu-decoder`, `native/delphi-qnx/feed/ve_program.c`): Der Videoteil im NavigationServer startet es, reicht ihm die Bilder des Telefons über einen gemeinsamen Speicher und holt die fertigen Fensterbilder (800×480) dort ab. Ein Fehler im Decoder beendet nur dieses Programm; der NavigationServer läuft weiter.
- **Wächter:** Zählt das Programm drei Sekunden nicht weiter, gilt es als beendet und wird mit dem nächsten Bild neu gestartet, nach einem Lauf mit NEON ohne NEON. Nach fünf Enden, oder wenn es zweimal gar nicht anläuft, übernimmt der Decoder im NavigationServer bis zum nächsten Start des Radios. Ein hängendes Programm beendet sich selbst (Alarm nach 5 s), ebenso eines, dessen NavigationServer weg ist (10 s).
- **Teststufen** im Menü (Seite „Versuche“, „Teststufe Kartenbild“) und als Datei `feat-stage`: Automatik und fünf feste Kombinationen, umschaltbar ohne neue Karte, wirksam ab dem nächsten Bild. Tabelle in `docs/SCHALTER.md`.
- **Ergebnisliste je Stufe:** `/dev/shmem/mst2-eu-stage-stufen.txt` (Sekunden mit Bild, Bilder, Abstand zwischen zwei Bildern, Ruckler über 200 ms, Daten zum Kombi, Decoder-Fehler, Programm-Enden). `node tools/stufen.cjs <Ordner>` liest sie und nennt die Stufe, die am besten lief.
- Installer: sechste Datei `mst2-eu-decoder` (geprüft wie die anderen, bei der Deinstallation entfernt). Ein Paket ohne die Datei bleibt gültig.
- Neue Zähler `feed_ext_*`, `feed_stage`, `feed_gap_*` in der Diagnose.

## beta.33 – 2026-12-26 – Vier Schalter zum Durchtesten des Bild-Decoders

Die übrigen Unterschiede aus `docs/VERGLEICH_AANAV.md` sind eingebaut und einzeln schaltbar (Menü, Seite „Versuche“, und `docs/SCHALTER.md`). Nur am Rechner geprüft, nicht im Auto.

- **Bild vorab verkleinern** (ab Werk an): das Telefonbild wird im Decoder-Faden auf 800×480 gebracht; der Faden des Werks-Encoders kopiert nur noch.
- **Datenbremse** (ab Werk aus, Menü: 3500 kbit/s): geht zu viel zum Kombi, bleibt das gezeigte Bild länger stehen.
- **Absturzschutz** (ab Werk an): ein Fehler im Decoder wird abgefangen, die Werkskarte bleibt; nach drei Fehlern bleibt der Decoder bis zum nächsten Start aus.
- **Schneller Decoder mit NEON** (ab Werk aus, nur mit Absturzschutz): braucht einen Bau mit geändertem FFmpeg, siehe `native/delphi-qnx/feed/README.md`.
- Neue Zähler `feed_*` in der Diagnose. Der Decoder läuft weiter im NavigationServer; ein eigenes Programm dafür gibt es noch nicht.

## beta.32 – 2026-12-26 – Korrekturen am Bild-Decoder

Korrekturen am Bild-Decoder nach dem Vergleich mit einem anderen Projekt auf derselben Radio-Software (`docs/VERGLEICH_AANAV.md`; kein Code übernommen). Nur am Rechner geprüft, nicht im Auto.

- **Fehler behoben:** Der Decoder holt seinen Speicher nicht mehr über die ausgerichtete Anforderung der C-Bibliothek des Radios (dort als Absturzursache nach einigen Minuten gemeldet), sondern über eine eigene Schicht auf einfachem `malloc` (`native/delphi-qnx/feed/ve_mem.c`). Die Prüfung `verify.sh` lässt `posix_memalign` nicht mehr zu.
- **Fehler behoben:** Helligkeitsbereich des iPhone-Bildes (0–255) wird auf den des Kombis (16–235) umgerechnet.
- **Sicherheit:** Die Bildübergabe im NavigationServer lässt nur noch einen Faden zur Zeit hinein.
- Bau: FFmpeg mit `--disable-fast-unaligned`; der Decoder-Bau bricht bei Thumb-Code ab.
- Noch offen: Decoder als eigenes Programm, NEON, Verkleinern außerhalb der Übergabe, Datenbremse.
