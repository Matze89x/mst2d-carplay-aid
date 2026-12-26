#!/bin/sh
set -eu
mkdir -p /tmp/b/src /tmp/b/build
tar -xzf /w/ffmpeg-6.1.5.tar.gz -C /tmp/b/src
cd /tmp/b/build
P=arm-unknown-nto-qnx6.5.0eabi-
/tmp/b/src/ffmpeg-6.1.5/configure --cross-prefix=$P --cc=${P}gcc --arch=arm --cpu=cortex-a9 --enable-pic --target-os=qnx \
  --enable-cross-compile --disable-everything --disable-autodetect --disable-programs --disable-doc \
  --disable-avdevice --disable-avformat --disable-avfilter --disable-swresample --disable-swscale --disable-postproc \
  --disable-network --disable-pthreads --disable-asm --disable-fast-unaligned --disable-debug --enable-small \
  --enable-decoder=h264 --enable-parser=h264 --extra-cflags="-include stddef.h -Os -marm -mfloat-abi=soft -mno-unaligned-access -fvisibility=hidden" > /w/out/configure.log 2>&1
make -j6 libavcodec/libavcodec.a libavutil/libavutil.a > /w/out/make.log 2>&1
mkdir -p /w/out/include/libavcodec /w/out/include/libavutil
cp /tmp/b/src/ffmpeg-6.1.5/libavcodec/*.h /w/out/include/libavcodec/
cp /tmp/b/src/ffmpeg-6.1.5/libavutil/*.h /w/out/include/libavutil/
cp libavutil/avconfig.h /w/out/include/libavutil/
cp libavcodec/libavcodec.a libavutil/libavutil.a /w/out/; ls -l libavcodec/libavcodec.a libavutil/libavutil.a > /w/out/RESULT.txt
echo done >> /w/out/RESULT.txt
