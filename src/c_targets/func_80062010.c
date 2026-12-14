#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int D_80090438; /* __osBaseCounter */
extern unsigned long long D_80097160; /* __osCurrentTime */
extern unsigned int osGetCount(void);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/*
 * osGetTime: the 64-bit time since boot in CPU count ticks: __osCurrentTime
 * (D_80097160) plus the count elapsed since __osBaseCounter (D_80090438).
 */
unsigned long long osGetTime(void) {
    unsigned int count;
    unsigned int elapsed;
    unsigned long long current;
    register unsigned int savedMask;
    savedMask = __osDisableInt();
    count = osGetCount();
    elapsed = count - D_80090438;
    current = D_80097160;
    __osRestoreInt(savedMask);
    return current + elapsed;
}
