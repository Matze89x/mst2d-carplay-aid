# CarPlay map in the instrument cluster: Delphi MST2 with AID 2 (10.25")

**English** · [Polski](README.pl.md)

> [!WARNING]
> **This has run in exactly one car.** It changes system files of the radio. A mistake or another version can leave you without navigation, without
> CarPlay or with a radio that does not start. There is no warranty of any kind. Do not install it unless you can get your radio back on your own.
>
> | | The only tested combination |
> |---|---|
> | Car | Volkswagen Polo GTI (AW), 2019 |
> | Radio | Delphi Discover Media `3Q0 035 864 C` |
> | Firmware | `MST2_EU_VW_P0879D`, variant `STD2Nav_EU_VW` |
> | Cluster | Active Info Display, 10.25", `2G0 920 790 B` |
> | Phone | iPhone 18 Pro Max, iOS 27.2.1 |
>
> **Not for the 12.3" cluster (AID 1).** The picture size is fixed when the program is built. For AID 1 use the
> [original project](https://github.com/Matze89x/mst2d-carplay-aid). The installer refuses other firmware, but **it cannot check the cluster**.

This is a fork of [Matze89x/mst2d-carplay-aid](https://github.com/Matze89x/mst2d-carplay-aid) (beta.34, commit `9510d15`). Matze's project did the hard
part: the way of the CarPlay picture into the cluster. This fork adapts it to the 10.25" cluster and adds what was missing for daily use.
Matze's own description is in [README.upstream.md](README.upstream.md); where the two differ, this page is right for this fork.

## What works in the car

- **CarPlay map in the cluster while the radio shows something else.** Tested with Apple Maps, Google Maps and Waze. The picture is 1010×376 pixels, at up to 15 pictures per second.
- **Turn arrows, distance and instructions** in the cluster's own display, also with the CarPlay map switched off.
- **Steering wheel:** zoom, and holding OK switches between "map only" and "with instructions".
- **Music:** title, artist and cover in the cluster. The MEDIA screen of the radio shows the CarPlay track with next, previous, play/pause and a progress bar.
- **Sound source:** switching between phone, CD and radio works, and pressing play on the phone takes over from both.
- **CarPlay screen:** it opens when the phone connects, with the APP key and from the menu, and no longer by itself.
- **Settings menu** "CarPlay AID" in the main menu of the radio, in English, German and Polish. Most changes apply without unplugging the phone.

## Known limits

- The map in the cluster is **always dark**. The setting for its colours exists, but the phone has not reacted to it so far. Daylight has not been fully tested.
- The progress bar on the MEDIA screen is about one second late.
- Turn banners in other CarPlay apps still appear. I found no way to stop them from the radio.
- Waze always shows its instructions at the top.
- **Not tested:** long drives (the longest were about 20 minutes), many short starts in a row, daily use without the SD card, any other car.
- "Automatic" map colours use the sunrise and sunset of central Poland (`DayNight.java`).

## Before you start

You need:

1. The exact radio, firmware and cluster from the table above.
2. **A radio that runs `delphi.sh` from the SD card** (for example after the Congo & Duke activator), or a working root shell. This project does not unlock anything.
3. Your own copy of the firmware `MST2_EU_VW_P0879D`. No firmware is included here, and please do not ask for it.
4. A FAT32 SD card that the radio can write to, and a stable power supply while you install.
5. A way to restore the radio that you have tried before.

## Easy way: the release ZIP

You do not have to compile anything. Four files on the card are changed files of the VW firmware and may not be shared, so a page in your browser makes
them from your own firmware:

1. Download `mst2d-carplay-aid2-….zip` from the [releases](https://github.com/orzech1994/mst2d-carplay-aid/releases) and extract it.
2. Open `make-card.html` in Chrome, Edge or Firefox. It works without internet and sends nothing.
3. Enter the part number of your cluster and choose `EXTBIN_APPS.bin` and `STDF.bin` from your firmware. The page says in which folders they are.
4. Extract the saved `aid2-sd-card.zip` onto the SD card and go on with [Install](#install).

The page checks both files against the known checksums. It cannot check whether the number of the cluster is true.
**Do not pass on the finished card.**

## Build it yourself

Tested on Debian 13 (also as WSL on Windows) with clang 19, and with Java 8. You do not need the QNX SDK.

```sh
sudo apt install clang lld binutils-arm-none-eabi make curl xz-utils patch python3 nodejs git
git clone -b aid2-p0879d https://github.com/orzech1994/mst2d-carplay-aid.git
cd mst2d-carplay-aid
```

`FW` is the folder `MST2_EU_VW_P0879D_MU0879/STD2Nav_EU_VW` of your firmware, `JDK8` the folder of a JDK 8.

```sh
# 1. unpack the programs of the radio from your firmware
mkdir -p build/fw && tar -xzf "$FW/MMC01/EXTBIN_APPS/1/default/EXTBIN_APPS.bin" -C build/fw
APPS=build/fw/extbin/apps.tmp

# 2. native part: downloads FFmpeg, musl and compiler-rt, checks their checksums, builds everything into build/native/out
bash native/delphi-qnx/build_all.sh

# 3. HMI part (Java)
python3 tools/hmi-classpath.py "$APPS/bin/vwjxe.ifs" build/MIBHMI.jar
sh hmi/build.sh build/MIBHMI.jar "$JDK8"

# 4. the package for the SD card (the folder build/package must not exist yet)
node tools/build-stage.cjs targets/MST2_EU_VW_P0879D.json "$APPS" "$FW/AP_ZR_NAV2/STDF/1/default/STDF.bin" \
  build/native/out hmi/build/mst2-eu-rgi-hmi.jar build/package --start-path=kette
```

`--start-path=kette` is needed for the arrows. Step 4 compares your firmware with the known checksums and stops if anything differs.
The path of the repository must not contain spaces; otherwise give `build_all.sh` another work folder.

To make a release ZIP: `node tools/release/make-release.cjs build/native hmi/build/mst2-eu-rgi-hmi.jar build/release`.

Tests on the computer: `npm test`, `sh native/delphi-qnx/host_test.sh`, `sh hmi/test.sh "$JDK8"`. `tools/rehearse-install.sh` tries install and
uninstall on a copy of the files, without a radio.

## Install

**With an activator that starts `delphi.sh`** (card from the release ZIP):

1. `delphi.sh` and the folder `mod` must be directly on the card. Unplug the iPhone, put the card in and switch the radio on.
2. Green screen: installed. Take the card out and restart the radio. Red screen: not installed; the reason is in `status/log.txt` on the card.
   For another try delete the folder `status`.

If the card stays in the radio, nothing more happens. An earlier version of the mod is replaced and the menu settings stay.

**With a root shell:**

1. Put the card in (from the ZIP: folder `mod`; built yourself: contents of `build/package`), log in and find the card with `mount`. Unplug the iPhone.
2. Check only, this changes nothing: `ksh install.sh --check` in that folder.
3. Install: `ksh install.sh`. Wait for the message that the installation was successful, then restart the radio.

The installer backs up the four files it changes, on the radio and in the folder `sd-backup` next to it on the card. **Keep `sd-backup`.**
After several failed starts the mod switches itself off ([docs/SCHUTZ.md](docs/SCHUTZ.md)).

Then connect the iPhone, open a map app and choose the map view in the cluster. For the smoothest picture I use "Picture directly, no conversion" and
15 pictures per second (menu "CarPlay AID", "Picture and speed").

## Uninstall

- **With an activator:** create a folder named `uninstall` on the same card, put it in and switch the radio on. After the green screen take the card out and restart.
- **With a root shell:** `ksh uninstall.sh` in the same folder as `install.sh`, then restart the radio.

It puts back the original files, checks them and removes everything of the mod. If the radio does not start properly but the root shell works, run this first.

## Problems

The button "Save logs to card" (menu "CarPlay AID", "Information") copies the logs to the SD card. **Look through them before you share them:** they can contain
street names, song titles and names of devices, and saved map pictures show where the car was.

Please report problems with this fork here and not to Matze. All switches and files are described in [docs/SCHALTER.md](docs/SCHALTER.md) (German and English).

## Thanks

- [Matze89x](https://github.com/Matze89x/mst2d-carplay-aid): the project this fork is built on
- [cartellone99](https://github.com/cartellone99/delphi-carplay-cluster-bridge), [tehfalcon-vw](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps) and
  [KleinDevEur](https://github.com/KleinDevEur/mst2-eu-carplay-maps): the projects before it
- [tetesh](https://github.com/tetesh/mst2-delphi-mod): the settings menu, and facts about the map address
- [costyn33l](https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC): the FFmpeg patch, and the ideas for asking again for a lost picture and for the record of the last drive

The analysis and the code of this fork were made with the help of an AI assistant (Claude). The tests in the car are my own.

## Licences

- **MIT** ([LICENSE](LICENSE)) for the code of the original project and the changes of this fork.
- **PolyForm Noncommercial 1.0.0** for the menu in [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/). The built HMI jar contains it, so it is
  **for noncommercial use only**.
- **LGPL-2.1 or later** for FFmpeg and for the patch `native/delphi-qnx/feed/ffmpeg-6.1.5-arm-aligned.patch`.

Details are in [NOTICE](NOTICE). This is an independent private project. Volkswagen, Apple, CarPlay and all other names belong to their owners.
