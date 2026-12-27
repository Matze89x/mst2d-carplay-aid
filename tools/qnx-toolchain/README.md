# Stand-in for the QNX 6.5 cross compiler

`setup.sh <folder>` makes `arm-unknown-nto-qnx6.5.0eabi-gcc` and its helpers out of clang, lld and the GNU binutils, enough to build FFmpeg and the
decoder program for the radio. `native/delphi-qnx/build_all.sh` calls it. Tested on Debian 13 with clang and lld 19.

| File | What it is |
|---|---|
| `include/` | short C headers written for this purpose: only what the decoder uses, with the constants and layouts of the radio's C library |
| `crt.s` | program start, in the order the radio's own programs use |
| `libc_names.txt` | names of the functions the build asks for. An empty library with these names is made for linking; the real one is in the radio |

Downloaded, checked by SHA-256 and built, not stored here: compiler-rt 19.1.7 (LLVM, Apache-2.0 with LLVM exception) and the maths functions of
musl 1.2.5 (MIT). Parts of both end up in the decoder. No file of the QNX SDK and no file of the radio is used.
