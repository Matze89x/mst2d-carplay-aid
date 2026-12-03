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
${CLANG:-clang} -std=gnu99 -O1 -ffreestanding -nostdlib -static -fno-stack-protector -fno-builtin -Wall -Wextra -Werror \
  -I"$HERE/include" -o "$OUT.fcap" "$HERE/test/fcap_host.c" "$HERE/src/factory_capture.c"
"$OUT.fcap"
# the capture runs inside the factory process on every write: random data against a buffer that ends at an inaccessible page (hosted libc)
${CLANG:-clang} -std=gnu99 -O2 -Wall -Wextra -Werror -I"$HERE/include" -o "$OUT.fuzz" "$HERE/test/fcap_fuzz.c" "$HERE/src/factory_capture.c"
"$OUT.fuzz"
