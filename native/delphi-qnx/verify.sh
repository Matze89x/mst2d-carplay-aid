#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT=${OUT:-"$HERE/build"}
IPOD="$OUT/libmst2_eu_ipod.so"
LAUNCH="$OUT/libmst2_eu_launch.so"
VIDEO="$OUT/libmst2_eu_video_gate.so"
AIRPLAY_RUNTIME="$OUT/libmst2_eu_airplay_runtime.so"
AIRPLAY="$OUT/libmst2_eu_airplay.so"
imports(){ readelf --dyn-syms --wide "$1" | awk '$7=="UND" && $8!=""{print $8}' | sort -u; }

for file in "$IPOD" "$LAUNCH" "$VIDEO" "$AIRPLAY_RUNTIME" "$AIRPLAY"; do
  echo "verifying $file"
  readelf -h "$file" | grep -E 'Class:|Data:|Type:|Machine:'
  readelf -d "$file" | grep -E 'NEEDED|INIT'
  echo "imports: $(imports "$file" 2>/dev/null || true)"
  test -s "$file"
  readelf -h "$file" | grep -q 'Class:.*ELF32'
  readelf -h "$file" | grep -q 'Data:.*little endian'
  readelf -h "$file" | grep -q 'Type:.*DYN'
  readelf -h "$file" | grep -q 'Machine:.*ARM'
  test "$(readelf -d "$file" | awk '/NEEDED/{gsub(/[][]/,"",$5);print $5}')" = libc.so.3
done
# beta.44: the decoder program is built in a step of its own (feed/build_decoder.sh). A program left over from an older build would refuse the shared
# block of the video part and never start. Both carry the version of the block as words; they have to be the same.
if [ -f "$OUT/mst2-eu-decoder" ]; then
  tag_of(){ grep -a -o 'mst2-eu-decshare-version-[0-9]*u' "$1" | sort -u | tr '\n' ' '; }
  TAG_GATE=$(tag_of "$VIDEO"); TAG_PROGRAM=$(tag_of "$OUT/mst2-eu-decoder")
  echo "shared block: video part '$TAG_GATE', decoder program '$TAG_PROGRAM'"
  if [ -z "$TAG_GATE" ] || [ "$TAG_GATE" != "$TAG_PROGRAM" ]; then echo "the decoder program does not fit the video part: build it again (feed/build_decoder.sh)"; exit 1; fi
fi
readelf --dyn-syms --wide "$LAUNCH" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +spawn$'
readelf --dyn-syms --wide "$LAUNCH" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +spawnp$'
readelf -d "$IPOD" | grep -q '(INIT)'
readelf -d "$IPOD" | grep -q '(FINI)'
readelf -d "$LAUNCH" | grep -q '(INIT)'
readelf -d "$LAUNCH" | grep -q '(FINI)'
readelf -d "$VIDEO" | grep -q '(FINI)'
readelf -d "$AIRPLAY" | grep -q '(FINI)'
readelf -d "$VIDEO" | grep -q '(INIT)'
readelf --syms --wide "$IPOD" | grep -Eq '[0-9]+ +dcc_delphi_init$'

