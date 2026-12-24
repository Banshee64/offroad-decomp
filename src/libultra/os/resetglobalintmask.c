/* libultra: __osResetGlobalIntMask. One retail object (resetglobalintmask.o in the SDK archive). */
/* module: 0x80062520 0x80062570 */
#include "offroad_names.h"

extern unsigned int __OSGlobalIntMask;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/* __osResetGlobalIntMask: clears mask bits from __OSGlobalIntMask (keeping 0x401). */
void __osResetGlobalIntMask(unsigned int mask) {
    unsigned int savedMask = __osDisableInt();
    __OSGlobalIntMask &= ~mask | 0x401;
    __osRestoreInt(savedMask);
}
