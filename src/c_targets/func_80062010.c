#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int D_80090438;
extern unsigned long long D_80097160;
extern unsigned int osGetCount(void);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
unsigned long long osGetTime(void) {
    unsigned int temporary;
    unsigned int elapsed;
    unsigned long long current;
    register unsigned int saved;
    saved = __osDisableInt();
    temporary = osGetCount();
    elapsed = temporary - D_80090438;
    current = D_80097160;
    __osRestoreInt(saved);
    return current + elapsed;
}
