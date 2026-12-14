#include "offroad_names.h"
extern unsigned int __OSGlobalIntMask;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/* __osSetGlobalIntMask: sets mask bits in __OSGlobalIntMask. */
void __osSetGlobalIntMask(unsigned int mask) {
    unsigned int savedMask = __osDisableInt();
    __OSGlobalIntMask |= mask;
    __osRestoreInt(savedMask);
}
