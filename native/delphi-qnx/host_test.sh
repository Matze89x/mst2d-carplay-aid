#!/bin/sh
# Logic test of the rejection guard on the host (no radio, no QNX). Needs clang with an host target.
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT=${OUT:-/tmp/reject_guard_host}
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../rgi/include" -o "$OUT" "$HERE/test/reject_guard_host.c" "$HERE/../rgi/src/dcc_identify.c" "$HERE/../rgi/src/dcc_rgi.c" "$HERE/../rgi/src/dcc_log.c" "$HERE/../rgi/src/dcc_route.c"
"$OUT"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../rgi/include" -o "$OUT.start" "$HERE/test/rgi_start_host.c"
"$OUT.start"
# the route guidance relay (src/relay.c compiled in): state file, markers, counters, sessions, time limits, clock wrap, fake file system and clock
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../rgi/include" -o "$OUT.relay" "$HERE/test/relay_host.c" "$HERE/../rgi/src/dcc_hold.c" "$HERE/../rgi/src/dcc_route.c" "$HERE/../rgi/src/dcc_log.c" "$HERE/../rgi/src/dcc_rgi.c"
"$OUT.relay"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../rgi/include" -o "$OUT.schema" "$HERE/test/info_schema_host.c"
"$OUT.schema"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../rgi/include" -o "$OUT.guard" "$HERE/test/guard_host.c"
"$OUT.guard"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../rgi/include" -o "$OUT.boot" "$HERE/test/boot_host.c"
"$OUT.boot"
# the attempt journal, the persistent log and the connection logic of the CarPlay hooks (beta.18): levels, strikes, promotion, rotation
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -DDCC_AP_START_LEVEL="'0'" -I"$HERE/include" -o "$OUT.ap" "$HERE/test/ap_host.c"
"$OUT.ap"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -o "$OUT.fcap" "$HERE/test/fcap_host.c" "$HERE/src/factory_capture.c"
"$OUT.fcap"
# the capture runs inside the factory process on every write: random data against a buffer that ends at an inaccessible page (hosted libc)
${CLANG:-clang} -std=gnu99 -O2 -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.fuzz" "$HERE/test/fcap_fuzz.c" "$HERE/src/factory_capture.c"
"$OUT.fuzz"
# the video part inside the NavigationServer (src/video_gate.c compiled in): worker, profile W/U, settings file, stops, overflow, kill switch, no clock
GATE_SRC="$HERE/src/factory_capture.c $HERE/../video/src/dcc_tsf.c $HERE/../video/src/dcc_ts.c $HERE/../video/src/dcc_video_slot.c $HERE/../video/src/dcc_video_gop.c $HERE/../video/src/dcc_carrier.c $HERE/../video/src/dcc_sps.c"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate" "$HERE/test/gate_host.c" $GATE_SRC
"$OUT.gate"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -DNO_CLOCK \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_noclock" "$HERE/test/gate_host.c" $GATE_SRC
"$OUT.gate_noclock"
# the carrier inside the video part (default stream path): the factory stream with the phone picture carried in it, switch file, failing device, kill switch
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_carrier" "$HERE/test/gate_carrier_host.c" $GATE_SRC
"$OUT.gate_carrier"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -DTESTPIC -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_testpic" "$HERE/test/gate_carrier_host.c" $GATE_SRC
"$OUT.gate_testpic"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -DNO_CLOCK \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_carrier_noclock" "$HERE/test/gate_carrier_host.c" $GATE_SRC
"$OUT.gate_carrier_noclock"
# AID2 build: the same with the way through the factory encoder (stand-in decoder): when the phone's pictures are decoded and when the part rests
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -Wno-unused-function -DDCC_FEED \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_feed" "$HERE/test/gate_carrier_host.c" $GATE_SRC
"$OUT.gate_feed"
# beta.44, the measurement over time with the real rule of the debug switch: with the marker file the lines are written, without it nothing is read or written
for mark in MEASURE_MARK MEASURE_OFF; do
  ${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -Wno-unused-function -DDCC_FEED \
    -DDCC_DEBUG_TEST -D$mark -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_feed_measure" "$HERE/test/gate_carrier_host.c" $GATE_SRC
  "$OUT.gate_feed_measure"
done
# the check of the CarPlay target and the reason it records (beta.16): hosted libc, fake dlsym over a buffer
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -I"$HERE/../rgi/include" -I"$HERE/../video/include" -o "$OUT.airplay" "$HERE/test/airplay_target_host.c"
"$OUT.airplay"
# the two hook layers of beta.17 (GOT slot and W^X code patch) against a fake memory; with LIBAIRPLAY_SO set also against the real library file
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.hook" "$HERE/test/hook_host.c"
"$OUT.hook" ${LIBAIRPLAY_SO:+"$LIBAIRPLAY_SO"}
# the fifth hook (beta.25, SetNightMode in the slot of the CarPlay program): the check, the GOT hook with the program's image as base, the value logic;
# with CARPLAY_BIN and LIBAIRPLAY_SO set also against the real files
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -I"$HERE/../rgi/include" -I"$HERE/../video/include" -o "$OUT.airplay_night" "$HERE/test/airplay_night_host.c"
"$OUT.airplay_night" ${CARPLAY_BIN:+${LIBAIRPLAY_SO:+"$CARPLAY_BIN" "$LIBAIRPLAY_SO"}}
# the controller of the second display (showUI / forceKeyFrame, beta.17): the decisions with a fake clock
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.altctl" "$HERE/test/altctl_host.c"
"$OUT.altctl"
# day/night of the second display (setNightMode): when it is sent, retries, limits, switch
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.night" "$HERE/test/night_host.c"
"$OUT.night"
# the colour test of the menu over the real hook (AID2 build)
if [ "$(uname -m)" = x86_64 ]; then   # the test makes its own system calls, written for x86-64 only
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -nostdlib -static -fno-stack-protector -Wall -Wextra -Werror -Wno-unused-function -I"$HERE/include" -I"$HERE/../rgi/include" -I"$HERE/../video/include" -Wl,--unresolved-symbols=ignore-all -o "$OUT.colour" "$HERE/test/colour_host.c"
"$OUT.colour"
else echo "colour host test: x86-64 only, SKIPPED on $(uname -m)"; fi
# AID2 build: a picture that stands still: when the phone is asked, when the map counts as lost
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.silence" "$HERE/test/silence_host.c"
"$OUT.silence"
# the zoom keys of the steering wheel for the phone's map (changeMapZoomLevel)
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.zoom" "$HERE/test/zoom_host.c"
"$OUT.zoom"
# play and pause for the phone: the changed descriptor of the button device, press and release
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.playkey" "$HERE/test/playkey_host.c"
"$OUT.playkey"
# the rate limiter of the stream receiver: the bucket arithmetic and the budget file
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.ratelimit" "$HERE/test/ratelimit_host.c"
"$OUT.ratelimit"
# the option files and the URL of the second display, the change watch, the offered frame rate
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.mapurl" "$HERE/test/mapurl_host.c"
"$OUT.mapurl"
# the verdict on the stream ID of SETUP: a 64-bit salt (top bit set is fine), 0 or unreadable is unusable, "not asked" is told apart (beta.25)
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.setup_id" "$HERE/test/setup_id_host.c"
"$OUT.setup_id"
# the debug switch (beta.35): nothing is written without the marker file, kept events are written when it is found
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.debug" "$HERE/test/debug_host.c"
"$OUT.debug"
"$OUT.debug" off
"$OUT.debug" late marker      # beta.45: the marker file comes after 100 s while the measurement runs
"$OUT.debug" clock then none      # beta.51 (3 words): a question without a clock must not end the search in a program that has a clock
"$OUT.debug" no clock gives up     # (4 words) a program without a clock gives up after 1440 of its own questions
"$OUT.debug" no clock looks until then     # (5 words) ... and still looks at question 1440
"$OUT.debug" clock and very many without one     # (6 words) 2000 questions without a clock do not end the search, and stop opening files
# the measurement over time (beta.44): three kinds of lines, each every two minutes, 40 s apart, only what was read, a file with a limit
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.measure" "$HERE/test/measure_host.c"
"$OUT.measure"
# the output health file the HMI reads ("sat" = saturated) and the sync request file the HMI writes (beta.25): verdicts, formats, timing
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.health" "$HERE/test/health_host.c"
"$OUT.health"
# the display numbers offered to the phone: the standard (reference values), the earlier numbers by file, every refusal (beta.26)
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.display" "$HERE/test/display_host.c"
"$OUT.display"
# the numbers of the phone's stream from its sequence parameter set: profile, flags, level, size after cropping, reference pictures (beta.26)
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.phone_sps" "$HERE/test/phone_sps_host.c"
"$OUT.phone_sps"
# the decoder's own memory layer (feed/ve_mem.c) and the range change of the factory-encoder feed (beta.32)
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -o "$OUT.vemem" "$HERE/feed/ve_mem.c" "$HERE/test/vemem_host.c"
"$OUT.vemem"
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -DDCC_VEFEED_HOST -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.vefeed_range" "$HERE/src/ve_feed.c" "$HERE/../video/src/dcc_nv12.c" "$HERE/test/vefeed_range_host.c"
"$OUT.vefeed_range"
# both clusters in one package (beta.36): the encoder buffer names the cluster, the window follows, a picture for the other window is never shown
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -DDCC_VEFEED_HOST -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.window" "$HERE/src/ve_feed.c" "$HERE/../video/src/dcc_nv12.c" "$HERE/test/window_host.c"
"$OUT.window"
# the decoder program with a stand-in decoder: units in through the slot, window pictures out through the shared block, and its ways to end
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -pthread -Dmain=program_main "-Ddelay(ms)=usleep((ms) * 1000)" \
  "-DDCC_DECSHARE_PATH=\"$OUT.decshare\"" "-DDCC_DECIN_PATH=\"$OUT.decin\"" -I"$HERE/../video/include" -c -o "$OUT.veprogram.o" "$HERE/feed/ve_program.c"
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -pthread -I"$HERE/../video/include" -o "$OUT.veprogram" \
  "$OUT.veprogram.o" "$HERE/../video/src/dcc_nv12.c" "$HERE/../video/src/dcc_video_slot.c" "$HERE/test/veprogram_host.c"
"$OUT.veprogram" "$OUT.decshare" "$OUT.decin"
rm -f "$OUT.decshare" "$OUT.decin" "$OUT.veprogram.o"
# 0.6.0, the step journal and the ladder of the wireless chain (include/dcc_wl.h): name tables and the fixed word list, the journal line (format, parse,
# buffer bounds), nothing written with debug off, the 32 KiB stop and the 16 KiB rotation, the 24-byte record with damage in every byte, strikes, the
# persistence table of the module commands (fake file system)
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -o "$OUT.wl" "$HERE/test/wl_host.c"
"$OUT.wl"
# 0.6.0, the frames between the telephone program and the radio module (include/dcc_hif.h): builders, parsers, every cut against a buffer that
# ends at an inaccessible page (hosted libc), no device address in any parsed structure, the counter table
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.hif" "$HERE/test/hif_host.c"
"$OUT.hif"
# 0.6.0, the byte ring between two processes (include/dcc_ring.h): wrap point, full and empty, a damaged head with the block between inaccessible
# pages, restart of writer or reader, close, high-water mark, and one writer thread against one reader thread (hosted libc, pthread)
${CLANG:-clang} -std=gnu99 -O1 -Wall -Wextra -Werror -pthread -I"$HERE/include" -o "$OUT.ring" "$HERE/test/ring_host.c"
"$OUT.ring"

# The CMake tests of the video and guidance cores (18 and 8 programs). They were once left out before a push and a wrong test went out (beta.35):
# they run here whenever cmake is there, so one script covers everything.
if command -v cmake >/dev/null 2>&1 && command -v ctest >/dev/null 2>&1; then
  for core in video rgi; do
    cmake -S "$HERE/../$core" -B "$OUT.cmake-$core" >/dev/null
    cmake --build "$OUT.cmake-$core" >/dev/null
    (cd "$OUT.cmake-$core" && { ctest --output-on-failure > "$OUT.ctest.log" 2>&1 || { cat "$OUT.ctest.log"; exit 1; }; } && tail -3 "$OUT.ctest.log")
    rm -rf "$OUT.cmake-$core"
  done
else
  echo "cmake not found: the tests of native/video and native/rgi were SKIPPED"
fi
