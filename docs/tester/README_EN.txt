MST2 CarPlay Maps - tester package 0.1.0-beta.31 - instructions (English)
=========================================================================
Source and documentation: https://github.com/Matze89x/mst2d-carplay-aid

THIS IS AN EXPERIMENT, NOT A FINISHED PRODUCT. PLEASE READ EVERYTHING FIRST.
The package changes four system files of the radio. Use at your own risk, no warranty.
Card 2 restores the original state. Prepare it BEFORE you install.

WHAT IT IS BUILT FOR (everything must match)
- Radio: Delphi MST2, software MST2_EU_VW_P0879D (MU0879) or, from beta.40, MST2_EU_VW_P0883D (MU0883), the version with factory navigation (STD2 Nav).
- Instrument cluster: Active Info Display 12.3 inch, family 5NA 920 791 (map picture 800 x 480).
- The radio is ALREADY unlocked with the "MST2 activator by Congo & Duke" (developer mode: the radio runs a file
  named delphi.sh from an SD card in slot 1). This package does NOT contain the activator and does not unlock anything.
  Without it nothing happens when you insert card 1. How to check: see "BEFORE YOU START".
- iPhone with CarPlay over cable.
- Two SD cards, FAT32. On other radios the installation stops with RED and changes nothing.

BEFORE YOU START - CHECKLIST (do not skip)
[ ] 1. Check the radio software: in the settings of the radio under system/version information.
       It must say MST2_EU_VW_P0879D or MST2_EU_VW_P0883D. Any other text: do not install.
       Do not change the radio software for this test: stay on the version you have.
[ ] 2. The radio was unlocked earlier with the MST2 activator by Congo & Duke. If you do not know what that is,
       the radio is not unlocked: stop here. (A radio with the "NavIgnore" patch is fine, the installer knows it.)
[ ] 3. KEEP THE FIRMWARE READY. Have the complete original firmware for exactly your radio (MST2_EU_VW_P0879D or MST2_EU_VW_P0883D)
       on a separate SD card or at least on your computer BEFORE you install. If nothing works any more
       (radio does not start, card 2 and the off switch do not help), a normal software update with this firmware
       is the last way back. We have never needed it, but do not test without it.
[ ] 4. Two more empty SD cards, formatted FAT32 (32 GB or smaller is the safe choice), for card 1 and card 2.
[ ] 5. Prepare card 2 (uninstall) BEFORE you use card 1.
[ ] 6. If you made a backup with the activator (autobackup), keep that backup too.
[ ] 7. Time: about 45 minutes, car parked, engine running or a charger connected. Never test while driving.

THE WAYS BACK, IN THIS ORDER
1. Card 2 (uninstall) - the normal way. Restores the four original files.
2. Off switch: an empty file named mst2-eu-disable in the root of an SD card - all parts stay off (see "IF SOMETHING GOES WRONG").
3. Last resort: software update with the original firmware you kept ready (checklist point 3).

HOW IT WORKS - EVERYTHING IS OPEN (read before you trust it)
All source code and all findings are public. Nothing in this package is secret.
- Overview and current state:      https://github.com/Matze89x/mst2d-carplay-aid
- How the parts work together:     https://github.com/Matze89x/mst2d-carplay-aid/blob/main/docs/ARCHITECTURE.md
- Which files are changed and why: https://github.com/Matze89x/mst2d-carplay-aid/blob/main/docs/AENDERUNGEN.md
- Protection, boot guard, off switch: https://github.com/Matze89x/mst2d-carplay-aid/blob/main/docs/SCHUTZ.md
- All switches and option files:   https://github.com/Matze89x/mst2d-carplay-aid/blob/main/docs/SCHALTER.md
- Turn arrows:                     https://github.com/Matze89x/mst2d-carplay-aid/blob/main/docs/PFEILE.md
- What happened in the car so far: https://github.com/Matze89x/mst2d-carplay-aid/blob/main/docs/FAHRZEUGTESTS.md
- History of all versions:         https://github.com/Matze89x/mst2d-carplay-aid/blob/main/CHANGELOG.md
- Menu (third-party code, own licence): https://github.com/Matze89x/mst2d-carplay-aid/tree/main/third_party/tetesh-mod-menu
- Questions and reports:           https://github.com/Matze89x/mst2d-carplay-aid/issues

WHAT IS NEW COMPARED WITH beta.28
- The program parts are the same as in beta.28 (the state with which the picture ran in the car).
- New 1: the factory arrows in the cluster are SWITCHED ON (turn symbol, distance, street through the display of the factory navigation).
  In this combination that has NEVER run in a car. This test is meant to show exactly that.
