#include "offroad_names.h"
extern unsigned int __OSGlobalIntMask;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
void __osSetGlobalIntMask(unsigned int mask) {
    unsigned int saved = __osDisableInt();
    __OSGlobalIntMask |= mask;
    __osRestoreInt(saved);
}
