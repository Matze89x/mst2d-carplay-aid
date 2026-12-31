#!/bin/sh
# Builds mst2-eu-pkgtool, the program of the SD package (tool/pkg_tool.c), with the QNX compiler (the same one as the decoder program).
# Usage: OUT=<folder> sh native/delphi-qnx/tool/build_tool.sh      (P = compiler prefix, default arm-unknown-nto-qnx6.5.0eabi-)
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT=${OUT:-"$HERE/../build"}
P=${P:-arm-unknown-nto-qnx6.5.0eabi-}
mkdir -p "$OUT"
${P}gcc -Os -marm -mfloat-abi=soft -mno-unaligned-access -Wall -Wextra -Werror -o "$OUT/mst2-eu-pkgtool" "$HERE/pkg_tool.c"
${P}strip "$OUT/mst2-eu-pkgtool"
if ${P}readelf -sW "$OUT/mst2-eu-pkgtool" | grep -q ' \$t'; then echo "THUMB code in mst2-eu-pkgtool"; exit 1; fi
# only these functions of the C library, nothing else
unexpected=$(${P}readelf -sW "$OUT/mst2-eu-pkgtool" | awk '$7=="UND" && $8!=""{print $8}' | sed 's/@.*//' | grep -Ev '^(open|read|write|close|fsync|unlink|__libc_start_main|_init_libc|atexit|exit|_exit|errno|__get_errno_ptr|_preinit_array|_init_array|_fini_array|__deregister_frame_info|__register_frame_info|_Jv_RegisterClasses|__cxa_finalize|__cxa_atexit|_btext|_etext|__aeabi_.*|main|environ|_environ|__progname|_auxv|__stack_chk_.*)$' || true)
[ -z "$unexpected" ] || { echo "mst2-eu-pkgtool imports more than expected: $unexpected"; exit 1; }
${P}readelf -d "$OUT/mst2-eu-pkgtool" | grep NEEDED
ls -l "$OUT/mst2-eu-pkgtool"
