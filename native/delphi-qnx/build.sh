#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT=${OUT:-"$HERE/build"}
CLANG=${CLANG:-clang}
LLD=${LLD:-ld.lld}
# -mno-unaligned-access: the radio faults on accesses to addresses that are not aligned; without it neither the factory navigation nor CarPlay started
CFLAGS="--target=armv7a-none-eabi -mno-unaligned-access -marm -mfloat-abi=soft -fPIC -Os -ffreestanding -nostdlib -fno-stack-protector -fno-builtin -fvisibility=hidden -std=c99 -Wall -Wextra -Werror -I$HERE/include -I$HERE/../rgi/include -I$HERE/../video/include"
# The factory-encoder feed (src/ve_feed.c, a decoder object built by feed/build_decoder.sh from FFmpeg) is built in only when FEED_OBJ names that object;
# without it the build is the one of beta.27 and the repository needs no third-party library.
FEED_OBJ=${FEED_OBJ:-}
FEED_DEF=
FEED_LINK=
if [ -n "$FEED_OBJ" ] && [ -f "$FEED_OBJ" ]; then FEED_DEF="-DDCC_FEED"; fi
rm -rf "$OUT"
mkdir -p "$OUT"
$CLANG $CFLAGS -fvisibility=default -c "$HERE/stubs/libc_stub.c" -o "$OUT/libc_stub.o"
$LLD -shared --hash-style=sysv -soname libc.so.3 -o "$OUT/libc.so.3" "$OUT/libc_stub.o"
$CLANG $CFLAGS -c "$HERE/src/ipod_hook.c" -o "$OUT/ipod_hook.o"
$CLANG $CFLAGS -c "$HERE/src/launch_hook.c" -o "$OUT/launch_hook.o"
$CLANG $CFLAGS $FEED_DEF -fvisibility=default -c "$HERE/src/video_gate.c" -o "$OUT/video_gate.o"
if [ -n "$FEED_DEF" ]; then
  $CLANG $CFLAGS -c "$HERE/src/ve_feed.c" -o "$OUT/ve_feed.o"
  $CLANG $CFLAGS -fvisibility=default -c "$HERE/src/runtime_hook.c" -o "$OUT/runtime_hook_feed.o"
  $CLANG $CFLAGS -c "$HERE/../video/src/dcc_nv12.c" -o "$OUT/dcc_nv12.o"
  $CLANG $CFLAGS -c "$HERE/../video/src/dcc_arm32_hook.c" -o "$OUT/dcc_arm32_hook_feed.o"
  FEED_LINK="$OUT/ve_feed.o $OUT/dcc_nv12.o $OUT/runtime_hook_feed.o $OUT/dcc_arm32_hook_feed.o $FEED_OBJ"
fi
$CLANG $CFLAGS -c "$HERE/src/factory_capture.c" -o "$OUT/factory_capture.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_ts.c" -o "$OUT/dcc_ts.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_tsf.c" -o "$OUT/dcc_tsf.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_carrier.c" -o "$OUT/dcc_carrier.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_sps.c" -o "$OUT/dcc_sps.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_video_slot.c" -o "$OUT/dcc_video_slot.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_video_gop.c" -o "$OUT/dcc_video_gop.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_arm32_hook.c" -o "$OUT/dcc_arm32_hook.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_avc.c" -o "$OUT/dcc_avc.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_screen.c" -o "$OUT/dcc_screen.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_screen_session.c" -o "$OUT/dcc_screen_session.o"
$CLANG $CFLAGS -c "$HERE/../video/src/dcc_video_lifecycle.c" -o "$OUT/dcc_video_lifecycle.o"
$CLANG $CFLAGS -fvisibility=default -c "$HERE/src/runtime_hook.c" -o "$OUT/runtime_hook.o"
$CLANG $CFLAGS -fvisibility=default -c "$HERE/src/got_hook.c" -o "$OUT/got_hook.o"
$CLANG $CFLAGS -fvisibility=default -c "$HERE/src/airplay_target.c" -o "$OUT/airplay_target.o"
$CLANG $CFLAGS -fvisibility=default -c "$HERE/src/alt111_ingress.c" -o "$OUT/alt111_ingress.o"
$CLANG $CFLAGS -fvisibility=default -c "$HERE/src/airplay_hook.c" -o "$OUT/airplay_hook.o"
$CLANG $CFLAGS -c "$HERE/src/rgi_start.c" -o "$OUT/rgi_start.o"
$CLANG $CFLAGS -c "$HERE/src/info_schema.c" -o "$OUT/info_schema.o"
$CLANG $CFLAGS -c "$HERE/src/altctl.c" -o "$OUT/altctl.o"
$CLANG $CFLAGS -c "$HERE/src/relay.c" -o "$OUT/relay.o"
$CLANG $CFLAGS -c "$HERE/src/aeabi.c" -o "$OUT/aeabi.o"
$CLANG $CFLAGS -c "$HERE/../rgi/src/dcc_rgi.c" -o "$OUT/dcc_rgi.o"
$CLANG $CFLAGS -c "$HERE/../rgi/src/dcc_identify.c" -o "$OUT/dcc_identify.o"
$CLANG $CFLAGS -c "$HERE/../rgi/src/dcc_log.c" -o "$OUT/dcc_log.o"
$CLANG $CFLAGS -c "$HERE/../rgi/src/dcc_route.c" -o "$OUT/dcc_route.o"
$CLANG $CFLAGS -c "$HERE/../rgi/src/dcc_hold.c" -o "$OUT/dcc_hold.o"
$LLD -shared -z defs -z max-page-size=0x1000 --hash-style=sysv --gc-sections \
  -soname libmst2_eu_ipod.so -init dcc_delphi_init -fini dcc_ipod_fini \
  -o "$OUT/libmst2_eu_ipod.so" "$OUT/ipod_hook.o" "$OUT/relay.o" "$OUT/aeabi.o" "$OUT/dcc_rgi.o" \
  "$OUT/dcc_identify.o" "$OUT/dcc_log.o" "$OUT/dcc_route.o" "$OUT/dcc_hold.o" "$OUT/libc.so.3"
