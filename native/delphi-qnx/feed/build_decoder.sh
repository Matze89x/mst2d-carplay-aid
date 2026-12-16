#!/bin/sh
# Builds the decoder object for the factory-encoder feed: FFmpeg 6.1.5 (LGPL, decoder h264 only) + feed/ve_decode.c, linked into ONE relocatable
# object (dcc_decoder.o) that native/delphi-qnx/build.sh links into the video gate. Runs inside the QNX toolchain image; needs the FFmpeg
# build of local-parked/ffmpeg-src (libavcodec.a, libavutil.a, include/) as FFMPEG_OUT. Nothing of FFmpeg is stored in this repository.
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
FFMPEG_OUT=${FFMPEG_OUT:?set FFMPEG_OUT to the folder with libavcodec.a, libavutil.a and include/}
OUT=${OUT:-"$HERE/../build-feed"}
P=arm-unknown-nto-qnx6.5.0eabi-
mkdir -p "$OUT"
${P}gcc -Os -marm -mfloat-abi=soft -mno-unaligned-access -fPIC -fvisibility=hidden -include stddef.h -include string.h -Wall -Werror \
  -I"$FFMPEG_OUT/include" -I"$HERE/../../video/include" -c "$HERE/ve_decode.c" -o "$OUT/ve_decode.o"
LIBGCC=$(${P}gcc -mfloat-abi=soft -print-libgcc-file-name)
${P}ld -r -o "$OUT/dcc_decoder.o" -u dcc_dec_open -u dcc_dec_close -u dcc_dec_decode -u dcc_dec_flush \
  "$OUT/ve_decode.o" --start-group "$FFMPEG_OUT/libavcodec.a" "$FFMPEG_OUT/libavutil.a" "$LIBGCC" --end-group
${P}nm "$OUT/dcc_decoder.o" | grep " U " | awk '{print $2}' | sort -u > "$OUT/undefined.txt"
ls -l "$OUT/dcc_decoder.o"
