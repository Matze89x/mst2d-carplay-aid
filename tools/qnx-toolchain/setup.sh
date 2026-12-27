#!/bin/bash
# Builds a small stand-in for the QNX 6.5 cross compiler (arm-unknown-nto-qnx6.5.0eabi-gcc) from clang and public sources.
# No file of the QNX SDK and no file of the radio is used or needed. Tested on Debian 13 with clang/lld 19 only.
#
# Usage:  bash tools/qnx-toolchain/setup.sh <empty or new folder>
# Needs:  clang lld binutils-arm-none-eabi make curl xz-utils patch
set -eu
HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "${1:?folder for the toolchain missing}"; Q=$(cd "$1" && pwd); P=arm-unknown-nto-qnx6.5.0eabi-
for t in clang ld.lld arm-none-eabi-ld make curl xz patch; do command -v $t >/dev/null || { echo "missing: $t"; exit 1; }; done
mkdir -p "$Q/bin" "$Q/lib" "$Q/obj/rt" "$Q/obj/m" "$Q/src"; rm -rf "$Q/include"; cp -r "$HERE/include" "$Q/include"; rm -f "$Q"/obj/*/*.o "$Q"/lib/*.a

get() { # <address> <sha256> <file>
  [ -f "$3" ] || curl -fsSL -o "$3" "$1"
  echo "$2  $3" | sha256sum -c - >/dev/null || { echo "wrong checksum: $3"; exit 1; }
}
get https://github.com/llvm/llvm-project/releases/download/llvmorg-19.1.7/compiler-rt-19.1.7.src.tar.xz c12b6e764202c615c1a3af9a13d477846878757ae0e29e5f8979215a6958fffc "$Q/src/compiler-rt.tar.xz"
get https://musl.libc.org/releases/musl-1.2.5.tar.gz a9a118bbe84d8764da0ea0d28b3ab3fae8477fc7e4085d90102b8596fc7c75e4 "$Q/src/musl.tar.gz"
[ -d "$Q/src/compiler-rt-19.1.7.src" ] || tar -xJf "$Q/src/compiler-rt.tar.xz" -C "$Q/src"
[ -d "$Q/src/musl-1.2.5" ] || tar -xzf "$Q/src/musl.tar.gz" -C "$Q/src"

FL="--target=armv7a-none-eabi -fvisibility=hidden -DVISIBILITY_HIDDEN -marm -mfloat-abi=soft -mno-unaligned-access -Os -fPIC -ffreestanding -fno-stack-protector -ffunction-sections"
clang $FL -c "$HERE/crt.s" -o "$Q/lib/crt.o"
# an empty library with the names of the C library of the radio, only for linking
{ echo .text; echo .arm; while read -r n; do printf '.globl %s\n.type %s,%%function\n%s: bx lr\n' "$n" "$n" "$n"; done < "$HERE/libc_names.txt"; } > "$Q/obj/names.s"
clang --target=armv7a-none-eabi -c "$Q/obj/names.s" -o "$Q/obj/names.o"
ld.lld -shared --hash-style=sysv -soname libc.so.3 -o "$Q/lib/libc.so.3" "$Q/obj/names.o"

# compiler runtime (LLVM, Apache-2.0 with LLVM exception)
B=$Q/src/compiler-rt-19.1.7.src/lib/builtins; export B FL Q
( cd "$B"; ls *.c | grep -vE '^(atomic|gcc_personality|clear_cache|emutls|enable_execute|eprintf|trampoline|crt|.*tf|.*xf|.*tc|.*xc|.*bf|.*hf|cpu_model|os_version|apple|truncdfbf2|extendhf|extendbf|trunctf|.*ti[0-9]?|.*tixf|.*vti).*\.c$' ) |
  xargs -P "$(nproc)" -I{} sh -c 'clang $FL -w -I"$B" -c "$B/{}" -o "$Q/obj/rt/{}.o" 2>/dev/null || echo "left out: {}"'
for f in aeabi_idivmod aeabi_ldivmod aeabi_uidivmod aeabi_uldivmod aeabi_memcpy aeabi_memmove aeabi_memset aeabi_memcmp aeabi_dcmp aeabi_fcmp aeabi_cdcmp aeabi_cfcmp; do clang $FL -I"$B" -c "$B/arm/$f.S" -o "$Q/obj/rt/$f.o"; done
for f in aeabi_cdcmpeq_check_nan aeabi_cfcmpeq_check_nan aeabi_div0 aeabi_drsub aeabi_frsub; do clang $FL -w -I"$B" -I"$B/arm" -c "$B/arm/$f.c" -o "$Q/obj/rt/$f.o"; done
arm-none-eabi-ar rcs "$Q/lib/libgcc.a" "$Q"/obj/rt/*.o

# maths functions (musl, MIT)
MU=$Q/src/musl-1.2.5; export MU; mkdir -p "$MU/gen/bits"
sed -f "$MU/tools/mkalltypes.sed" "$MU/arch/arm/bits/alltypes.h.in" "$MU/include/alltypes.h.in" > "$MU/gen/bits/alltypes.h"
{ ( cd "$MU/src/math"; ls *.c ) | grep -vE 'l\.c$'; echo ceil.c; } |
  xargs -P "$(nproc)" -I{} sh -c 'clang $FL -std=c99 -w -nostdinc -isystem "$(clang -print-resource-dir)/include" -I"$MU/arch/arm" -I"$MU/arch/generic" -I"$MU/src/internal" -I"$MU/src/include" -I"$MU/gen" -I"$MU/include" -D_XOPEN_SOURCE=700 -c "$MU/src/math/{}" -o "$Q/obj/m/{}.o" 2>/dev/null || echo "left out: {}"'
arm-none-eabi-ar rcs "$Q/lib/libm.a" "$Q"/obj/m/*.o

for t in ld ar nm objcopy readelf strip ranlib strings; do ln -sf "$(command -v arm-none-eabi-$t)" "$Q/bin/$P$t"; done
cat > "$Q/bin/${P}gcc" <<'W'
#!/bin/bash
Q=$(cd "$(dirname "$0")/.." && pwd); link=1; a=(); m=()
for x in "$@"; do case "$x" in
  -print-libgcc-file-name) echo "$Q/lib/libgcc.a"; exit 0;;
  -c|-E|-S|-M|-MM) link=0; a+=("$x");; -lm) m+=("$Q/lib/libm.a");; -lc|-lsocket) ;; *) a+=("$x");; esac; done
F=(--target=armv7a-none-eabi -marm -mfloat-abi=soft -mno-unaligned-access -nostdlibinc -isystem "$Q/include" -D__QNX__=1 -D__QNXNTO__=1 -fno-stack-protector)
[ $link = 0 ] && exec clang "${F[@]}" "${a[@]}"
exec clang "${F[@]}" -nostdlib -fuse-ld=lld -Wl,--hash-style=sysv,-z,norelro,-z,nognustack,--no-rosegment,--image-base=0x100000,--dynamic-linker=/usr/lib/ldqnx.so.2,-z,max-page-size=0x1000,--gc-sections,-Bdynamic "$Q/lib/crt.o" "${a[@]}" "${m[@]}" "$Q/lib/libgcc.a" "$Q/lib/libc.so.3" "$Q/lib/libgcc.a"
W
chmod +x "$Q/bin/${P}gcc"
echo "toolchain ready: $Q/bin"
