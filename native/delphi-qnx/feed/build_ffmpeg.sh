#!/bin/sh
set -eu
# Folders and number of parallel jobs can be set from outside; the defaults are the ones of the toolchain image.
# AID2 build: -O2 instead of --enable-small/-Os, this is the build that ran in the car (less work per picture).
W=${FF_WORK:-/w}; B=${FF_TMP:-/tmp/b}; JOBS=${JOBS:-6}
mkdir -p $B/src $B/build
tar -xzf $W/ffmpeg-6.1.5.tar.gz -C $B/src
cd $B/build
P=arm-unknown-nto-qnx6.5.0eabi-
# NEON=1 builds the decoder with FFmpeg's NEON routines in addition to plain C (chosen at run time, see ve_decode.c). The radio faults on some of the
# 2 and 4 byte accesses in those routines, so this build needs a change to FFmpeg's assembler files, given as FF_PATCH (a patch file for
# ffmpeg-6.1.5, LGPL like FFmpeg: ffmpeg-6.1.5-arm-aligned.patch in this folder, see feed/README.md). Without NEON=1 the build is plain C from the unchanged source.
# stddef.h in front of every C file, but not of the assembler files
printf '#ifndef __ASSEMBLER__\n#include <stddef.h>\n#endif\n' > $B/pre.h
NEON=${NEON:-0}
ASM="--disable-asm"; FPU=""
if [ "$NEON" = 1 ]; then
  # FF_PATCHED=1: the archive in /w already carries the change (applied beforehand, for a toolchain image without the patch program)
  if [ "${FF_PATCHED:-0}" != 1 ]; then
    [ -f "${FF_PATCH:-}" ] || { echo "NEON=1 needs FF_PATCH or FF_PATCHED=1"; exit 1; }
    patch -s -p1 -d $B/src/ffmpeg-6.1.5 < "$FF_PATCH"
  fi
  ASM="--enable-asm --enable-neon --disable-inline-asm --enable-runtime-cpudetect"; FPU="-mfpu=neon -mfloat-abi=softfp"
fi
$B/src/ffmpeg-6.1.5/configure --cross-prefix=$P --cc=${P}gcc --arch=arm --cpu=cortex-a9 --enable-pic --target-os=qnx \
  --enable-cross-compile --disable-everything --disable-autodetect --disable-programs --disable-doc \
  --disable-avdevice --disable-avformat --disable-avfilter --disable-swresample --disable-swscale --disable-postproc \
  --disable-network --disable-pthreads $ASM --disable-fast-unaligned --disable-debug --optflags=-O2 \
  --enable-decoder=h264 --enable-parser=h264 --extra-cflags="-include $B/pre.h -marm ${FPU:--mfloat-abi=soft} -mno-unaligned-access -fvisibility=hidden" > $W/out/configure.log 2>&1
# configured with NEON so that the assembler files are taken in, compiled without it: the C code must stay usable on its own, with no vector instruction
if [ "$NEON" = 1 ]; then sed -i "s/-mfpu=neon -mfloat-abi=softfp/-mfloat-abi=soft/g" ffbuild/config.mak; fi
make -j"$JOBS" libavcodec/libavcodec.a libavutil/libavutil.a > $W/out/make.log 2>&1
mkdir -p $W/out/include/libavcodec $W/out/include/libavutil
cp $B/src/ffmpeg-6.1.5/libavcodec/*.h $W/out/include/libavcodec/
cp $B/src/ffmpeg-6.1.5/libavutil/*.h $W/out/include/libavutil/
cp libavutil/avconfig.h $W/out/include/libavutil/
cp config.h $W/out/config.h
cp libavcodec/libavcodec.a libavutil/libavutil.a $W/out/; ls -l libavcodec/libavcodec.a libavutil/libavutil.a > $W/out/RESULT.txt
echo done >> $W/out/RESULT.txt
