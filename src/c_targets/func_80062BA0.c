#include "offroad_names.h"
extern unsigned int __osTimerCounter;
extern unsigned int osGetCount(void);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osSetCompare(unsigned int count);
/* __osSetTimerIntr: sets the CPU compare register to fire `time` ticks from now. */
void __osSetTimerIntr(unsigned long long time) {
    unsigned long long newTime;
    unsigned int savedMask;
    savedMask = __osDisableInt();
    __osTimerCounter = osGetCount();
    newTime = __osTimerCounter + time;
    __osSetCompare(newTime);
    __osRestoreInt(savedMask);
}
