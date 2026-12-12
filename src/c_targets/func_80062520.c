#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int __OSGlobalIntMask;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
void __osResetGlobalIntMask(unsigned int mask) {
    unsigned int saved = __osDisableInt();
    __OSGlobalIntMask &= ~mask | 0x401;
    __osRestoreInt(saved);
}