- New 2: the iPhone is offered the picture size of the 12.3 inch cluster (800 x 480). Expected: no bars, nothing cut off.
  That has never run in a car either.
- New 3 (beta.30): title, artist and album of the iPhone in the cluster instead of only "Apple CarPlay". Not checked in any car yet.
- New 4 (beta.31): a settings menu in the radio. The main menu (MENU key) gets a tile "CarPlay AID". Not checked in any car yet.
- New 5 (beta.31): cover art in the cluster, as an experiment. For this the radio reports the source to the cluster as USB
  while CarPlay plays. Not checked in any car yet. Can be switched off in the menu (page Music).

WHAT THIS VERSION CANNOT DO
- No Android Auto through this package: Android Auto runs unchanged as from the factory.
- The menu exists only on radio software 0879 and 0883 with 800 x 480. On other versions no tile appears.

WHAT IS IN THE PACKAGE
- CARD1_INSTALL     content for card 1 (installation and logging).
- CARD2_UNINSTALL   content for card 2 (uninstall; its own description LIESMICH_DE.txt is German, the steps are below).
- REPORT_TEMPLATE.txt  template for your report.
- LICENSES          licence texts.

PREPARE THE CARDS
0. Unpack the ZIP file on your computer first. Do not copy the ZIP itself onto a card.
1. Card 1: copy the CONTENT of the folder CARD1_INSTALL into the root of the card.
   The root then holds: delphi.sh and the folder mst2d-carplay-aid.
2. Card 2: copy the CONTENT of the folder CARD2_UNINSTALL into the root of the second card.
3. Always eject a card on the computer before you pull it.

INSTALLATION
1. Engine running. Take the navigation card out of slot 2. No other card with a delphi.sh in the radio.
2. Card 1 into slot 1. Restart the radio (hold the power button for about 10 seconds).
3. The radio shows BLUE (running), then GREEN (done). On RED: take a photo, do nothing else, use card 2.
   From beta.39 the screens carry English text: PLEASE WAIT, INSTALLATION COMPLETE, UNINSTALL COMPLETE or STOPPED.
   If your radio shows the plain factory pictures instead, the colours mean the same.
4. Restart the radio once more, then wait 2 minutes. Card 1 stays in.
5. Put the navigation card back into slot 2.
Not more than two short starts (under 2 minutes) in a row: otherwise the boot protection switches all parts off.

TEST A - picture through the radio's encoder (1st connection after the radio start)
1. Do NOT start the factory navigation, no factory route guidance active.
2. Plug in the iPhone, CarPlay starts. Start a route in the maps app.
3. Switch the cluster to the navigation/map view. Wait 3 minutes.
4. Photos of the cluster (with the time) and of the radio.

TEST B - the iPhone's picture passed through unchanged (2nd connection)
1. Unplug the iPhone, wait 10 seconds, plug it in again.
2. As in test A: route running, cluster on the map view, wait 3 minutes, photos.
From the 3rd connection on, the way of test A runs again. After a radio restart the count starts again.

TEST C - factory arrows
1. Use Apple Maps or Google Maps. Waze sends no turn data, no arrow can come there.
2. No route may be open on the iPhone before you plug it in. Plug in, then start a NEW route.
3. Switch the cluster once to the map view and once to another view (for example classic dials).
4. Does a turn symbol with a distance appear in the cluster? Photo. Does it match the iPhone?
5. End the route: does the arrow disappear in the cluster?

TEST D - title and artist in the cluster (new since beta.30, not checked in any car yet)
1. Start music on the iPhone (Apple Music, Spotify or a podcast), sound plays through CarPlay.
2. Switch the cluster to the media/audio view.
3. From the factory it only says "Apple CarPlay" there. Does it now show the title, with artist and album? Photo.
4. Pick the next track: does the text in the cluster follow within 2 to 3 seconds?
5. Stop the music or unplug the iPhone: is the factory text or the other source back?
TEST E - menu in the radio (new in beta.31, not checked in any car yet)
1. Press MENU on the radio. Is there a tile "CarPlay AID"? Photo of the main menu.
   The tile can be missing for up to 2 minutes after the radio start.
2. Tap the tile. There are the pages Cluster display, Turn arrows, Music, Experiments, Installed and Status.
   (The menu is German when the radio language is German, otherwise English.) Photo of every page.
3. On the page Music switch "Title and artist in the cluster" off, Save. Does the cluster show "Apple CarPlay" again?
   Then switch it on again and save.
