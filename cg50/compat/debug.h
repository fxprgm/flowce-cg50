/* CE toolchain debug.h stand-in: dbg_printf goes nowhere on the CG50 (for now). */
#ifndef CG50_COMPAT_DEBUG_H
#define CG50_COMPAT_DEBUG_H
#define dbg_printf(...) ((void)0)
#endif
