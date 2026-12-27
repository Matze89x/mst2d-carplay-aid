#pragma once
/* registers at 0, "mask saved" at 0x100, mask at 0x104: __sigjmp_prolog/_setjmp/siglongjmp of the radio's libc.so.3 */
typedef struct { long b[80]; } sigjmp_buf[1] __attribute__((aligned(8)));
int __sigjmp_prolog(void *, int); int _setjmp(void *) __attribute__((returns_twice)); void siglongjmp(void *, int) __attribute__((noreturn));
#define sigsetjmp(e, s) (__sigjmp_prolog((e), (s)), _setjmp((e)))
