/* libultra: osGetTime. One retail object (gettime.o in the SDK archive). */
/* module: 0x80062010 0x800620A0 */
#include "offroad_names.h"

extern unsigned int __osBaseCounter;
extern unsigned long long __osCurrentTime;
extern unsigned int osGetCount(void);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/*
 * osGetTime: the 64-bit time since boot in CPU count ticks: __osCurrentTime
 * (__osCurrentTime) plus the count elapsed since __osBaseCounter (__osBaseCounter).
 */
unsigned long long osGetTime(void) {
    unsigned int count;
    unsigned int elapsed;
    unsigned long long current;
    register unsigned int savedMask;
    savedMask = __osDisableInt();
    count = osGetCount();
    elapsed = count - __osBaseCounter;
    current = __osCurrentTime;
    __osRestoreInt(savedMask);
    return current + elapsed;
}
