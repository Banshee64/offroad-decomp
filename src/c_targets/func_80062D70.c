#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *__osRunningThread; /* __osRunningThread */
extern OSThread *__osRunQueue; /* __osRunQueue */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
/* osYieldThread: puts the running thread back on the run queue and switches threads. */
void osYieldThread(void) {
    unsigned int savedMask = __osDisableInt();
    __osRunningThread->state = 2;
    __osEnqueueAndYield(&__osRunQueue);
    __osRestoreInt(savedMask);
}
