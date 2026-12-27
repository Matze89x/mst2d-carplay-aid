#pragma once
/* layout read from sigaction/sigemptyset/siglongjmp in the radio's own libc.so.3 */
#define SIGILL 4
#define SIGFPE 8
#define SIGBUS 10
#define SIGSEGV 11
typedef struct { long bits[2]; } sigset_t;
struct sigaction { void (*sa_handler)(int); int sa_flags; sigset_t sa_mask; long spare[4]; };
int sigaction(int, const struct sigaction *, struct sigaction *); int sigemptyset(sigset_t *);
