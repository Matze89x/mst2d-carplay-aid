#pragma once
#include <sys/types.h>
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_APPEND 8
#define O_CREAT 0x100
#define O_TRUNC 0x200
#define O_EXCL 0x400
#define F_SETFD 2
#define FD_CLOEXEC 1
int open(const char *, int, ...); int fcntl(int, int, ...);
