#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern OSThread *D_80085AD8; /* __osRunQueue */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
/* osYieldThread: puts the running thread back on the run queue and switches threads. */
void osYieldThread(void) {
    unsigned int savedMask = __osDisableInt();
    D_80085AE0->state = 2;
    __osEnqueueAndYield(&D_80085AD8);
    __osRestoreInt(savedMask);
}
