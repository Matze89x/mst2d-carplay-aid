#pragma once
#include <stddef.h>
#include <stdint.h>
#define RAND_MAX 32767
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
void *malloc(size_t); void *calloc(size_t, size_t); void *realloc(void *, size_t); void free(void *); int posix_memalign(void **, size_t, size_t); void abort(void) __attribute__((noreturn)); void exit(int) __attribute__((noreturn));
char *getenv(const char *); int atoi(const char *); double atof(const char *); double strtod(const char *, char **); long strtol(const char *, char **, int); long long strtoll(const char *, char **, int); unsigned long strtoul(const char *, char **, int); unsigned long long strtoull(const char *, char **, int);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *)); void *bsearch(const void *, const void *, size_t, size_t, int (*)(const void *, const void *)); int abs(int); long labs(long); long long llabs(long long); int rand(void); void srand(unsigned); int mkstemp(char *);
