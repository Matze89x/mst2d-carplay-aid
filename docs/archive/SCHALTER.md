# Switches, option files and journals (from beta.25)

**Archive: full text as of beta.38, kept for reference; parts describe older versions. / Archiv: Volltext Stand beta.38, zum Nachschlagen; Teile beschreiben ältere Fassungen.** Deutsch: [weiter unten](#deutsch).

This list says **which files the project reads or writes**, where they live, what they do and what applies when they do not exist. It was read from the sources
(`native/delphi-qnx/src` and `include`, `installer/`), not from memory. All switches are **files**: switching on means creating the file, switching off means removing it
(or, where stated, writing a particular first character). None of this is needed to drive: **without any file** everything runs in its default setting.

**Honest status:** the names and rules are checked against the source and covered by host tests. That each of these files acts in the radio as described has **not** been shown
in a vehicle for every single one. The project modifies startup files of the radio; the uninstall card remains the way back.

## Where the files live

| Place | Property |
|---|---|
| `/dev/shmem/` (the radio's RAM) | **gone after every switch-off**; quick for trying things over Telnet, changes nothing permanent |
| `/extbin/apps/mst2-eu-carplay-maps/` (own folder in the radio) | **stays**; the installed parts live there too. To write, `/extbin/apps` must be mounted writable (`mount -uw /extbin/apps`) |
| `/persistence/` | **stays**; only the journals and the log of the protection (below) and the off switch `mst2-eu-off` live here |
| SD card (`/sdc1`, else `/sdc0`) | read at every start while the card is inserted |

## Option files for the cluster display (RAM first, then the persistent copy)

Read at every `/info` request and every 0.5 seconds while a session runs; a change builds the address again and sends it to the iPhone (showUI with the id of the cluster display, then one key frame; after the map alone the iPhone draws the instruction card with its next announcement). `/dev/shmem/mst2-eu-<name>` is read
**first** (even if its content is not understood), **otherwise** `/extbin/apps/mst2-eu-carplay-maps/<name>`. A file that does not exist means: default.

| Name | Content (the first character counts, case does not) | Default |
|---|---|---|
| `cards.mode` | `c` = instruction cards, `m` = map (also the words `cards`, `map`) | instruction cards |
| `eta.mode` | `1`/`y`/`j`/`t`/`on` = show the arrival time, `0`/`n`/`f`/`off` = do not (only effective with instruction cards) | on |
| `speedlimit.mode` | like `eta.mode`, for the speed limit (from beta.46 also in the menu, page "Map") | off |
| `layout.mode` | `t` = top, `l` = left, `r` = right (only effective with instruction cards) | top |
| `carplay.cluster` | starts with `off`: the second display is **not offered at all** to the iPhone, the radio answers as from the factory. The arrows and texts of the radio reach the cluster all the same (`mst2-eu-feat-arrows`), `mst2-eu-instructions` says `native` then (checked in the car, 2026-12-27) | offered |

The instruction cards are the default (reference behaviour). They can lower the frame rate of the iPhone a lot (measured by other projects); `cards.mode` = `m` switches to the map. With cards `mst2-eu-instructions` says `carplay`: the HMI then publishes no arrows of its own.

## Numbers of the cluster display (from beta.26)

The numbers the radio names to the iPhone in `/info` for the cluster (size in pixels, in millimetres, safe area, highest frame rate) are no longer fixed in the program. The iPhone chooses profile, level, picture size and the number of reference pictures of its video stream from them. **Without a file** the numbers of the recognised cluster apply (see "Cluster recognition"):

| Cluster | Pixels | Millimetres | Safe area | Pictures/s |
|---|---|---|---|---|
| 12.3 inch (AID 1), also while the cluster is not recognised yet | 800 × 480 | 193 × 116 | 127/52/546/346; with the speed limit sign switched on, from beta.48: 127/108/546/290 | 20 |
| 10.25 inch (AID 2), picture through the factory encoder | 1010 × 376 | 244 × 91 | 0/38/1010/262 | 12 |
| 10.25 inch (AID 2), switch "Picture directly" on | 1010 × 376 | 244 × 91 | 0/38/1010/262 | 15 |

Why 12 and 15 (from beta.38): through the factory encoder only about 12 pictures a second reach the 10.25 inch cluster, whatever the phone sends (measured in a Polo, issue 7). Asking for more would only mean decoding pictures nobody sees. The direct way was driven there with 15. For the 12.3 inch cluster there is no such measurement yet, it stays at 20.

The factory stream of this cluster is measured at 800 × 480.

The file is called `mst2-eu-display.conf` (`display.conf` in the persistent folder). It is looked for in this order, **the first one that exists decides** (even if it is refused, then the standard applies):

1. `/dev/shmem/mst2-eu-display.conf` (RAM, for trying things over Telnet, gone after switch-off)
2. `/sdc1/mst2d-carplay-aid/mst2-eu-display.conf`, else `/sdc0/mst2d-carplay-aid/mst2-eu-display.conf` (the same folder as `mst2-eu-ts.conf`)
3. `/extbin/apps/mst2-eu-carplay-maps/display.conf` (stays in the radio)

It is read at **every `/info` request**, so at the start of every connection; a change applies from the next connection. Saving in the menu of the AID2 build makes the radio connect CarPlay again by itself.

Format as for `mst2-eu-ts.conf`: one line `key=value`, `#` starts a comment, blanks around key and value do not matter, keys are lower case, values are **plain decimal numbers only** (no sign, no hex number, no comment behind the value):

| Key | Meaning | Range | when left out |
|---|---|---|---|
| `width`, `height` | size in pixels | 160 to 2048 each | the number of the recognised cluster |
| `mm_w`, `mm_h` | size in millimetres | 20 to 1000 each | the number of the recognised cluster; with `width`/`height` from the pixels at the density 1010 pixels : 244 mm |
| `safe_x`, `safe_y`, `safe_w`, `safe_h` | safe area inside the display | must lie completely inside the display, width and height at least 1 | the number of the recognised cluster; with `width`/`height` the whole display (**all four or none**) |
| `fps` | highest frame rate offered | 1 to 20 | the number from the table above |
| `view` (from beta.38) | the view from the menu: 0 = normal, 1 = vehicle centred, 2 = more map, 3 = both | 0 to 3 | 0 |

**What the menu writes (from beta.38):** only the view and, if the owner chose one, the frame rate, for example `# view=k fps=auto` / `view=1`. Never a picture size: the CarPlay part puts the numbers for the view on those of the recognised cluster. So a file saved before the recognition cannot carry the size of the other cluster. Keys beside `view` count after it. A frame rate nobody chose is not stored permanently either; it goes on following the cluster and the picture way.

**Strict:** if any line is wrong (unknown or repeated key, a line without `=`, a value that is not a plain number or is outside its range, only some of the four `safe_*`, a safe area outside the display, more than 1024 bytes), the **whole file is refused**: the standard applies and the event log names the reason and the line (`display file mst2-eu-display.conf REFUSED …`). A file is never applied half. The numbers that were really offered are in the log as the line `display offered: px=…` and as the `display_*` counters in `hook_mst2-eu-stage-airplay.txt` (`display_file_source`: 0 no file, 1 RAM, 2 `/sdc1`, 3 `/sdc0`, 4 persistent copy; `display_file_state`: 0 no file, 1 applied, 100 + number = refused).

**To get the earlier numbers (up to beta.25) back**, create this file:

```
# the numbers offered up to beta.25
width=1010
height=376
mm_w=244
mm_h=91
safe_x=0
safe_y=58
safe_w=1010
safe_h=248
fps=20
```

What the iPhone then really sends as video stream is shown, at the first picture of every session, by the line `phone stream, first picture: profile=… constraint_flags=… level=… size=WxH coded=WxH ref_frames=…` in the event log (numbers only, no picture data; counters `phone_sps_*`). The factory stream of the cluster is measured as Baseline (profile 66), level 3.1 (`level=31`), 800 × 480, one reference picture.

## Switches in RAM (only until switch-off)

| File in `/dev/shmem/` | Effect | Default |
|---|---|---|
| `mst2-eu-feat-night` | colours of the map (AID2 build; menu "Map colours"): `day` = always day, `night` = always night, `auto` or no file = the day/night design of the car, as the radio reports it (from beta.46; before: position of the sun by the clock of the car); `0` = send nothing; `test` = colour test (`dcc_colour.h`): every connection offers the display in another form, tries seven steps and stores one picture of the map for each (`mst2-eu-colour-<round><step>.h264`, what happened in `mst2-eu-colour.log`), at most six rounds per start of the radio. Not checked in a vehicle | automatic |
| `mst2-eu-feat-appear` | From 0.5.3.17 off as delivered; only a file starting with 1 turns it on. Separate appearance of the map on the second display (AID2 build, `dcc_appear.h`): four fields in the display description of `/info` (`uiAppearanceMode`, `uiAppearanceSetting`, `mapAppearanceMode`, `mapAppearanceSetting`) and the commands `mapAppearanceUpdate` and `uiAppearanceUpdate`, value as for `mst2-eu-feat-night`. `0` = both off. Reason: in the car the iPhone accepted `setNightMode` day (status 0) and drew the map dark all the same. In the car (2026-12-27, in the evening) it accepted these commands too, and the map stayed dark | on |
| `mst2-eu-feat-mode` | first character `0`: the option files above are **not** read, the address stays the plain old one | on (no file) |
| `mst2-eu-rate.budget` | a number (kbit/s, 800 to 12000) sets the receive limiter; `0` or `off` switches it off | 6000 (AID2 build, no file; off before) |
| `mst2-eu-carrier.off` | file exists: the video part uses its own stream instead of the factory stream with exchanged packets | factory stream as carrier |
| `mst2-eu-gop.off` | file exists: the picture history (it fills lost pictures from the history) is neither written nor read; the old way applies again: ask for a key frame | on (no file) |
| `mst2-eu-navproxy.off`, `-cpproxy.off`, `-recovery.off`, `-mapowner.off` | file exists: the respective part of the HMI bundle (navigation gate, CarPlay gate, cluster recovery, map owner) stands down within about 2 s | parts work |
| `mst2-eu-mapowner.events` | file exists: the map owner uses the plain radio events instead of the map interface | interface |
| `mst2-eu-rgi-nosend` | file exists: the route-guidance sender sends nothing | sends |
| `mst2-eu-feat-arrows` | **arrows in the cluster (from beta.25):** first character `0` = **off**, any other character, an empty file or no file = on. Off means: the relay publishes `active=0` (route and cache untouched), the sender sends no start request 0x5200, the HMI publishes nothing and takes back once what it had shown; the symbol parade (below) is locked then. The relay reads the file at most once per second, the sender at most once per second, the HMI every 2 s; none of it blocks. The picture of the iPhone is not touched. Counters: `switch_off_active` and `switch_changes` (relay, sender), `switch_off_active` (HMI); when evaluating, switching it off can be counted as silence in the HMI (`clears_silence` instead of `clears_switch`, because the relay reports `active=0` before the HMI; [`PFEILE.md`](PFEILE.md), "Known peculiarities"). **The file lives in RAM only:** after every restart of the radio it is "on" again, and a Telnet session is needed every time to switch it off; without Telnet only the self switch-off of the arrow part (5 errors in 60 s) and the kill switch (`mst2-eu-disable`) are left, and the latter switches **everything** off, not only the arrows | on (no file) |
| `mst2-eu-feat-turnto` | **street line in the cluster (from beta.25):** first character `c` = the **current** street first, any other character or no file = the street the step leads into first (each falls back to the other line, then to the last non-empty one). The HMI reads the file every 2 s. Counters: `turnto_mode` (0 target, 1 current), `street_fallback_used` | target street (no file) |
| `mst2-eu-rgi-infoschema` | first character `a`/`b`/`c`: description of the second display in schema A, B or C (for tests only; after removal A applies again) | A |
| `mst2-eu-rgi-url` | first character `b`/`m`/`c`: base address, map or instruction cards (for tests only) | from the option files |
| `mst2-eu-disable` | file exists: **all parts stand down** (the kill switch; the HMI bundle within about 2 s). The same file is created by the tripping of the boot protection at every boot with phase `T` | parts work |

For trying things over Telnet, for example: `echo 12000 > /dev/shmem/mst2-eu-rate.budget` (acts at the next refresh, about every 2 s) or `: > /dev/shmem/mst2-eu-carrier.off`.
After the next switch-on everything is as before.

## Two picture ways: factory encoder or directly (menu "Picture and speed")

- **Default, switch off:** the phone picture is decoded and written into the input buffer of the factory encoder. The picture is always fitted to the window of the cluster.
- **Switch "Picture directly, no conversion" on** (file `/dev/shmem/mst2-eu-feat-direct`, written by the menu and put back after every start): the phone's video stream is carried unchanged in the factory stream to the cluster. Least load for the radio. Driven in a car only with the 10.25 inch cluster so far.
- **The direct way goes back to the decoder by itself**
  - when the picture breaks off six times within a minute (until the switch is turned off and on again), and
  - (from beta.38) when the phone's stream has not exactly the size of the cluster window (800 × 480 or 1010 × 376). That holds for this one connection; the next one is tried directly again. It can happen on the first connection after an installation, while the cluster was not recognised yet, or with an own `display.conf`. While the cluster is not recognised nothing is checked and nothing is changed.
- **Checking:** counters in `/dev/shmem/mst2-eu-stage-gate.txt`: `feed_way_now` (0 = factory encoder, 1 = directly), `direct_size_refused` (how often the size did not fit), `direct_size_refused_now`, `direct_stream_width`, `direct_stream_height`; in the CarPlay part `display_direct`. Counters of the direct way: `/dev/shmem/mst2-eu-carrier.state`. The debug file must be on the card for that.
- Source: `native/video/include/dcc_directfit.h`, `native/delphi-qnx/src/video_gate.c`. The size check is checked on a computer only.

## Cluster recognition: AID 1 or AID 2 (from beta.36)

There is no switch for this, the mod recognises the cluster by itself.

- **By what:** the size of the factory encoder's input buffer in the radio. 576,000 bytes = 12.3 inch (window 800×480), 577,536 bytes = 10.25 inch (window 1010×376, rows of 1024 bytes). Any other size: nothing is written, the factory map stays.
- **Where the result is:** `/dev/shmem/mst2-eu-aid` (for the running parts) and `/persistence/mst2-eu-aid` (kept over switch-off). Content: one digit, `1` or `2`.
- **What depends on it:** the window of the decoder program and the video part; the numbers offered to the phone without a `display.conf`; the numbers for the "View" of the menu and the frame rate without an own choice.
- **Overruling by hand:** an own `mst2-eu-display.conf` (see above) still comes first, but only for the numbers sent to the phone. The window in the cluster always follows the buffer.
- **Checking:** counters `feed_buffer_bytes`, `feed_window_kind`, `feed_window_changes` (video part) and `display_cluster_kind` (CarPlay part); the debug file must be on the card for that.
- Source: `native/video/include/dcc_feed.h`, `native/delphi-qnx/include/dcc_aid.h`, `native/delphi-qnx/src/ve_feed.c`. Checked on a computer only.

## Debug switch: logs only with a marker file (from beta.35)

Without the marker the mod writes **no debug data**: no counter files (`mst2-eu-stage-*.txt`), no event log, no traces, no record of the drive.

- **Switching it on:** put a file named `mst2-eu-debug` (or `mst2-eu-debug.txt`, any content, may be empty) into the top folder of the SD card and insert the card before the radio is switched on. For a test without a card `/dev/shmem/mst2-eu-debug` counts as well.
- **When it is looked for:** every part looks for the file from its start on, at most every two seconds, for three minutes (the card is mounted some time after the start). Found once, writing stays on until the radio is switched off. Not found: off until the next start. A card inserted later switches nothing on.
- **What is kept from the start:** events from the time before the file is found are held in memory for a moment and written when it is found. Lines of the small logs (`rgi.log`, `rgi.trace`, `ap.log`, `colour.log`, the capture of the factory stream) from that time are dropped.
- **What the switch covers:** `mst2-eu-stage-*.txt`, `mst2-eu-stage-events.log`, `mst2-eu-hmi-events.log`, `mst2-eu-hmi.trace`, `mst2-eu-keys.log`, `mst2-eu-rgi.log`, `mst2-eu-rgi.trace`, `mst2-eu-factory-ts.log`, `mst2-eu-colour.log`, `/persistence/mst2-eu-ap.log`, `/persistence/mst2-eu-drive.log`.
- **What it does not touch:** files the parts need to work (`mst2-eu-rgi.state`, `mst2-eu-carrier.state`, `mst2-eu-rate.state`, `mst2-eu-instructions`, the switches `mst2-eu-feat-*`, the journals of the boot protection).
- **Consequences without the marker:** "Save logs to card" in the menu finds little to copy. The logging card needs the marker file too, otherwise it copies empty folders.
- Source: `native/delphi-qnx/include/dcc_stage.h` (`dcc_debug_state`), `hmi/src/mst2/eu/cluster/Debug.java`. Checked on a computer only.

## Picture decoder: one fixed setting (from beta.35)

The test stages (beta.34) and the four experiment switches (beta.33) are gone; the files `feat-stage`, `feat-extern`, `feat-prescale`, `feat-limit`, `feat-guard` and `feat-neon` are no longer read. Always in force: the decoder as a program of its own (`mst2-eu-decoder`), NEON routines, crash guard, the picture is fitted to the window on the decoder side, no data limit. The watcher steps back by itself: when the program ends with NEON it starts again without NEON; after five ends, or two starts that never came to life, the decoder inside the NavigationServer takes over until the next start of the radio. Counters in `/dev/shmem/mst2-eu-stage-gate.txt`: `feed_ext_*`, `feed_put*`, `feed_gap_*`, `feed_buffer_bytes`, `feed_buffer_stride`.

## Title, cover art and menu (from beta.30/beta.31)
Checked on a computer only, never run in a radio.

| File | Effect |
|---|---|
| `/dev/shmem/mst2-eu-feat-nowplaying` | first character `0`: title/artist/album are not written to the cluster (it stays "Apple CarPlay"); this also switches the cover art off. File missing: on. |
| `/dev/shmem/mst2-eu-feat-cover` | first character `0`: no cover art; source and handle go to the cluster as the radio made them. File missing: on. |
| `/dev/shmem/mst2-eu-feat-lines` | first character `e`: a long instruction in one line, cut after 76 bytes. Otherwise: in parts of at most 28 characters, each for 3 s in the same line. |
| `/dev/shmem/mst2-eu-feat-mediascreen` | first character `0`: the MEDIA screen and the MEDIA key stay as they are. Otherwise, only while CarPlay is connected: title, artist, album and cover from the iPhone, the progress bar and the right state of the play/pause button (checked in the car, 2026-12-27); the MEDIA key does not take the sound away from CarPlay; a USB button without a stick can be chosen and stands for the iPhone (the way back from CD or SD); next, back, pause and play of the MEDIA screen go to the iPhone. SD, CD, Bluetooth and a real stick stay with the radio. |
| `/dev/shmem/mst2-eu-feat-playkey` | first character `0`: the keys stay as the radio describes them to the iPhone. Otherwise (checked in the car, 2026-12-27): the button device of the radio gets play, pause and play/pause, and MEDIA/USB and the buttons of the MEDIA screen send them. Counts from the next connection. |
| `/dev/shmem/mst2-eu-feat-autoscreen` | when the CarPlay screen opens: `o` (default) = only when connecting and with the APP key, with the tile of the main menu and back from climate or vehicle, also not when the sound source changes from CD or radio to USB (CarPlay) (`ScreenDoor`: every change of the main screen goes through it and is in the event log as `screen door`); `i` = with Siri and calls too, `f` = as from the factory. Checked in the car (2026-12-27). When the iPhone begins to play while the radio is heard, the MEDIA screen with USB for the iPhone comes instead of the radio (checked). While a CD or card is heard, the MEDIA screen stays and USB stands for the iPhone; when the iPhone holds the sound and the radio has no sound connection for it, the radio takes it back after 4 s (checked in the car, 2026-12-27: switching works, now and then with a short moment of confusion). |
| `/dev/shmem/mst2-eu-feat-viewkey` | the OK key on the steering wheel changes between the map with instructions and the map alone: `h` (also without a file) = hold OK, `d` = OK twice, `x` = off. Only with the iPhone connected. All keys that reach the radio are in `/dev/shmem/mst2-eu-keys.log`. |
| `/dev/shmem/mst2-eu-night.clock` | gone with beta.46 (up to beta.45: position of the sun by the clock of the car). Not written and not read any more. |
| `/dev/shmem/mst2-eu-map.lost` | only written by the CarPlay part: `1` = the iPhone sends no map picture in spite of six questions (the cluster then shows the factory map again), `0` = the picture is there. |
| `/persistence/mst2-eu-drive.log`, `.1` | only written: record of the last drive and of the one before, at most 200 KB together. Written when the ignition goes off and at breaks, at most every 5 minutes and 6 times per start. The uninstall removes them. |
| `/dev/shmem/mst2-eu-hmi-events.log` | only written: the events of the HMI part alone, up to 60000 bytes. |
| `/dev/shmem/mst2-eu-menu-language` | language of the menu: `auto` (the one of the radio), `pl`, `en`, `de`. |
| `/dev/shmem/mst2-eu-menu.off` | file present: the tile "CarPlay AID" is taken out of the main menu and not put back. |
| `/persistence/mst2-eu-menu.conf` | the settings saved in the menu; they are put back into RAM when the user interface starts. The uninstall removes the file. |

The menu writes only files in RAM (`/dev/shmem/mst2-eu-*`) and the one file above, never into the own folder under `/extbin`. After 5 errors the menu switches itself off, and so do title and cover art (own counter). The off switch on the SD card switches all three off.

Exception: the button "Save logs to card" (page "Information") copies the files `mst2-eu-*` to `<card>/logs-from-menu/run-N` without a restart. When the card is read-only it tries `mount -uw` once; the menu shows the result. Not checked in a vehicle.

## Switches on the SD card (root of the card, not the subfolder)

| File | Effect |
|---|---|
| `/sdc0/mst2-eu-disable` or `/sdc1/mst2-eu-disable` | the same kill switch as in RAM, but effective **already at the start** (insert the card, restart the radio) |
| `/persistence/mst2-eu-off` | the same kill switch, **stays after switch-off** and needs no card (to be created by hand only, the project never creates it; the uninstall removes it). **From beta.25 both sides check it the same way:** the native parts (`dcc_guard.h`) and the HMI bundle in Java (`Guard.killed()`, every 2 s); so all four paths of this table and of RAM apply ([`SCHUTZ.md`](SCHUTZ.md), section "Kill switch"). Not checked in a car |
| `/sdc0/mst2-eu-any-process` or `/sdc1/mst2-eu-any-process` | the parts work in **every** process instead of only their own (test; never needed otherwise) |
| `/sdc0/mst2-eu-parade` or `/sdc1/mst2-eu-parade` | **symbol parade (from beta.25, on explicit request only):** while the file exists (an empty one is enough, only its presence counts) the HMI bundle shows, **once**, the main elements 1 to 31 one after another with three directions each (none, left, right), 93 steps of 2.5 s, about 3 minutes 52 seconds. It runs only when the bundle is not locked (kill switch, boot protection, arrow switch off), no phone route is active and the factory navigation does not guide; it ends as soon as one of these changes or the file goes, and takes everything back. It starts again only after the file has been gone once and is there again. The file is only checked for existence (every 2 s), never created, read or deleted. Procedure: [`PFEILE.md`](PFEILE.md), section "Symbol parade" |

## Files in the `mst2d-carplay-aid/` folder of the SD card

| File | Effect |
|---|---|
| `mst2-eu-rearm` | at the next run of the card, removes the boot journal **and** the level journal; the next start is a trial run again, the hooks start at level 3 again (the file is renamed). The **only** way besides a reinstall to lift a tripped phase `T` or level `X`; never seen with a real card in a car |
| `schutz-optional.txt` | the installation goes on even if `/persistence` is missing or not writable (**without** the boot-loop protection, with a warning) |
| `mst2-eu-ts.conf` | settings of the video profile, read at the start of every session (see [`VIDEOPROFIL.md`](VIDEOPROFIL.md)) |
| `mst2-eu-display.conf` | **from beta.26:** the numbers of the display offered to the iPhone for the cluster (pixels, millimetres, safe area, frame rate), read at every `/info` request; format and example in the section "Numbers of the cluster display" |

## Journals and state files (not for operating)

| File | Purpose |
|---|---|
| `/persistence/mst2-eu-boot.dat` | journal of the boot-loop protection (15 bytes, phase P/O/T; phase `T` stays until a reinstall or `mst2-eu-rearm`), see [`SCHUTZ.md`](SCHUTZ.md) |
| `/persistence/mst2-eu-ap.dat`, `mst2-eu-ap.log`, `mst2-eu-ap.log.1` | level journal of the CarPlay hooks and its log; from beta.25 a line `PROTECTION TRIPPED: CarPlay hooks off …` is put into the log when the level falls to `X` (the tripping of phase `T` is written as `PROTECTION TRIPPED: …` to `mst2-eu-rgi.log` and `mst2-eu-stage-events.log` in RAM) |
| `/dev/shmem/mst2-eu-boot-state`, `-boot-lock`, `-boot-nojournal` | decision of this start; `nojournal` means: no usable storage, the protection works with RAM marks only |
| `/dev/shmem/mst2-eu-busy-<part>`, `-strikes-<part>`, `-off-<part>` | crash marks of a part; three hits in one start switch the part off until the next start |
| `/dev/shmem/mst2-eu-rate.state`, `-carrier.state`, `-rgi.log`, `-stage-*.txt` | counters and events; the SD card "install" copies them to the card as `hook_*` |
| `/dev/shmem/mst2-eu-output.health` | written by the video part, read by the HMI bundle: 16 bytes, `sat <n>` (output saturated) or `ok` |
| `/dev/shmem/mst2-eu-sync.req` | written by the HMI bundle, read by the video part: a number and a line end; a new number means "fresh picture please" (ask the iPhone for a key frame) |
| `/dev/shmem/mst2-eu-instructions` | written by the part in the CarPlay program: `native` (map form of the address) or `carplay` (otherwise); the HMI reads it every 2 s: when it begins with `carplay` it publishes no guidance data; when it is missing or says anything else (above all `native`) it works as before |
| `/dev/shmem/mst2-eu-rgi.state` | **arrows (from beta.25):** written by the relay (in place, no rename), read by the HMI bundle: `active=0` and `state=N` alone when nothing is to be shown; otherwise the fields of the guidance. Layout: [`../native/rgi/README.md`](../../native/rgi/README.md) |
| `/dev/shmem/mst2-eu-rgi-ready`, `-rgi-send`, `-rgi-seen`, `-rgi-loc`, `-rgi-session` | **arrows (from beta.25), marks between the parts:** `ready` (from the hook of the iPod service: `pending` before the first login, `offered` = the component "Instrument Cluster" was offered to the iPhone, `omitted` = left out after a rejection; the sender sends only on `offered`), `send` (`1`: the sender may send, from the CarPlay hook), `seen` (`1`: a valid 0x52xx message arrived, the sender then stops asking), `loc` (`1`: a location message was seen in this session, else `0`), `session` (number of the running session, from 1). `seen`, `loc` and `session` are written by the relay; when a write fails it tries again in idle about every 0.8 s (counter `marker_write_failed`). For reading while troubleshooting only, not for operating |
| `/dev/shmem/mst2-eu-rgi.trace`, `/dev/shmem/mst2-eu-hmi.trace` | **arrows (from beta.25), history traces made of numbers:** the first from the relay, the second from the HMI bundle (own reader thread). At most 16 KiB each; when the limit is reached the file is emptied (no rename) and continues with a line `R`. No texts, no streets, no destinations: numbers and lengths only. The SD card "install" copies them as `hook_*` ([`PFEILE.md`](PFEILE.md), section "Traces") |
| `/dev/shmem/mst2_eu_alt111`, `mst2_eu_alt111_gop` | the latest picture of the iPhone and the history of the pictures since the last key frame (memory objects, not text files) |
| flag word in `mst2_eu_alt111` (offset 12) | **lower 16 bits = picture flags** (1 active, 2 configuration, 4 key frame, 8 stop), **upper 16 bits = sign-of-life counter** of the CarPlay part (counts the keepalive packets 2 and 5 of the iPhone; 1…65535, then 1 again, never 0; one single 32-bit store). With a standing map the counter keeps the takeover alive (exit `leave_idle` after 100 s without a picture **and** without a sign of life). Whoever reads the word masks it with `0xFFFF` (shared constant `DCC_VIDEO_FLAG_MASK`); the counter itself comes through `dcc_video_slot_keepalive()`. No new file, no switch |
| new counters in `hook_mst2-eu-stage-airplay.txt` and `hook_mst2-eu-carrier.state` (beta.25) | CarPlay part: `keepalive_seen` (keepalive packets), `keepalive_flag_writes` (of those, written into the counter). Video part, carrier file: `keepalive_bits_seen` (changes of the counter), `alive_notes` (told to the carrier), `pts_bumps` (takeovers with a raised time stamp offset, window 44999 ticks), `patch_profile_idc` / `patch_compat` / `patch_level` (what the PMT was patched to), `sps_width` / `sps_height` / `sps_unreadable` (picture size from the SPS of the last key frame after cropping, for display only; own reader `native/video/src/dcc_sps.c`). Evaluation: [`DIAGNOSE.md`](DIAGNOSE.md), steps c3 and c7 |
| `/dev/shmem/mst2-eu-map-owner.state`, `-recovery.state` | state of the map owner and of the cluster recovery in the HMI bundle |

**Uninstall:** since beta.25 it removes the **whole own folder** in the radio including all option files (`cards.mode`, `eta.mode`, `speedlimit.mode`, `layout.mode`,
`carplay.cluster`) and every other file in it. Before that it copies those files to the card (`backup_von_mmi/eigener-ordner/`) so that nothing is lost. The journals under
`/persistence` and the file `/persistence/mst2-eu-off` are removed as well.

## Note on the trial run: short ignition cycles

After the installation the first start is a **trial run** (phase P): up to **2** unconfirmed starts are allowed, the **3rd** switches all parts off (phase T). A start is confirmed only
after the radio has **run long enough**: the video part confirms at **120 seconds of radio uptime** (since the system start, not since the start of the part), the HMI bundle after about 2 minutes from its own start; from beta.25 a failed write is repeated every 10 s
(at most 12 attempts). Anyone who switches the ignition on and off several times in a row right after the installation, each time for less than 2 minutes, therefore
trips the protection **without anything being broken**. The radio then runs as without the project, **permanently**. Remedy beforehand: **after the installation no more than two short starts in a row**, and before the next start let the radio run for at least 2 minutes; if the
protection has already tripped, put the file `mst2-eu-rearm` on the card (see above) or install again. From beta.25 the tripping is visible (line `PROTECTION TRIPPED`, first row of the diagnosis).

## Start path of the installation (build variant) and the mark of the installation card

**Start path.** The package is built in one of two variants (`tools/build-stage.cjs --start-path=bildtest|kette`, environment variable `MST2_STAGE_STARTPATH` or `stage.startPath` in the target; default: `bildtest`). The variant is recorded in `stage.conf` (`STARTPATH`) and in the installer output (line "start path").

| | `bildtest` (default) | `kette` (as up to beta.25) |
|---|---|---|
| `procman_core.cfg`, `MediaHandler` line | **unchanged, as in the original** (no `LD_PRELOAD`) | `LD_PRELOAD` of the `launch` library (iPod chain) |
| `procman_core.cfg`, `NavigationServer` and `CarPlay` | one library each via `LD_PRELOAD` (video, AirPlay) | as `bildtest` |
| `iap2.cfg` | original with **exactly one** change: `[nowplaying]` `enable=yes` (original: `no`); **no** `[ident]` section; 1 byte longer | original plus section `[ident]` (`sendmsgs=0x5200,0x5203`, `recvmsgs=0x5201,0x5202,0x5204`) |
| route-guidance data of the phone (arrows) | **not** offered: the component is not announced to the iPhone, the sender stays silent | offered |

In both variants `procman_core.cfg` and `runHMI.sh` have **the same length and CRC32 as the original** (`tools/crc-neutral.cjs`); `iap2.cfg` has no CRC chain. The libraries `libmst2_eu_launch.so` and `libmst2_eu_ipod.so` stay in the package and in the own folder in both variants (so the checks, the uninstall and the permanent card stay as they are); with `bildtest` nothing loads them any more. The uninstall restores exactly the originals in both cases. A permanent card (uninstall) recognises "our" `iap2.cfg` by the version of **its** package: it should be built from the same stage folder as the installation card (when the backup of the installation is on the radio, a file of the other variant is reset as well).

**Mark `install_versucht.txt` (installation card).** After an attempt the card does not install blindly again. A **successful** installation (installer and card backup fine) appends a line `ERFOLG ...` to the mark. At the next start: `.installed` on the radio -> log only; mark **with** `ERFOLG` and radio **clean** (neither `.installed` nor a backup folder) -> the mark is deleted and the card **installs again**; mark **without** `ERFOLG` (aborted or failed attempt) or radio not clean -> log only (for a new attempt delete the file `mst2d-carplay-aid/install_versucht.txt` on the card). In log-only mode the **first line** of `FERTIG_OK.txt` is `NICHTS installiert (nur Protokoll)`.

---

<a id="deutsch"></a>

# Schalter, Optionsdateien und Journale (ab beta.25)

Diese Liste sagt, **welche Dateien das Projekt liest oder schreibt**, wo sie liegen, was sie bewirken und was gilt, wenn es sie nicht gibt. Sie ist aus den Quelltexten abgelesen
(`native/delphi-qnx/src` und `include`, `installer/`), nicht aus Erinnerung. Alle Schalter sind **Dateien**: einschalten heißt Datei anlegen, ausschalten Datei entfernen
(oder, wo es dasteht, ein bestimmtes erstes Zeichen schreiben). Nichts davon ist zum Fahren nötig: **ohne jede Datei** läuft alles in der Grundeinstellung.

**Ehrlicher Stand:** Die Namen und Regeln sind am Quelltext geprüft und durch Host-Tests abgedeckt. Dass jede dieser Dateien im Radio so wirkt, ist **nicht** für jede einzeln im Fahrzeug
nachgewiesen. Das Projekt verändert Startdateien des Radios; die Deinstallationskarte bleibt der Weg zurück.

## Wo die Dateien liegen

| Ort | Eigenschaft |
|---|---|
| `/dev/shmem/` (Arbeitsspeicher des Radios) | **weg nach jedem Ausschalten**; schnell zum Ausprobieren über Telnet, ändert nichts Dauerhaftes |
| `/extbin/apps/mst2-eu-carplay-maps/` (eigener Ordner im Radio) | **bleibt**; dort liegen auch die installierten Teile. Zum Schreiben muss `/extbin/apps` beschreibbar eingehängt sein (`mount -uw /extbin/apps`) |
| `/persistence/` | **bleibt**; hier liegen nur die Journale und das Protokoll des Schutzes (unten) und der Aus-Schalter `mst2-eu-off` |
| SD-Karte (`/sdc1`, sonst `/sdc0`) | wird bei jedem Start gelesen, solange die Karte steckt |

## Optionsdateien für die Anzeige im Kombi (Arbeitsspeicher zuerst, dann dauerhafte Kopie)

Gelesen bei jeder `/info`-Anfrage und alle 0,5 Sekunden, solange eine Sitzung läuft; eine Änderung baut die Adresse neu und schickt sie dem iPhone (showUI mit der Kennung der Kombi-Anzeige, danach ein Vollbild; nach der Karte allein zeichnet das iPhone die Anweisungskarte mit der nächsten Ansage). **Zuerst** wird
`/dev/shmem/mst2-eu-<name>` gelesen (auch wenn der Inhalt nicht verstanden wird), **sonst** `/extbin/apps/mst2-eu-carplay-maps/<name>`. Eine Datei, die es nicht gibt, heißt: Voreinstellung.

| Name | Inhalt (erstes Zeichen zählt, Groß/Klein egal) | Voreinstellung |
|---|---|---|
| `cards.mode` | `c` = Anweisungskarten, `m` = Karte (auch die Wörter `cards`, `map`) | Anweisungskarten |
| `eta.mode` | `1`/`y`/`j`/`t`/`on` = Ankunftszeit zeigen, `0`/`n`/`f`/`off` = nicht (nur bei Anweisungskarten wirksam) | an |
| `speedlimit.mode` | wie `eta.mode`, für die Geschwindigkeitsbegrenzung (ab beta.46 auch im Menü, Seite „Karte“) | aus |
| `layout.mode` | `t` = oben, `l` = links, `r` = rechts (nur bei Anweisungskarten wirksam) | oben |
| `carplay.cluster` | beginnt mit `off`: das zweite Display wird dem iPhone **gar nicht angeboten**, das Radio antwortet wie ab Werk. Pfeile und Texte des Radios kommen trotzdem ins Kombi (`mst2-eu-feat-arrows`), `mst2-eu-instructions` steht dann auf `native` (im Fahrzeug geprüft, 27.12.2026) | angeboten |

Voreinstellung sind die Anweisungskarten (Referenzverhalten). Sie können die Bildrate des iPhones stark senken (von anderen Projekten gemessen); `cards.mode` = `m` stellt auf die Karte um. Bei Karten steht in `mst2-eu-instructions` `carplay`: das HMI veröffentlicht dann keine eigenen Pfeile.

## Zahlen der Anzeige im Kombi (ab beta.26)

Die Zahlen, die das Radio dem iPhone im `/info` für das Kombi nennt (Größe in Pixeln, in Millimetern, sichere Fläche, höchste Bildrate), stehen nicht mehr fest im Programm. Das iPhone wählt Profil, Stufe, Bildgröße und die Zahl der Referenzbilder seines Videostroms nach diesen Angaben. **Ohne Datei** gelten die Werte des erkannten Kombis (siehe „Kombi-Erkennung"):

| Kombi | Pixel | Millimeter | sichere Fläche | Bilder/s |
|---|---|---|---|---|
| 12,3 Zoll (AID 1), auch solange das Kombi noch nicht erkannt ist | 800 × 480 | 193 × 116 | 127/52/546/346; mit eingeschaltetem Tempolimit-Schild ab beta.48: 127/108/546/290 | 20 |
| 10,25 Zoll (AID 2), Bild über den Werks-Encoder | 1010 × 376 | 244 × 91 | 0/38/1010/262 | 12 |
| 10,25 Zoll (AID 2), Schalter „Bild direkt" an | 1010 × 376 | 244 × 91 | 0/38/1010/262 | 15 |

Warum 12 und 15 (ab beta.38): Über den Werks-Encoder kommen im 10,25-Zoll-Kombi nur etwa 12 Bilder pro Sekunde an, egal was das Telefon schickt (gemessen in einem Polo, Issue 7). Mehr anzufordern hieße nur, Bilder zu dekodieren, die niemand sieht. Der direkte Weg ist dort mit 15 gefahren. Für das 12,3-Zoll-Kombi gibt es dazu noch keine Messung, es bleibt bei 20.

Der Werksstrom dieses Kombis ist mit 800 × 480 gemessen.

Die Datei heißt `mst2-eu-display.conf` (im dauerhaften Ordner `display.conf`). Gesucht wird in dieser Reihenfolge, **die erste vorhandene Datei entscheidet** (auch wenn sie abgelehnt wird, dann gilt der Standard):

1. `/dev/shmem/mst2-eu-display.conf` (Arbeitsspeicher, zum Ausprobieren über Telnet, weg nach dem Ausschalten)
2. `/sdc1/mst2d-carplay-aid/mst2-eu-display.conf`, sonst `/sdc0/mst2d-carplay-aid/mst2-eu-display.conf` (derselbe Ordner wie `mst2-eu-ts.conf`)
3. `/extbin/apps/mst2-eu-carplay-maps/display.conf` (bleibt im Radio)

Gelesen wird sie bei **jeder `/info`-Anfrage**, also zu Beginn jeder Verbindung; eine Änderung gilt ab der nächsten Verbindung. Speichern im Menü des AID2-Baus lässt das Radio CarPlay von selbst neu verbinden.

Aufbau wie bei `mst2-eu-ts.conf`: eine Zeile `schlüssel=wert`, `#` beginnt einen Kommentar, Leerzeichen um Schlüssel und Wert sind egal, Schlüssel klein geschrieben, Werte nur **einfache Dezimalzahlen** (kein Vorzeichen, keine Hex-Zahl, kein Kommentar hinter dem Wert):

| Schlüssel | Bedeutung | Bereich | wenn weggelassen |
|---|---|---|---|
| `width`, `height` | Größe in Pixeln | je 160 bis 2048 | Wert des erkannten Kombis |
| `mm_w`, `mm_h` | Größe in Millimetern | je 20 bis 1000 | Wert des erkannten Kombis; mit `width`/`height` aus den Pixeln mit der Dichte 1010 Pixel : 244 mm |
| `safe_x`, `safe_y`, `safe_w`, `safe_h` | sichere Fläche innerhalb der Anzeige | muss ganz in der Anzeige liegen, Breite und Höhe mindestens 1 | Wert des erkannten Kombis; mit `width`/`height` die ganze Anzeige (**alle vier oder keiner**) |
| `fps` | höchste angebotene Bildrate | 1 bis 20 | Wert aus der Tabelle oben |
| `view` (ab beta.38) | Ansicht aus dem Menü: 0 = normal, 1 = Fahrzeug mittig, 2 = mehr Karte, 3 = beides | 0 bis 3 | 0 |

**Was das Menü schreibt (ab beta.38):** nur die Ansicht und, wenn der Eigner selbst eine gewählt hat, die Bildrate, zum Beispiel `# view=k fps=auto` / `view=1`. Nie eine Bildgröße: die Zahlen zur Ansicht setzt der CarPlay-Teil aus dem erkannten Kombi ein. So kann eine Datei, die vor der Erkennung gespeichert wurde, nicht die Größe des anderen Kombis tragen. Schlüssel, die neben `view` stehen, gelten danach. Eine Bildrate, die niemand gewählt hat, wird auch nicht dauerhaft gespeichert; sie folgt weiter Kombi und Bildweg.

**Streng:** Ist irgendeine Zeile falsch (unbekannter oder doppelter Schlüssel, Zeile ohne `=`, Wert keine einfache Zahl oder außerhalb des Bereichs, nur ein Teil der vier `safe_*`, sichere Fläche außerhalb der Anzeige, mehr als 1024 Byte), wird die **ganze Datei abgelehnt**: es gilt der Standard, und das Ereignisprotokoll nennt Grund und Zeile (`display file mst2-eu-display.conf REFUSED …`). Nie wird eine Datei halb angewendet. Die Zahlen, die tatsächlich angeboten wurden, stehen als Zeile `display offered: px=…` im Protokoll und als Zähler `display_*` in `hook_mst2-eu-stage-airplay.txt` (`display_file_source`: 0 keine Datei, 1 Arbeitsspeicher, 2 `/sdc1`, 3 `/sdc0`, 4 dauerhafte Kopie; `display_file_state`: 0 keine Datei, 1 angewendet, 100 + Nummer = abgelehnt).

**Die früheren Werte (bis beta.25) wieder einstellen** – diese Datei anlegen:

```
# die bis beta.25 angebotenen Zahlen
width=1010
height=376
mm_w=244
mm_h=91
safe_x=0
safe_y=58
safe_w=1010
safe_h=248
fps=20
```

Welche Werte das iPhone dann wirklich als Videostrom schickt, zeigt beim ersten Bild jeder Sitzung die Zeile `phone stream, first picture: profile=… constraint_flags=… level=… size=BxH coded=BxH ref_frames=…` im Ereignisprotokoll (nur Zahlen, keine Bilddaten; Zähler `phone_sps_*`). Der Werksstrom des Kombis ist gemessen Baseline (Profil 66), Stufe 3.1 (`level=31`), 800 × 480, ein Referenzbild.

## Schalter im Arbeitsspeicher (nur bis zum Ausschalten)

| Datei in `/dev/shmem/` | Wirkung | Voreinstellung |
|---|---|---|
| `mst2-eu-feat-night` | Farben der Karte (AID2-Bau; Menü „Farben der Karte“): `day` = immer Tag, `night` = immer Nacht, `auto` oder keine Datei = das Tag-/Nacht-Design des Autos, wie das Radio es meldet (ab beta.46; vorher: Sonnenstand nach der Uhr des Autos); `0` = nichts senden; `test` = Farbtest (`dcc_colour.h`): jede Verbindung bietet die Anzeige in einer anderen Form an, probiert sieben Schritte und legt je ein Bild der Karte ab (`mst2-eu-colour-<Runde><Schritt>.h264`, Ablauf in `mst2-eu-colour.log`), höchstens sechs Runden je Start des Radios. Im Fahrzeug nicht geprüft | automatisch |
| `mst2-eu-feat-appear` | Ab 0.5.3.17 ab Werk aus; nur eine Datei, die mit 1 beginnt, schaltet es ein. Eigenes Aussehen der Karte auf der zweiten Anzeige (AID2-Bau, `dcc_appear.h`): vier Felder in der Anzeigebeschreibung von `/info` (`uiAppearanceMode`, `uiAppearanceSetting`, `mapAppearanceMode`, `mapAppearanceSetting`) und die Befehle `mapAppearanceUpdate` und `uiAppearanceUpdate`, Wert wie bei `mst2-eu-feat-night`. `0` = beides aus. Grund: im Auto nahm das iPhone `setNightMode` Tag an (Status 0) und zeichnete die Karte trotzdem dunkel. Im Auto (2026-12-27, abends) nahm es auch diese Befehle an, und die Karte blieb dunkel | an |
| `mst2-eu-feat-mode` | erstes Zeichen `0`: die Optionsdateien oben werden **nicht** gelesen, die Adresse bleibt die einfache alte | an (ohne Datei) |
| `mst2-eu-rate.budget` | eine Zahl (kbit/s, 800 bis 12000) setzt die Begrenzung des Empfangs; `0` oder `off` schaltet sie aus | 6000 (AID2-Bau, ohne Datei; vorher aus) |
| `mst2-eu-carrier.off` | Datei vorhanden: der Videoteil nimmt den eigenen Strom statt des Werksstroms mit ausgetauschten Paketen | Werksstrom als Träger |
| `mst2-eu-gop.off` | Datei vorhanden: der Bildverlauf (er füllt verlorene Bilder aus dem Verlauf nach) wird weder geschrieben noch gelesen; es gilt wieder: Schlüsselbild anfordern | an (ohne Datei) |
| `mst2-eu-navproxy.off`, `-cpproxy.off`, `-recovery.off`, `-mapowner.off` | Datei vorhanden: der jeweilige Teil des HMI-Bündels (Navigations-Sperre, CarPlay-Sperre, Kombi-Wiederherstellung, Kartenbesitzer) tritt binnen etwa 2 s zurück | Teile arbeiten |
| `mst2-eu-mapowner.events` | Datei vorhanden: der Kartenbesitzer nimmt die einfachen Radio-Ereignisse statt der Karten-Schnittstelle | Schnittstelle |
| `mst2-eu-rgi-nosend` | Datei vorhanden: der Sender der Routenführung schickt nichts | sendet |
| `mst2-eu-feat-arrows` | **Pfeile im Kombi (ab beta.25):** erstes Zeichen `0` = **aus**, jedes andere Zeichen, eine leere Datei oder keine Datei = an. Aus heißt: das Relais veröffentlicht `active=0` (Route und Zwischenspeicher bleiben unberührt), der Sender schickt keine Startanfrage 0x5200, das HMI veröffentlicht nichts und nimmt einmal zurück, was es gezeigt hat; die Symbolparade (unten) ist dann gesperrt. Das Relais liest die Datei höchstens einmal je Sekunde, der Sender höchstens einmal je Sekunde, das HMI alle 2 s; nichts davon blockiert. Das Bild des iPhones bleibt unberührt. Zähler: `switch_off_active` und `switch_changes` (Relais, Sender), `switch_off_active` (HMI); beim Auswerten kann das Ausschalten im HMI als Stille gezählt werden (`clears_silence` statt `clears_switch`, weil das Relais vor dem HMI `active=0` meldet; [`PFEILE.md`](PFEILE.md), „Bekannte Eigenheiten“). **Die Datei liegt nur im Arbeitsspeicher:** nach jedem Neustart des Radios gilt wieder „an“, zum Ausschalten ist jedes Mal eine Telnet-Sitzung nötig; ohne Telnet bleiben nur die Selbstabschaltung des Pfeilteils (5 Fehler in 60 s) und der Kill-Schalter (`mst2-eu-disable`), der **alles** abschaltet, nicht nur die Pfeile | an (ohne Datei) |
| `mst2-eu-feat-turnto` | **Straßenzeile im Kombi (ab beta.25):** erstes Zeichen `c` = zuerst die **aktuelle** Straße, jedes andere Zeichen oder keine Datei = zuerst die Straße, in die der Schritt hineinführt (Rückfall jeweils auf die andere Zeile, dann auf die letzte nicht leere). Das HMI liest die Datei alle 2 s. Zähler: `turnto_mode` (0 Ziel, 1 aktuell), `street_fallback_used` | Zielstraße (ohne Datei) |
| `mst2-eu-rgi-infoschema` | erstes Zeichen `a`/`b`/`c`: Beschreibung des zweiten Displays in Schema A, B oder C (nur zum Testen; nach Entfernen gilt wieder A) | A |
| `mst2-eu-rgi-url` | erstes Zeichen `b`/`m`/`c`: Grundadresse, Karte oder Anweisungskarten (nur zum Testen) | Karte |
| `mst2-eu-disable` | Datei vorhanden: **alle Teile treten zurück** (der Kill-Schalter; das HMI-Bündel binnen etwa 2 s). Dieselbe Datei legt das Auslösen des Boot-Schutzes in jedem Start mit Phase `T` an | Teile arbeiten |

Zum Ausprobieren über Telnet zum Beispiel: `echo 12000 > /dev/shmem/mst2-eu-rate.budget` (wirkt beim nächsten Auffrischen, etwa alle 2 s) oder `: > /dev/shmem/mst2-eu-carrier.off`.
Nach dem nächsten Einschalten ist alles wieder wie vorher.

## Zwei Bildwege: Werks-Encoder oder direkt (Menü „Bild und Tempo")

- **Standard, Schalter aus:** Das Telefonbild wird dekodiert und in den Eingabepuffer des Werks-Encoders geschrieben. Das Bild wird dabei immer an das Fenster des Kombis angepasst.
- **Schalter „Bild direkt, ohne Umrechnung" an** (Datei `/dev/shmem/mst2-eu-feat-direct`, vom Menü geschrieben und nach jedem Start wiederhergestellt): Der Videostrom des Telefons wird unverändert in den Werksstrom zum Kombi getragen. Entlastet das Radio am meisten. Im Auto bisher nur mit dem 10,25-Zoll-Kombi gefahren.
- **Der direkte Weg geht selbst zurück auf den Decoder,**
  - wenn das Bild sechsmal in einer Minute abreißt (bis der Schalter aus- und wieder eingeschaltet wird), und
  - (ab beta.38) wenn der Strom des Telefons nicht genau die Größe des Kombi-Fensters hat (800 × 480 bzw. 1010 × 376). Das gilt für diese eine Verbindung; die nächste wird wieder direkt versucht. Es kann bei der ersten Verbindung nach einer Installation vorkommen, solange das Kombi noch nicht erkannt war, oder mit einer eigenen `display.conf`. Solange das Kombi nicht erkannt ist, wird nichts geprüft und nichts geändert.
- **Prüfen:** Zähler in `/dev/shmem/mst2-eu-stage-gate.txt`: `feed_way_now` (0 = Werks-Encoder, 1 = direkt), `direct_size_refused` (wie oft die Größe nicht passte), `direct_size_refused_now`, `direct_stream_width`, `direct_stream_height`; im CarPlay-Teil `display_direct`. Zähler des direkten Wegs: `/dev/shmem/mst2-eu-carrier.state`. Dafür muss die Debug-Datei auf der Karte liegen.
- Quelltext: `native/video/include/dcc_directfit.h`, `native/delphi-qnx/src/video_gate.c`. Die Größenprüfung ist nur am Rechner geprüft.

## Kombi-Erkennung: AID 1 oder AID 2 (ab beta.36)

Es gibt dafür keinen Schalter, die Erweiterung erkennt das Kombi selbst.

- **Woran:** an der Größe des Eingabepuffers des Werks-Encoders im Radio. 576.000 Byte = 12,3 Zoll (Fenster 800×480), 577.536 Byte = 10,25 Zoll (Fenster 1010×376, Zeilen zu 1024 Byte). Jede andere Größe: nichts wird geschrieben, die Werkskarte bleibt.
- **Wo das Ergebnis steht:** `/dev/shmem/mst2-eu-aid` (für die laufenden Teile) und `/persistence/mst2-eu-aid` (bleibt über das Ausschalten). Inhalt: eine Ziffer, `1` oder `2`.
- **Was davon abhängt:** das Fenster von Decoder-Programm und Videoteil; die Werte, die dem Telefon ohne `display.conf` angeboten werden; die Zahlen zur „Ansicht" aus dem Menü und die Bildrate ohne eigene Wahl.
- **Von Hand übersteuern:** eine eigene `mst2-eu-display.conf` (siehe oben) gilt weiter vor allem anderen, aber nur für die Werte ans Telefon. Das Fenster im Kombi richtet sich immer nach dem Puffer.
- **Prüfen:** Zähler `feed_buffer_bytes`, `feed_window_kind`, `feed_window_changes` (Videoteil) und `display_cluster_kind` (CarPlay-Teil); dafür muss die Debug-Datei auf der Karte liegen.
- Quelltext: `native/video/include/dcc_feed.h`, `native/delphi-qnx/include/dcc_aid.h`, `native/delphi-qnx/src/ve_feed.c`. Nur am Rechner geprüft.

## Debug-Schalter: Protokolle nur mit Markierungsdatei (ab beta.35)

Ohne Markierung schreibt die Erweiterung **keine Debug-Daten**: keine Zähler-Dateien (`mst2-eu-stage-*.txt`), kein Ereignisprotokoll, keine Spuren, keine Fahrt-Aufzeichnung.

- **Einschalten:** eine Datei mit dem Namen `mst2-eu-debug` (auch `mst2-eu-debug.txt`, Inhalt egal, darf leer sein) in den obersten Ordner der SD-Karte legen und die Karte vor dem Einschalten des Radios einstecken. Für einen Versuch ohne Karte gilt auch `/dev/shmem/mst2-eu-debug`.
- **Wann geprüft wird:** jeder Teil sucht die Datei ab seinem Start höchstens alle zwei Sekunden, drei Minuten lang (die Karte wird erst einige Zeit nach dem Start eingebunden). Einmal gefunden, bleibt das Schreiben bis zum Ausschalten des Radios an. Nicht gefunden: aus bis zum nächsten Start. Eine Karte, die später eingesteckt wird, schaltet nichts mehr ein.
- **Was vom Start erhalten bleibt:** Ereignisse aus der Zeit vor dem Fund werden kurz im Speicher gehalten und beim Fund mitgeschrieben. Zeilen der kleinen Protokolle (`rgi.log`, `rgi.trace`, `ap.log`, `colour.log`, Mitschnitt des Werksstroms) aus dieser Zeit entfallen.
- **Was der Schalter abdeckt:** `mst2-eu-stage-*.txt`, `mst2-eu-stage-events.log`, `mst2-eu-hmi-events.log`, `mst2-eu-hmi.trace`, `mst2-eu-keys.log`, `mst2-eu-rgi.log`, `mst2-eu-rgi.trace`, `mst2-eu-factory-ts.log`, `mst2-eu-colour.log`, `/persistence/mst2-eu-ap.log`, `/persistence/mst2-eu-drive.log`.
- **Was er nicht berührt:** Dateien, die die Teile zum Arbeiten brauchen (`mst2-eu-rgi.state`, `mst2-eu-carrier.state`, `mst2-eu-rate.state`, `mst2-eu-instructions`, die Schalter `mst2-eu-feat-*`, die Journale des Boot-Schutzes).
- **Folgen ohne Markierung:** „Protokolle auf Karte" im Menü findet nur wenig zu kopieren. Die Karte zum Mitschreiben (Logger) braucht die Markierungsdatei ebenfalls, sonst kopiert sie leere Ordner.
- Quelltext: `native/delphi-qnx/include/dcc_stage.h` (`dcc_debug_state`), `hmi/src/mst2/eu/cluster/Debug.java`. Nur am Rechner geprüft.

## Bild-Decoder: eine feste Einstellung (ab beta.35)

Die Teststufen (beta.34) und die vier Versuchsschalter (beta.33) gibt es nicht mehr; die Dateien `feat-stage`, `feat-extern`, `feat-prescale`, `feat-limit`, `feat-guard` und `feat-neon` werden nicht mehr gelesen. Es gilt immer: Decoder als eigenes Programm (`mst2-eu-decoder`), NEON-Routinen, Absturzschutz, das Bild wird auf der Decoder-Seite an das Fenster angepasst, keine Datenbremse. Bei Fehlern geht der Wächter selbst zurück: endet das Programm mit NEON, startet es ohne NEON neu; endet es fünfmal oder läuft es zweimal nicht an, übernimmt der Decoder im NavigationServer bis zum nächsten Start des Radios. Zähler in `/dev/shmem/mst2-eu-stage-gate.txt`: `feed_ext_*`, `feed_put*`, `feed_gap_*`, `feed_buffer_bytes`, `feed_buffer_stride`.

## Titel, Titelbild und Menü (ab beta.30/beta.31)
Nur am Rechner geprüft, in keinem Radio gelaufen.

| Datei | Wirkung |
|---|---|
| `/dev/shmem/mst2-eu-feat-nowplaying` | erstes Zeichen `0`: Titel/Interpret/Album werden nicht ins Kombi geschrieben (es bleibt „Apple CarPlay“); damit ist auch das Titelbild aus. Fehlt die Datei: an. |
| `/dev/shmem/mst2-eu-feat-cover` | erstes Zeichen `0`: kein Titelbild; Quelle und Kennung gehen ans Kombi, wie das Radio sie erzeugt. Fehlt die Datei: an. |
| `/dev/shmem/mst2-eu-feat-lines` | erstes Zeichen `e`: langer Ansagetext in einer Zeile, abgeschnitten nach 76 Byte. Sonst: in Teilen von höchstens 28 Zeichen, jeder 3 s in derselben Zeile. |
| `/dev/shmem/mst2-eu-feat-mediascreen` | erstes Zeichen `0`: das Bild MEDIA und die Taste MEDIA bleiben, wie sie sind. Sonst, nur solange CarPlay verbunden ist: Titel, Interpret, Album und Titelbild vom iPhone, Fortschrittsbalken und der richtige Stand der Taste Wiedergabe/Pause (im Fahrzeug geprüft, 27.12.2026); die Taste MEDIA nimmt CarPlay den Ton nicht weg; ein USB-Knopf ohne Stick ist wählbar und steht für das iPhone (so kommt man von CD oder SD zurück); vor, zurück, Pause und Wiedergabe im Bild MEDIA gehen an das iPhone. SD, CD, Bluetooth und ein echter Stick bleiben Sache des Radios. |
| `/dev/shmem/mst2-eu-feat-playkey` | erstes Zeichen `0`: die Tasten bleiben, wie das Radio sie dem iPhone beschreibt. Sonst (im Fahrzeug geprüft, 27.12.2026): das Tastengerät des Radios bekommt Start, Pause und Start/Pause, und MEDIA/USB sowie die Knöpfe des Bildes MEDIA schicken sie. Gilt ab der nächsten Verbindung. |
| `/dev/shmem/mst2-eu-feat-autoscreen` | wann das CarPlay-Bild aufgeht: `o` (Vorgabe) = nur beim Verbinden und mit der Taste APP, mit der Kachel des Hauptmenüs und zurück von Klima oder Fahrzeug, auch nicht, wenn die Tonquelle von CD oder Radio auf USB (CarPlay) wechselt (`ScreenDoor`: jeder Wechsel des Hauptbildes läuft dort durch und steht als `screen door` im Ereignisprotokoll); `i` = auch bei Siri und Anrufen, `f` = wie ab Werk. Im Fahrzeug geprüft (27.12.2026). Beginnt das iPhone zu spielen, während das Radio läuft, kommt statt des Radios das Bild MEDIA mit USB für das iPhone (geprüft). Läuft eine CD oder Karte, bleibt das Bild MEDIA und USB steht für das iPhone; hält das iPhone den Ton, ohne dass das Radio eine Tonverbindung dafür hat, nimmt das Radio ihn nach 4 s zurück (im Fahrzeug geprüft, 27.12.2026: das Umschalten geht, gelegentlich mit kurzer Unruhe). |
| `/dev/shmem/mst2-eu-feat-viewkey` | Taste OK am Lenkrad wechselt zwischen Karte mit Anweisungen und Karte allein: `h` (auch ohne Datei) = OK halten, `d` = OK zweimal, `x` = aus. Nur mit verbundenem iPhone. Alle Tasten, die das Radio erreichen, stehen in `/dev/shmem/mst2-eu-keys.log`. |
| `/dev/shmem/mst2-eu-night.clock` | mit beta.46 entfallen (bis beta.45: Sonnenstand nach der Uhr des Autos). Wird nicht mehr geschrieben und nicht mehr gelesen. |
| `/dev/shmem/mst2-eu-map.lost` | nur vom CarPlay-Teil geschrieben: `1` = das iPhone schickt trotz sechs Nachfragen kein Kartenbild (das Kombi zeigt dann wieder die Werkskarte), `0` = Bild da. |
| `/persistence/mst2-eu-drive.log`, `.1` | nur geschrieben: Aufzeichnung der letzten Fahrt und der davor, höchstens 200 KB zusammen. Geschrieben beim Ausschalten der Zündung und bei Abbrüchen, höchstens alle 5 Minuten und 6-mal je Start. Die Deinstallation entfernt sie. |
| `/dev/shmem/mst2-eu-hmi-events.log` | nur geschrieben: die Ereignisse des HMI-Teils allein, bis 60000 Byte. |
| `/dev/shmem/mst2-eu-menu-language` | Sprache des Menüs: `auto` (die des Radios), `pl`, `en`, `de`. |
| `/dev/shmem/mst2-eu-menu.off` | Datei vorhanden: die Kachel „CarPlay AID“ wird aus dem Hauptmenü genommen und nicht wieder eingesetzt. |
| `/persistence/mst2-eu-menu.conf` | die im Menü gespeicherten Einstellungen; beim Start der Bedienoberfläche werden sie in den Arbeitsspeicher zurückgelegt. Die Deinstallation entfernt die Datei. |

Das Menü schreibt nur Dateien im Arbeitsspeicher (`/dev/shmem/mst2-eu-*`) und die eine Datei oben, nie in den eigenen Ordner unter `/extbin`. Nach 5 Fehlern schaltet sich das Menü selbst ab, ebenso Titel und Titelbild (eigener Zähler). Der Aus-Schalter auf der SD-Karte schaltet alles drei ab.

Ausnahme: der Knopf „Protokolle auf Karte“ (Seite „Information“) kopiert die Dateien `mst2-eu-*` nach `<Karte>/logs-from-menu/run-N`, ohne Neustart. Ist die Karte nur lesbar, versucht er einmal `mount -uw`; das Ergebnis steht im Menü. Im Fahrzeug nicht geprüft.

## Schalter auf der SD-Karte (Wurzel der Karte, nicht im Unterordner)

| Datei | Wirkung |
|---|---|
| `/sdc0/mst2-eu-disable` oder `/sdc1/mst2-eu-disable` | derselbe Kill-Schalter wie im Arbeitsspeicher, aber auch **bereits beim Start** wirksam (Karte stecken, Radio neu starten) |
| `/persistence/mst2-eu-off` | derselbe Kill-Schalter, **bleibt nach dem Ausschalten** und braucht keine Karte (nur von Hand anzulegen, das Projekt legt ihn nie an; die Deinstallation entfernt ihn). **Ab beta.25 prüfen ihn beide Seiten gleich:** die nativen Teile (`dcc_guard.h`) und das HMI-Bündel in Java (`Guard.killed()`, alle 2 s); es gelten also alle vier Pfade dieser Tabelle und des Arbeitsspeichers ([`SCHUTZ.md`](SCHUTZ.md), Abschnitt „Kill-Schalter"). Im Auto nicht geprüft |
| `/sdc0/mst2-eu-any-process` oder `/sdc1/mst2-eu-any-process` | die Teile arbeiten in **jedem** Prozess statt nur im eigenen (Test; sonst nie nötig) |
| `/sdc0/mst2-eu-parade` oder `/sdc1/mst2-eu-parade` | **Symbolparade (ab beta.25, nur auf ausdrücklichen Wunsch):** gibt es die Datei (leer genügt, nur das Dasein zählt), zeigt das HMI-Bündel **einmal** nacheinander die Hauptelemente 1 bis 31 mit je drei Richtungen (keine, links, rechts), 93 Schritte zu je 2,5 s, etwa 3 Minuten 52 Sekunden. Sie läuft nur, wenn das Bündel nicht gesperrt ist (Kill-Schalter, Boot-Schutz, Pfeilschalter aus), keine Telefonroute aktiv ist und die Werksnavigation nicht führt; sie bricht ab, sobald eines davon eintritt oder die Datei verschwindet, und nimmt dann alles zurück. Neustart erst, nachdem die Datei einmal weg war und wieder da ist. Die Datei wird nur auf Existenz geprüft (alle 2 s), nie angelegt, gelesen oder gelöscht. Ablauf: [`PFEILE.md`](PFEILE.md), Abschnitt „Symbolparade" |

## Dateien im Ordner `mst2d-carplay-aid/` der SD-Karte

| Datei | Wirkung |
|---|---|
| `mst2-eu-rearm` | entfernt beim nächsten Lauf der Karte das Boot-Journal **und** das Stufen-Journal; der nächste Start ist wieder ein Probelauf, die Haken beginnen wieder bei Stufe 3 (Datei wird umbenannt). Der **einzige** Weg außer Neuinstallation, eine ausgelöste Phase `T` oder Stufe `X` aufzuheben; mit echter Karte im Auto noch nicht gesehen |
| `schutz-optional.txt` | die Installation geht auch dann weiter, wenn `/persistence` fehlt oder nicht beschreibbar ist (**ohne** Boot-Schleifen-Schutz, mit Warnung) |
| `mst2-eu-ts.conf` | Einstellungen des Videoprofils, gelesen am Beginn jeder Sitzung (siehe [`VIDEOPROFIL.md`](VIDEOPROFIL.md)) |
| `mst2-eu-display.conf` | **ab beta.26:** die Zahlen der Anzeige, die dem iPhone für das Kombi angeboten wird (Pixel, Millimeter, sichere Fläche, Bildrate), gelesen bei jeder `/info`-Anfrage; Aufbau und Beispiel im Abschnitt „Zahlen der Anzeige im Kombi“ |

## Journale und Zustandsdateien (nicht zum Bedienen)

| Datei | Zweck |
|---|---|
| `/persistence/mst2-eu-boot.dat` | Journal des Boot-Schleifen-Schutzes (15 Byte, Phase P/O/T; Phase `T` bleibt bis Neuinstallation oder `mst2-eu-rearm`), siehe [`SCHUTZ.md`](SCHUTZ.md) |
| `/persistence/mst2-eu-ap.dat`, `mst2-eu-ap.log`, `mst2-eu-ap.log.1` | Stufen-Journal der CarPlay-Haken und deren Protokoll; ab beta.25 steht beim Absinken der Stufe auf `X` eine Zeile `PROTECTION TRIPPED: CarPlay hooks off …` im Protokoll (das Auslösen der Phase `T` steht als `PROTECTION TRIPPED: …` in `mst2-eu-rgi.log` und `mst2-eu-stage-events.log` im Arbeitsspeicher) |
| `/dev/shmem/mst2-eu-boot-state`, `-boot-lock`, `-boot-nojournal` | Entscheidung dieses Starts; `nojournal` heißt: kein brauchbarer Speicher, der Schutz arbeitet nur mit Arbeitsspeicher-Marken |
| `/dev/shmem/mst2-eu-busy-<teil>`, `-strikes-<teil>`, `-off-<teil>` | Absturzmarken eines Teils; drei Treffer in einem Start schalten den Teil bis zum nächsten Start ab |
| `/dev/shmem/mst2-eu-rate.state`, `-carrier.state`, `-rgi.log`, `-stage-*.txt` | Zähler und Ereignisse; die SD-Karte „install" kopiert sie als `hook_*` auf die Karte |
| `/dev/shmem/mst2-eu-output.health` | vom Videoteil geschrieben, vom HMI-Bündel gelesen: 16 Byte, `sat <n>` (Ausgabe gesättigt) oder `ok` |
| `/dev/shmem/mst2-eu-sync.req` | vom HMI-Bündel geschrieben, vom Videoteil gelesen: eine Zahl und Zeilenende; eine neue Zahl heißt „frisches Bild bitte" (Schlüsselbild beim iPhone anfordern) |
| `/dev/shmem/mst2-eu-instructions` | vom Teil im CarPlay-Programm geschrieben: `native` (Kartenform der Adresse) oder `carplay` (sonst); das HMI liest sie alle 2 s: beginnt sie mit `carplay`, veröffentlicht es keine Führungsdaten; fehlt sie oder steht etwas anderes darin (vor allem `native`), arbeitet es wie bisher |
| `/dev/shmem/mst2-eu-rgi.state` | **Pfeile (ab beta.25):** vom Relais geschrieben (an Ort und Stelle, ohne Umbenennen), vom HMI-Bündel gelesen: `active=0` und `state=N` allein, wenn nichts gezeigt werden soll; sonst die Felder der Führung. Aufbau: [`../native/rgi/README.md`](../../native/rgi/README.md) |
| `/dev/shmem/mst2-eu-rgi-ready`, `-rgi-send`, `-rgi-seen`, `-rgi-loc`, `-rgi-session` | **Pfeile (ab beta.25), Marken zwischen den Teilen:** `ready` (vom Hook des iPod-Dienstes: `pending` vor der ersten Anmeldung, `offered` = die Komponente „Instrument Cluster“ wurde dem iPhone angeboten, `omitted` = nach einer Ablehnung weggelassen; nur bei `offered` wird gesendet), `send` (`1`: der Sender darf senden, vom CarPlay-Hook), `seen` (`1`: eine gültige Nachricht 0x52xx kam an, der Sender hört dann auf zu fragen), `loc` (`1`: eine Ortsmeldung in dieser Sitzung gesehen, sonst `0`), `session` (Nummer der laufenden Sitzung, ab 1). `seen`, `loc` und `session` schreibt das Relais; scheitert ein Schreiben, versucht es im Leerlauf etwa alle 0,8 s erneut (Zähler `marker_write_failed`). Nur zum Lesen bei der Fehlersuche, nicht zum Bedienen |
| `/dev/shmem/mst2-eu-rgi.trace`, `/dev/shmem/mst2-eu-hmi.trace` | **Pfeile (ab beta.25), Verlaufsspuren aus Zahlen:** die erste vom Relais, die zweite vom HMI-Bündel (eigener Lesefaden). Höchstens je 16 KiB; wird die Grenze erreicht, wird die Datei geleert (kein Umbenennen) und mit einer Zeile `R` fortgesetzt. Keine Texte, keine Straßen, keine Ziele: nur Zahlen und Längen. Die SD-Karte „install" kopiert sie als `hook_*` ([`PFEILE.md`](PFEILE.md), Abschnitt „Spuren") |
| `/dev/shmem/mst2_eu_alt111`, `mst2_eu_alt111_gop` | das letzte Bild des iPhones und der Verlauf der Bilder seit dem letzten Schlüsselbild (Speicherobjekte, keine Textdateien) |
| Flag-Wort in `mst2_eu_alt111` (Versatz 12) | **untere 16 Bit = Bild-Flags** (1 aktiv, 2 Konfiguration, 4 Schlüsselbild, 8 Stopp), **obere 16 Bit = Lebenszeichen-Zähler** des CarPlay-Teils (zählt die Keepalive-Pakete 2 und 5 des iPhones; 1…65535, danach wieder 1, nie 0; ein einziger 32-Bit-Schreibzugriff). Der Zähler hält bei stehender Karte die Übernahme am Leben (Austritt `leave_idle` nach 100 s ohne Bild **und** ohne Lebenszeichen). Wer das Wort liest, maskiert mit `0xFFFF` (gemeinsame Konstante `DCC_VIDEO_FLAG_MASK`); der Zähler selbst kommt über `dcc_video_slot_keepalive()`. Keine neue Datei, kein Schalter |
| Neue Zähler in `hook_mst2-eu-stage-airplay.txt` und `hook_mst2-eu-carrier.state` (beta.25) | CarPlay-Teil: `keepalive_seen` (Keepalive-Pakete), `keepalive_flag_writes` (davon in den Zähler geschrieben). Videoteil, Träger-Datei: `keepalive_bits_seen` (Änderungen des Zählers), `alive_notes` (dem Träger gemeldet), `pts_bumps` (Übernahmen mit angehobenem Zeitstempel-Versatz, Fenster 44999 Takte), `patch_profile_idc` / `patch_compat` / `patch_level` (worauf die PMT gepatcht wurde), `sps_width` / `sps_height` / `sps_unreadable` (Bildgröße aus dem SPS des letzten Schlüsselbilds nach Beschnitt, nur zur Anzeige; eigener Leser `native/video/src/dcc_sps.c`). Auswertung: [`DIAGNOSE.md`](DIAGNOSE.md), Schritte c3 und c7 |
| `/dev/shmem/mst2-eu-map-owner.state`, `-recovery.state` | Zustand des Kartenbesitzers und der Kombi-Wiederherstellung im HMI-Bündel |

**Deinstallation:** sie entfernt (seit beta.25) den **ganzen eigenen Ordner** im Radio samt allen Optionsdateien (`cards.mode`, `eta.mode`, `speedlimit.mode`, `layout.mode`,
`carplay.cluster`) und jeder weiteren Datei darin. Vorher kopiert sie diese Dateien auf die Karte (`backup_von_mmi/eigener-ordner/`), damit nichts verloren geht. Die Journale unter
`/persistence` und die Datei `/persistence/mst2-eu-off` werden ebenfalls entfernt.

## Hinweis zum Probelauf: kurze Zündungswechsel

Nach der Installation ist der erste Start ein **Probelauf** (Phase P): bis zu **2** Starts ohne Bestätigung sind erlaubt, der **3.** schaltet alle Teile ab (Phase T). Bestätigt wird ein
Start erst, wenn das Radio **lange genug lief**: der Videoteil bestätigt bei **120 Sekunden Betriebszeit des Radios** (seit dem Systemstart, nicht seit dem Start des Teils), das HMI-Bündel nach etwa 2 Minuten ab seinem Start; ein misslungener Schreibvorgang wird ab beta.25 alle 10 s wiederholt
(höchstens 12 Versuche). Wer direkt nach der Installation mehrmals hintereinander die Zündung nur kurz (unter 2 Minuten) ein- und ausschaltet, löst den Schutz
darum aus, **ohne dass etwas kaputt ist**. Das Radio läuft dann wie ohne das Projekt, **dauerhaft**. Abhilfe vorher: **nach der Installation nicht mehr als zwei kurze Starts hintereinander** und vor dem nächsten Start das Radio mindestens 2 Minuten laufen lassen; ist der Schutz schon
ausgelöst, die Datei `mst2-eu-rearm` auf die Karte legen (siehe oben) oder neu installieren. Ab beta.25 ist das Auslösen sichtbar (Zeile `PROTECTION TRIPPED`, erste Zeile der Diagnose).

## Startpfad der Installation (Bau-Variante) und Marke der Installationskarte

**Startpfad.** Das Paket wird in einer von zwei Varianten gebaut (`tools/build-stage.cjs --start-path=bildtest|kette`, Umgebungsvariable `MST2_STAGE_STARTPATH` oder `stage.startPath` im Ziel; Standard: `bildtest`). Die Variante steht in `stage.conf` (`STARTPATH`) und in der Ausgabe des Installers (Zeile „Startpfad").

| | `bildtest` (Standard) | `kette` (wie bis beta.25) |
|---|---|---|
| `procman_core.cfg`, Zeile `MediaHandler` | **unverändert wie im Original** (kein `LD_PRELOAD`) | `LD_PRELOAD` der `launch`-Bibliothek (iPod-Kette) |
| `procman_core.cfg`, `NavigationServer` und `CarPlay` | je eine Bibliothek per `LD_PRELOAD` (Video, AirPlay) | wie `bildtest` |
| `iap2.cfg` | Original mit **genau einer** Änderung: `[nowplaying]` `enable=yes` (Original: `no`); **kein** `[ident]`-Abschnitt; 1 Byte länger | Original plus Abschnitt `[ident]` (`sendmsgs=0x5200,0x5203`, `recvmsgs=0x5201,0x5202,0x5204`) |
| Zielführungsdaten des Telefons (Pfeile) | **nicht** angeboten: die Komponente wird dem iPhone nicht gemeldet, der Sender bleibt still | angeboten |

In beiden Varianten haben `procman_core.cfg` und `runHMI.sh` **dieselbe Länge und denselben CRC32 wie das Original** (`tools/crc-neutral.cjs`); `iap2.cfg` hat keine CRC-Kette. Die Bibliotheken `libmst2_eu_launch.so` und `libmst2_eu_ipod.so` bleiben in beiden Varianten im Paket und im eigenen Ordner (so bleiben Prüfungen, Deinstallation und Dauerkarte unverändert); bei `bildtest` wird nur nichts mehr durch sie geladen. Die Deinstallation stellt in beiden Fällen genau die Originale wieder her. Eine Dauerkarte (Deinstallation) erkennt „unsere" `iap2.cfg` an der Fassung **ihres** Pakets: sie sollte aus demselben Stage-Ordner gebaut sein wie die Installationskarte (liegt auf dem Radio die Sicherung der Installation, wird auch eine Datei der anderen Variante zurückgesetzt).

**Marke `install_versucht.txt` (Installationskarte).** Die Karte installiert nach einem Versuch nicht blind erneut. Eine **gelungene** Installation (Installer und Kartensicherung in Ordnung) fügt der Marke eine Zeile `ERFOLG ...` hinzu. Beim nächsten Start gilt: `.installed` auf dem Radio vorhanden → nur Protokoll; Marke **mit** `ERFOLG` und Radio **sauber** (weder `.installed` noch Sicherungsordner) → Marke wird gelöscht und **neu installiert**; Marke **ohne** `ERFOLG` (abgebrochener oder fehlgeschlagener Versuch) oder Radio nicht sauber → nur Protokoll (neuer Versuch: die Datei `mst2d-carplay-aid/install_versucht.txt` auf der Karte löschen). Im Protokoll-Betrieb steht in `FERTIG_OK.txt` als **erste Zeile** `NICHTS installiert (nur Protokoll)`.
