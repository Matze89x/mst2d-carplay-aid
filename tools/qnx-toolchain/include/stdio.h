#pragma once
#include <sys/types.h>
#include <stdarg.h>
typedef struct __qnx_file FILE;
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define BUFSIZ 1024
/* the decoder never prints; the data symbols of the C library are not imported on purpose */
#define stdout ((FILE *)0)
#define stderr ((FILE *)0)
int fprintf(FILE *, const char *, ...); int printf(const char *, ...); int snprintf(char *, size_t, const char *, ...); int vsnprintf(char *, size_t, const char *, va_list); int sprintf(char *, const char *, ...); int sscanf(const char *, const char *, ...); int vfprintf(FILE *, const char *, va_list);
int fputs(const char *, FILE *); FILE *fopen(const char *, const char *); FILE *fdopen(int, const char *); int fclose(FILE *); size_t fread(void *, size_t, size_t, FILE *); size_t fwrite(const void *, size_t, size_t, FILE *); int fseek(FILE *, long, int); long ftell(FILE *); int fflush(FILE *); int rename(const char *, const char *); int remove(const char *);
#define _IONBF 0x400
int setvbuf(FILE *, char *, int, size_t);
