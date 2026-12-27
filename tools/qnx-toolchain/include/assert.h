#pragma once
#include <errno.h>
void abort(void) __attribute__((noreturn));
#undef assert
#define assert(x) ((x) ? (void)0 : abort())
