#!/bin/bash
# Builds everything that runs on the radio: the decoder, the five libraries and the decoder program. One command, public sources only.
#
# Usage:  bash native/delphi-qnx/build_all.sh [<work folder>]        (default: build/native in the repository; the result is in <work folder>/out)
# Needs:  Debian 13 or similar with  clang lld binutils-arm-none-eabi make curl xz-utils patch
#
# The decoder has the NEON routines of FFmpeg in it, switched on at run time, and plain C for everything else. It goes into the gate library and into the
# separate program (this is the build that ran in the car).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd); WORK=${1:-"$ROOT/build/native"}; mkdir -p "$WORK"; WORK=$(cd "$WORK" && pwd)
case "$WORK" in *" "*) echo "the work folder must not have spaces in its path (FFmpeg): $WORK"; exit 1;; esac
bash "$ROOT/tools/qnx-toolchain/setup.sh" "$WORK/qnx"; Q=$WORK/qnx; export PATH="$Q/bin:$PATH"; P=arm-unknown-nto-qnx6.5.0eabi-
FF=ffmpeg-6.1.5.tar.gz; [ -f "$WORK/$FF" ] || curl -fsSL -o "$WORK/$FF" https://ffmpeg.org/releases/$FF
echo "b8c8e926b948c14df1264cd0beac1c773df9170ac9cac97bdf1275cd3d385902  $WORK/$FF" | sha256sum -c -

D=$WORK/decoder; rm -rf "$D"; mkdir -p "$D/w/out"; ln -s "$WORK/$FF" "$D/w/$FF"
NEON=1 FF_PATCH="${FF_PATCH:?set FF_PATCH to the FFmpeg patch arm-aligned.patch (not stored in this repository, see feed/README.md)}" FF_WORK=$D/w FF_TMP=$D/b JOBS=${JOBS:-$(nproc)} sh "$HERE/feed/build_ffmpeg.sh" || { tail -20 "$D"/w/out/*.log; echo "FFmpeg failed"; exit 1; }
FFMPEG_OUT=$D/w/out OUT=$D/dec sh "$HERE/feed/build_decoder.sh" > "$D/decoder.log" 2>&1 || { tail -20 "$D/decoder.log"; echo "decoder failed"; exit 1; }
( cd "$D/dec"
  # The maths functions go in too (no dependence on the libm of the radio), and only the names of the decoder itself stay visible.
  ${P}ld -r -z noexecstack -o t.o dcc_decoder.o --start-group "$Q/lib/libm.a" "$Q/lib/libgcc.a" --end-group
  ${P}objcopy $(${P}nm t.o | awk '$2~/[TDBRC]/ && ($3~/^dcc_/ || ($3~/^__aeabi_/ && $3!~/memcpy[48]$/)){print "-G " $3}') t.o dcc_decoder.o; rm t.o
  # the ELF flags that programs of the radio carry
  printf '\002\000\000\005' | dd of=mst2-eu-decoder bs=1 seek=36 conv=notrunc 2>/dev/null )

OUT=$WORK/out FEED_OBJ=$D/dec/dcc_decoder.o sh "$HERE/build.sh"
# the program of the SD package (from 0.5.0): makes the changed files on the radio from the radio's own files
OUT=$WORK/out P=$P sh "$HERE/tool/build_tool.sh"
printf '\002\000\000\005' | dd of="$WORK/out/mst2-eu-pkgtool" bs=1 seek=36 conv=notrunc 2>/dev/null
command -v readelf >/dev/null || ln -sf "$(command -v arm-none-eabi-readelf)" "$Q/bin/readelf"
OUT=$WORK/out sh "$HERE/verify.sh" > "$WORK/verify.log" 2>&1 || { tail -20 "$WORK/verify.log"; echo "verify.sh failed"; exit 1; }
tail -1 "$WORK/verify.log"; ls -l "$WORK/out"/libmst2_eu_*.so "$WORK/out/mst2-eu-decoder" "$WORK/out/mst2-eu-pkgtool"