unexpected=$(imports "$IPOD" | grep -Ev '^(close|delay|dlopen|dlsym|fcntl|fstat|fsync|lseek|memcmp|memcpy|memset|open|pthread_create|pthread_detach|read|rename|strlen|write)$' || true)
test -z "$unexpected"
unexpected=$(imports "$LAUNCH" | grep -Ev '^(close|delay|dlopen|dlsym|fstat|fsync|lseek|open|read|strlen|write)$' || true)
test -z "$unexpected"
unexpected=$(imports "$VIDEO" | grep -Ev '^(close|delay|dlopen|dlsym|fstat|fsync|lseek|memcpy|memset|mmap|open|pthread_create|pthread_detach|read|strlen|write|writev)$' || true)
if test -n "$unexpected" && readelf --syms --wide "$VIDEO" | grep -Eq '[0-9]+ +dcc_vefeed_install$'; then
  # beta.51: a build that leaves the maths functions to the radio is only right with the real QNX compiler and its own libraries. The public recipe
  # (build_all.sh) puts them into the decoder, so nothing of that kind is imported. A build that mixes the two (own compiler parts, maths left
  # open) passed this check and then crashed the navigation program in a car. It is refused now unless DCC_RADIO_LIBM=1 says it is meant.
  maths=$(imports "$VIDEO" | grep -E '^(_LDclass|_Sin|acos|asin|atan|atan2|ceil|cos|cosh|exp|exp2|fabs|floor|fmod|frexp|hypot|llrint|log|pow|round|scalbn|sin|sinh|sqrt|tan|tanh|trunc)$' | tr '\n' ' ' || true)
  if test -n "$maths" && test "${DCC_RADIO_LIBM:-0}" != 1; then
    echo "REFUSED: the video library leaves maths functions open ($maths)."
    echo "Build with native/delphi-qnx/build_all.sh unchanged (it puts them into the decoder). Do not mix in parts of another compiler."
    echo "Packages built in another way are not supported: see README, section Support."
    exit 1
  fi
  # with the factory-encoder feed the decoder (FFmpeg, decoder only) brings its C library and math calls: they are all looked up in the radio's own
  # libc.so.3 and libm.so.2 (both loaded in the NavigationServer); no data symbol is imported
  unexpected=$(imports "$VIDEO" | grep -Ev '^(_LDclass|_Sin|__get_errno_ptr|__sigjmp_prolog|_setjmp|abort|acos|asin|atan|atan2|bsearch|ceil|clock|clock_gettime|close|cos|cosh|delay|dlopen|dlsym|exp|exp2|fabs|fclose|fcntl|fdopen|floor|fmod|fprintf|fputs|fread|free|frexp|fstat|fsync|ftruncate|getenv|gettimeofday|gmtime_r|hypot|isatty|llrint|localtime_r|log|lseek|malloc|memchr|memcmp|memcpy|memmove|memset|mkstemp|mktime|mmap|mprotect|msync|munmap|nanosleep|open|open64|pow|pthread_create|pthread_detach|pthread_equal|pthread_self|read|realloc|round|scalbn|setvbuf|sigaction|sigemptyset|siglongjmp|sin|sinh|snprintf|sqrt|spawnle|getprio|setprio|sscanf|strchr|strcmp|strcpy|strcspn|strerror_r|strftime|strlen|strncmp|strrchr|strspn|strstr|strtod|strtol|strtoll|strtoul|strtoull|sysconf|tan|tanh|trunc|vsnprintf|write|writev)$' || true)
  test -z "$(readelf --dyn-syms --wide "$VIDEO" | awk '$4=="OBJECT" && $7=="UND"{print $8}')"
fi
test -z "$unexpected"
unexpected=$(imports "$AIRPLAY_RUNTIME" | grep -Ev '^(__get_errno_ptr|close|dlopen|dlsym|ftruncate|memcpy|memset|mmap|mprotect|msync|munmap|open|write)$' || true)
test -z "$unexpected"
readelf --dyn-syms --wide "$AIRPLAY_RUNTIME" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +dcc_airplay_hook_resolve$'
readelf --dyn-syms --wide "$AIRPLAY_RUNTIME" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +dcc_runtime_hook_install$'
readelf --dyn-syms --wide "$AIRPLAY_RUNTIME" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +dcc_runtime_hook_install_ex$'
readelf --dyn-syms --wide "$AIRPLAY_RUNTIME" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +dcc_got_hook_install$'
readelf --dyn-syms --wide "$AIRPLAY_RUNTIME" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +dcc_alt111_ingress_begin$'
readelf --dyn-syms --wide "$AIRPLAY_RUNTIME" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +dcc_alt111_ingress_feed$'
unexpected=$(imports "$AIRPLAY" | grep -Ev '^(__get_errno_ptr|accept|close|delay|dlopen|dlsym|fstat|fsync|ftruncate|lseek|memcpy|memset|mmap|mprotect|msync|munmap|open|pthread_create|pthread_detach|pthread_join|read|rename|shutdown|strlen|write)$' || true)
test -z "$unexpected"
readelf -d "$AIRPLAY" | grep -q '(INIT)'
readelf --dyn-syms --wide "$AIRPLAY" | grep -Eq 'GLOBAL +DEFAULT +[0-9]+ +AES_CBCFrame_Init$'
readelf --syms --wide "$AIRPLAY" | grep -Eq '[0-9]+ +dcc_airplay_hook_init$'
readelf --syms --wide "$AIRPLAY" | grep -Eq '[0-9]+ +dcc_rgi_start_init$'
# 0.5.0: the program of the SD package (tool/build_tool.sh), when it was built: a plain ARM program that needs only the C library of the radio
if [ -f "$OUT/mst2-eu-pkgtool" ]; then
  readelf -h "$OUT/mst2-eu-pkgtool" | grep -q 'Class:.*ELF32'
  readelf -h "$OUT/mst2-eu-pkgtool" | grep -q 'Data:.*little endian'
  readelf -h "$OUT/mst2-eu-pkgtool" | grep -q 'Type:.*EXEC'
  readelf -h "$OUT/mst2-eu-pkgtool" | grep -q 'Machine:.*ARM'
  test "$(readelf -d "$OUT/mst2-eu-pkgtool" | awk '/NEEDED/{gsub(/[][]/,"",$5);print $5}')" = libc.so.3
  grep -a -q 'MST2DELTA1' "$OUT/mst2-eu-pkgtool"
  echo "package program mst2-eu-pkgtool verified"
fi
echo 'EU ARM ELF payload verified'
