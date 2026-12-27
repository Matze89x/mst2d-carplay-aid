#pragma once
#include <sys/types.h>
struct stat { uint64_t st_ino; int64_t st_size; uint32_t rest[32]; };
int fstat(int, struct stat *); int stat(const char *, struct stat *); int mkdir(const char *, mode_t);
