#pragma once
#include <sys/types.h>
int close(int); ssize_t read(int, void *, size_t); ssize_t write(int, const void *, size_t); off_t lseek(int, off_t, int); pid_t getpid(void); unsigned alarm(unsigned); unsigned delay(unsigned); int usleep(useconds_t); int isatty(int); void _exit(int) __attribute__((noreturn)); int unlink(const char *); int access(const char *, int); int ftruncate(int, off_t);
