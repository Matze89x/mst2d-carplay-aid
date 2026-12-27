#pragma once
typedef double double_t; typedef float float_t;
#define M_E 2.7182818284590452354
#define M_LN2 0.69314718055994530942
#define M_LN10 2.30258509299404568402
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_SQRT1_2 0.70710678118654752440
#define M_SQRT2 1.41421356237309504880
#define NAN __builtin_nanf("")
#define INFINITY __builtin_inff()
#define HUGE_VAL __builtin_huge_val()
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
#define signbit(x) __builtin_signbit(x)
double acos(double),asin(double),atan(double),atan2(double,double),ceil(double),cos(double),cosh(double),exp(double),exp2(double),fabs(double),floor(double),fmod(double,double),frexp(double,int*),hypot(double,double),ldexp(double,int),log(double),log2(double),log10(double),modf(double,double*),pow(double,double),rint(double),round(double),scalbn(double,int),sin(double),sinh(double),sqrt(double),tan(double),tanh(double),trunc(double),cbrt(double),erf(double),copysign(double,double),fmin(double,double),fmax(double,double);
float atanf(float),atan2f(float,float),cbrtf(float),ceilf(float),copysignf(float,float),cosf(float),expf(float),exp2f(float),fabsf(float),floorf(float),fmodf(float,float),hypotf(float,float),ldexpf(float,int),logf(float),log2f(float),log10f(float),powf(float,float),rintf(float),roundf(float),scalbnf(float,int),sinf(float),sqrtf(float),tanf(float),truncf(float),fminf(float,float),fmaxf(float,float);
long lrint(double),lrintf(float),lround(double),lroundf(float); long long llrint(double),llrintf(float),llround(double);
