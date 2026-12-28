# Werks-Encoder-Einspeisung (Decoder-Teil) / Factory-encoder feed (decoder part)

> **AID2-Fork / AID2 fork:** `bash ../build_all.sh` macht alle Schritte dieser Seite in einem Aufruf, ohne QNX-SDK. / `bash ../build_all.sh` does all steps of this page in one call, without the QNX SDK.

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

## NEON, Speicher, Absturzschutz (ab beta.32/beta.33) / NEON, memory, crash guard

**Deutsch:** `ve_mem.c` gibt dem Decoder Speicher über einfaches `malloc` (die ausgerichtete Anforderung der C-Bibliothek des Radios wird gemieden). `ve_guard.c` fängt Fehler im Decoder ab. `NEON=1 sh build_ffmpeg.sh` baut zusätzlich die NEON-Routinen von FFmpeg ein (zur Laufzeit wählbar, ab Werk aus). **Dieser Bau nutzt ein geändertes FFmpeg:** einige 2- und 4-Byte-Zugriffe der NEON-Routinen lösen auf dem Radio Fehler aus; die Änderung dafür ist `source/ffpatch/arm-aligned.patch` aus https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC (LGPL-2.1+ wie FFmpeg) Sie liegt **nicht** in diesem Repository (nichts von FFmpeg wird hier gespeichert). Dieselbe Datei gibt es im Fork: <https://github.com/orzech1994/mst2d-carplay-aid/blob/784a7e9/native/delphi-qnx/feed/ffmpeg-6.1.5-arm-aligned.patch> (SHA-256 `8248f175180b28ab568e092dc57afc9224703c25f5b3ff627baa1893b2230f13`). Beim Bau wird sie angegeben: `FF_PATCH=<Datei>`, oder ein vorab geändertes Archiv mit `FF_PATCHED=1`; `build_all.sh` bricht ohne `FF_PATCH` ab. Wer so gebaute Dateien weitergibt, muss die geänderte FFmpeg-Quelle (Archiv + diese Änderung) mit anbieten.

**English:** `ve_mem.c` gives the decoder memory through plain `malloc` (the aligned allocation of the radio's C library is avoided). `ve_guard.c` catches faults inside the decoder. `NEON=1 sh build_ffmpeg.sh` also builds FFmpeg's NEON routines in (chosen at run time, off by default). **That build uses a modified FFmpeg:** some 2 and 4 byte accesses of the NEON routines fault on the radio; the change for it is `source/ffpatch/arm-aligned.patch` from https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC (LGPL-2.1-or-later like FFmpeg) It is **not** stored in this repository (nothing of FFmpeg is kept here). The same file is in the fork: <https://github.com/orzech1994/mst2d-carplay-aid/blob/784a7e9/native/delphi-qnx/feed/ffmpeg-6.1.5-arm-aligned.patch> (SHA-256 `8248f175180b28ab568e092dc57afc9224703c25f5b3ff627baa1893b2230f13`). It is named at build time: `FF_PATCH=<file>`, or an archive changed beforehand with `FF_PATCHED=1`; `build_all.sh` stops without `FF_PATCH`. Whoever passes on files built this way has to offer the modified FFmpeg source (archive + that change) with them.

## Decoder als eigenes Programm / decoder as a program of its own (beta.34)

`build_decoder.sh` baut neben `dcc_decoder.o` das Programm `mst2-eu-decoder` (`ve_program.c` + derselbe Decoder, dynamisch gegen `libc.so.3` und `libm.so.2` des Radios). `build.sh` legt es zu den Bibliotheken, wenn es neben `FEED_OBJ` liegt; `tools/build-stage.cjs` nimmt es dann ins Paket. Das Programm enthält FFmpeg (LGPL): wer es weitergibt, legt Lizenztext und Quelle (bei NEON: die geänderte Quelle) dazu.

`build_decoder.sh` also builds the program `mst2-eu-decoder` (`ve_program.c` + the same decoder, dynamically linked against the radio's `libc.so.3` and `libm.so.2`). `build.sh` puts it next to the libraries when it lies beside `FEED_OBJ`; `tools/build-stage.cjs` then takes it into the package. The program contains FFmpeg (LGPL): whoever hands it on adds the licence text and the source (with NEON: the modified source).
