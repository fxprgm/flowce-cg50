/* Force-included in every file of the CG50 build (-include prelude.h). */
#ifndef CG50_COMPAT_PRELUDE_H
#define CG50_COMPAT_PRELUDE_H
#include <stdlib.h>
/* fxlibc's abs/labs/llabs are statement-expression macros: giac's abs(gen, context) and
   ustl's abs overloads cannot coexist with them; the functions are still there. */
#undef abs
#undef labs
#undef llabs
#ifdef __cplusplus
#include <ctype.h>
/* the same for the ctype macros: KhiCAS declares its own isalpha(char) */
#undef isalpha
#undef isdigit
#undef isalnum
#undef isspace
#undef isupper
#undef islower
#undef isxdigit
#undef ispunct
#undef isprint
#undef iscntrl
#undef isgraph
#undef toupper
#undef tolower
#include <math.h>
/* libc++ (the CE toolchain) has the C++ overloads of abs in the global namespace: FlowCE uses abs(double) */
inline long abs(long x) { return x < 0 ? -x : x; }
inline long long abs(long long x) { return x < 0 ? -x : x; }
inline double abs(double x) { return fabs(x); }
inline float abs(float x) { return fabsf(x); }
namespace ustl { using ::abs; using ::rand; using ::srand; using ::malloc; using ::free; using ::atoi; using ::atof; using ::strtod; using ::strtol; using ::exit; using ::qsort; }
#else
#include <stdbool.h> /* the CE toolchain's C has bool without it */
#endif
#endif
