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
  -I"$HERE/include" -o "$OUT.ap" "$HERE/test/ap_host.c"
"$OUT.ap"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -o "$OUT.fcap" "$HERE/test/fcap_host.c" "$HERE/src/factory_capture.c"
"$OUT.fcap"
# the capture runs inside the factory process on every write: random data against a buffer that ends at an inaccessible page (hosted libc)
${CLANG:-clang} -std=gnu99 -O2 -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.fuzz" "$HERE/test/fcap_fuzz.c" "$HERE/src/factory_capture.c"
"$OUT.fuzz"
# the video part inside the NavigationServer (src/video_gate.c compiled in): worker, profile W/U, settings file, stops, overflow, kill switch, no clock
GATE_SRC="$HERE/src/factory_capture.c $HERE/../video/src/dcc_tsf.c $HERE/../video/src/dcc_ts.c $HERE/../video/src/dcc_video_slot.c"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate" "$HERE/test/gate_host.c" $GATE_SRC
"$OUT.gate"
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -DNO_CLOCK \
  -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.gate_noclock" "$HERE/test/gate_host.c" $GATE_SRC
"$OUT.gate_noclock"
# the check of the CarPlay target and the reason it records (beta.16): hosted libc, fake dlsym over a buffer
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -I"$HERE/../rgi/include" -I"$HERE/../video/include" -o "$OUT.airplay" "$HERE/test/airplay_target_host.c"
"$OUT.airplay"
# the two hook layers of beta.17 (GOT slot and W^X code patch) against a fake memory; with LIBAIRPLAY_SO set also against the real library file
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -I"$HERE/../video/include" -o "$OUT.hook" "$HERE/test/hook_host.c"
"$OUT.hook" ${LIBAIRPLAY_SO:+"$LIBAIRPLAY_SO"}
# the controller of the second display (showUI / forceKeyFrame, beta.17): the decisions with a fake clock
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.altctl" "$HERE/test/altctl_host.c"
"$OUT.altctl"