$LLD -shared -z defs -z max-page-size=0x1000 --hash-style=sysv --gc-sections \
  -soname libmst2_eu_launch.so -init dcc_launch_init -fini dcc_launch_fini -o "$OUT/libmst2_eu_launch.so" \
  "$OUT/launch_hook.o" "$OUT/libc.so.3"
$LLD -shared -z defs -z max-page-size=0x1000 --hash-style=sysv --gc-sections \
  -soname libmst2_eu_video_gate.so -init dcc_video_gate_init -fini dcc_video_gate_fini \
  -o "$OUT/libmst2_eu_video_gate.so" "$OUT/video_gate.o" "$OUT/factory_capture.o" "$OUT/dcc_ts.o" "$OUT/dcc_tsf.o" "$OUT/dcc_carrier.o" "$OUT/dcc_sps.o" \
  "$OUT/dcc_video_slot.o" "$OUT/dcc_video_gop.o" "$OUT/aeabi.o" $FEED_LINK "$OUT/libc.so.3"
$LLD -shared -z defs -z max-page-size=0x1000 --hash-style=sysv --gc-sections \
  -soname libmst2_eu_airplay_runtime.so \
  -o "$OUT/libmst2_eu_airplay_runtime.so" "$OUT/runtime_hook.o" "$OUT/got_hook.o" \
  "$OUT/airplay_target.o" "$OUT/alt111_ingress.o" "$OUT/dcc_arm32_hook.o" \
  "$OUT/dcc_avc.o" "$OUT/dcc_screen.o" "$OUT/dcc_screen_session.o" \
  "$OUT/dcc_video_lifecycle.o" "$OUT/dcc_video_slot.o" "$OUT/dcc_video_gop.o" "$OUT/aeabi.o" "$OUT/libc.so.3"
$LLD -shared -z defs -z max-page-size=0x1000 --hash-style=sysv --gc-sections \
  -soname libmst2_eu_airplay.so -init dcc_airplay_hook_init -fini dcc_airplay_fini \
  -o "$OUT/libmst2_eu_airplay.so" "$OUT/airplay_hook.o" "$OUT/rgi_start.o" "$OUT/info_schema.o" "$OUT/altctl.o" "$OUT/runtime_hook.o" "$OUT/got_hook.o" \
  "$OUT/airplay_target.o" "$OUT/alt111_ingress.o" "$OUT/dcc_arm32_hook.o" \
  "$OUT/dcc_avc.o" "$OUT/dcc_screen.o" "$OUT/dcc_screen_session.o" \
  "$OUT/dcc_video_lifecycle.o" "$OUT/dcc_video_slot.o" "$OUT/dcc_video_gop.o" "$OUT/aeabi.o" "$OUT/libc.so.3"
# The decoder program (built by feed/build_decoder.sh next to the decoder object) goes along when it is there.
if [ -n "$FEED_DEF" ] && [ -f "$(dirname "$FEED_OBJ")/mst2-eu-decoder" ]; then cp "$(dirname "$FEED_OBJ")/mst2-eu-decoder" "$OUT/mst2-eu-decoder"; echo "$OUT/mst2-eu-decoder"; fi
echo "$OUT/libmst2_eu_ipod.so"
echo "$OUT/libmst2_eu_launch.so"
echo "$OUT/libmst2_eu_video_gate.so"
echo "$OUT/libmst2_eu_airplay_runtime.so"
echo "$OUT/libmst2_eu_airplay.so"
