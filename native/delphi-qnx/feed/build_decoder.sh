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
  -I"$FFMPEG_OUT/include" -I"$HERE/../../video/include" -include "$FFMPEG_OUT/config.h" -c "$HERE/ve_decode.c" -o "$OUT/ve_decode.o"
${P}gcc -Os -marm -mfloat-abi=soft -mno-unaligned-access -fPIC -fvisibility=hidden -Wall -Werror -I"$HERE/../../video/include" -c "$HERE/ve_guard.c" -o "$OUT/ve_guard.o"
LIBGCC=$(${P}gcc -mfloat-abi=soft -print-libgcc-file-name)
${P}gcc -Os -marm -mfloat-abi=soft -mno-unaligned-access -fPIC -fvisibility=hidden -Wall -Werror -c "$HERE/ve_mem.c" -o "$OUT/ve_mem.o"
${P}ld -r -o "$OUT/dcc_decoder_raw.o" -u dcc_dec_open -u dcc_dec_close -u dcc_dec_decode -u dcc_dec_flush -u dcc_dec_set_neon -u dcc_dec_neon -u dcc_dec_abandon \
  "$OUT/ve_decode.o" --start-group "$FFMPEG_OUT/libavcodec.a" "$FFMPEG_OUT/libavutil.a" "$LIBGCC" --end-group
# The decoder's memory calls go to feed/ve_mem.c (plain malloc of the radio), never to the aligned allocation of the radio's C library.
${P}objcopy --redefine-sym posix_memalign=dcc_ff_posix_memalign --redefine-sym free=dcc_ff_free --redefine-sym realloc=dcc_ff_realloc \
  "$OUT/dcc_decoder_raw.o" "$OUT/dcc_decoder_named.o"
${P}ld -r -o "$OUT/dcc_decoder.o" "$OUT/dcc_decoder_named.o" "$OUT/ve_mem.o" "$OUT/ve_guard.o"
rm -f "$OUT/dcc_decoder_raw.o" "$OUT/dcc_decoder_named.o"
${P}nm "$OUT/dcc_decoder.o" | grep " U " | awk '{print $2}' | sort -u > "$OUT/undefined.txt"
if grep -Eq '^(posix_memalign|memalign|aligned_alloc)$' "$OUT/undefined.txt"; then echo "aligned allocation of the C library still in use"; exit 1; fi
if ${P}readelf -sW "$OUT/dcc_decoder.o" | grep -q ' \$t'; then echo "THUMB code in the decoder object"; exit 1; fi
ls -l "$OUT/dcc_decoder.o"
# The decoder as a program of its own (feed/ve_program.c): the same decoder object, linked against the C library and the maths library of the radio.
CF="-Os -marm -mfloat-abi=soft -mno-unaligned-access -Wall -Werror -I$HERE/../../video/include"
${P}gcc $CF -c "$HERE/ve_program.c" -o "$OUT/ve_program.o"
${P}gcc $CF -std=gnu99 -c "$HERE/../../video/src/dcc_nv12.c" -o "$OUT/prog_nv12.o"
# AID2 build: the only file of the program with vector instructions of its own; called only when the decoder uses its vector routines too
${P}gcc -O2 -marm -mfpu=neon -mfloat-abi=softfp -mno-unaligned-access -Wall -Werror -std=gnu99 -I"$HERE" -c "$HERE/ve_limit.c" -o "$OUT/prog_limit.o"
${P}gcc $CF -std=gnu99 -c "$HERE/../../video/src/dcc_video_slot.c" -o "$OUT/prog_slot.o"
${P}gcc -marm -mfloat-abi=soft -o "$OUT/mst2-eu-decoder" "$OUT/ve_program.o" "$OUT/prog_nv12.o" "$OUT/prog_limit.o" "$OUT/prog_slot.o" "$OUT/dcc_decoder.o" -lm
${P}strip "$OUT/mst2-eu-decoder"
if ${P}readelf -sW "$OUT/mst2-eu-decoder" | grep -q ' \$t'; then echo "THUMB code in the decoder program"; exit 1; fi
${P}readelf -d "$OUT/mst2-eu-decoder" | grep NEEDED
ls -l "$OUT/mst2-eu-decoder"
