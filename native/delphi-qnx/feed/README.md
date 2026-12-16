# Werks-Encoder-Einspeisung (Decoder-Teil) / Factory-encoder feed (decoder part)

**Deutsch:** Die Einspeisung entpackt das H.264-Bild des Telefons auf der CPU des Radios und schreibt es in den Eingabepuffer des Werks-Karten-Encoders (`src/ve_feed.c`). Der Decoder ist **FFmpeg 6.1.5** (libavcodec + libavutil, LGPL-2.1+, nur `h264`, kein Netzwerk-, Format- oder Filtercode). Nichts davon liegt in diesem Repository; gebaut wird aus dem unveränderten Quellarchiv (sha256 siehe unten). (1) `build_ffmpeg.sh` im QNX-6.5-Werkzeugbild baut `libavcodec.a`/`libavutil.a`; (2) `build_decoder.sh` bindet `ve_decode.c` zu `dcc_decoder.o`; (3) `FEED_OBJ=…/dcc_decoder.o sh ../build.sh` baut das Gate mit Einspeisung, ohne `FEED_OBJ` ohne Einspeisung und ohne FFmpeg. Der Decoder ist stumm; die benötigten C-/Mathe-Funktionen werden zur Laufzeit in den Bibliotheken des Radios gesucht (`verify.sh` listet sie). **Vor jeder Weitergabe gebauter Dateien** sind die LGPL-Pflichten zu erfüllen (Quell- und Objektbereitstellung, Lizenztext).

**English:**

The feed decodes the phone's H.264 picture on the radio's CPU and writes it into the input buffer of the factory map encoder (see `src/ve_feed.c`).
The decoder is **FFmpeg 6.1.5** (libavcodec + libavutil, LGPL-2.1-or-later, decoder `h264` only, no network/format/filter code). Nothing of FFmpeg is stored
in this repository; it is built from the unmodified source archive (sha256 `b8c8e926b948c14df1264cd0beac1c773df9170ac9cac97bdf1275cd3d385902`,
https://ffmpeg.org/releases/ffmpeg-6.1.5.tar.gz).

1. `build_ffmpeg.sh` (inside the QNX 6.5 toolchain image, archive in `/w`, output in `/w/out`): builds `libavcodec.a`, `libavutil.a` and copies the public headers.
2. `build_decoder.sh` (same image, `FFMPEG_OUT` = that output): compiles `ve_decode.c` and links one relocatable object `dcc_decoder.o`.
3. `FEED_OBJ=.../dcc_decoder.o sh ../build.sh`: builds the gate with the feed. Without `FEED_OBJ` the build is the one without any feed and without FFmpeg.

The decoder is silenced (no log output). The libc/libm functions it calls are looked up in the radio's own libraries at run time (`verify.sh` lists them).
