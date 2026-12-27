#pragma once
static inline int isdigit(int c) { return (unsigned)c - '0' < 10u; }
static inline int isspace(int c) { return c == ' ' || (unsigned)c - 9 < 5u; }
static inline int isalpha(int c) { return ((unsigned)c | 32) - 'a' < 26u; }
static inline int isalnum(int c) { return isalpha(c) || isdigit(c); }
static inline int isupper(int c) { return (unsigned)c - 'A' < 26u; }
static inline int islower(int c) { return (unsigned)c - 'a' < 26u; }
static inline int tolower(int c) { return isupper(c) ? c + 32 : c; }
static inline int toupper(int c) { return islower(c) ? c - 32 : c; }