4. Restart the radio: are the saved settings still shown like that in the menu?
5. Do the other tiles of the main menu (radio, media, phone ...) still work as usual?
The menu changes no system files. It keeps the settings in one small file, which card 2 removes again.
Switching the menu off without uninstalling is not possible without access to the radio; on trouble use the off switch below.

TEST F - cover art in the cluster (new in beta.31, an experiment, not checked in any car yet)
1. Music plays through CarPlay, cluster on the media/audio view (as in test D).
2. Does the cover art of the iPhone appear next to the title? Photo.
3. Pick the next track: does the picture follow? How long does it take?
4. Does the cluster show anything wrong meanwhile (USB symbol, empty lists, an old picture of another source)? Photo.
5. Change to radio (FM/DAB) and back: is the display in the cluster right again afterwards?
If the cluster shows nonsense with the cover art: in the menu on the page Music switch "Cover art in the cluster" off, Save.

IF THE CLUSTER STAYS AT "map display is being started..."
Car off, lock it, wait 5 minutes, try once more.

END OF THE TEST
End the route, unplug the iPhone, ignition off, wait 2 minutes, only then pull card 1.
Never pull a card while the radio is running.

CHANGING TO A NEWER VERSION (from beta.42)
- beta.41 or later is installed: prepare card 1 with the NEW package (empty the card first, keep a copy of the old folder
  mst2d-carplay-aid for us), put it in, restart the radio. BLUE, then GREEN: the radio was updated. Your settings and
  the backup of the original files on the radio stay. Restart the radio once more by hand.
  RED: nothing or not everything was changed; leave the card in and restart once. If it stays RED, use card 2.
- beta.40 or older is installed: uninstall with card 2 first, then install with card 1.
- No update has run on a radio yet. If you are the first, please send the folder from card 1.

UNINSTALL
1. Card 1 out. Card 2 into slot 1. Restart the radio.
2. BLUE, then GREEN and the picture stays: it was cleaned up. Restart the radio ONCE more.
   GREEN and the picture disappears after about 10 seconds: the radio was already clean.
   RED: nothing was changed. The reason is in STATUS.txt on the card.

IF SOMETHING GOES WRONG
- The radio restarts several times or the cluster shows nonsense: on the computer put an EMPTY file named
  mst2-eu-disable (no extension) into the root of an SD card, card into slot 1, restart the radio.
  All parts then stay off. After that uninstall with card 2.
- No picture: the factory map stays. That is no damage, please report it anyway.
- Nothing happens at all when card 1 is in (no BLUE, no GREEN, no RED): the radio is not unlocked or the card is not
  FAT32 or the files are not in the root of the card. Nothing was changed.
- The radio does not start any more and neither card 2 nor the off switch helps: install the original firmware
  you kept ready with a normal software update. Then report what happened.

KNOWN PROBLEMS (first drive)
- The picture stutters, it feels like about 4 pictures per second, measured about 10.
- "Map display is being started..." appears several times in between.
- The picture hung once, the radio restarted once.
- The known problems come from beta.28 with the old picture size. Whether 800 x 480 changes them is open.

REPORT
- Fill in REPORT_TEMPLATE.txt, add photos.
- Send the whole folder mst2d-carplay-aid from card 1 (it holds the folders sd_lauf...).
- PRIVACY: the logs can contain street names and destinations of your test drive.
  Drive a route you do not mind sharing.
- Please no vehicle identification number and no number plates on photos.

LICENCES
- Project: MIT (LICENSES/LICENSE_MIT_project.txt, NOTICE_project.txt).
- EXCEPTION menu: the menu contains source code of the project tetesh/mst2-delphi-mod under the licence
  PolyForm Noncommercial 1.0.0 (LICENSES/PolyForm-Noncommercial-1.0.0_menu.md, README_menu_third_party.md).
  Required Notice: Copyright (c) 2026 tetesh (https://github.com/tetesh)
  The file mst2-eu-rgi-hmi.jar may therefore be used and passed on for NONCOMMERCIAL purposes only.
- The file libmst2_eu_video_gate.so contains the H.264 decoder of FFmpeg 6.1.5, unmodified, built with only the
  H.264 decoder and parser, under the LGPL 2.1 or later (LICENSES/FFmpeg_COPYING.LGPLv2.1.txt).
  Source: https://ffmpeg.org/releases/ffmpeg-6.1.5.tar.gz
  (SHA-256 b8c8e926b948c14df1264cd0beac1c773df9170ac9cac97bdf1275cd3d385902).
  Build instructions and all of our source code, for rebuilding with your own FFmpeg version:
  in the repository under native/delphi-qnx/feed/. On request through the repository we also send the FFmpeg source.
