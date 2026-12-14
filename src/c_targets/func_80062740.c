#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AD8; /* __osRunQueue */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osDequeueThread(
    OSThread **queue, OSThread *thread
);
extern void __osEnqueueAndYield(OSThread **queue);
extern void __osEnqueueThread(
    OSThread **queue, OSThread *thread
);
/*
 * osSetThreadPri: changes the priority of thread t (null: the running thread),
 * re-sorting its queue, and yields if the run queue now has a higher priority.
 */
void osSetThreadPri(OSThread *t, int pri) {
    register unsigned int savedMask = __osDisableInt();
    if (t == 0) t = D_80085AE0;
    if (t->priority != pri) {
        t->priority = pri;
        if (t != D_80085AE0 && t->state != 1) {
            __osDequeueThread(t->queue, t);
            __osEnqueueThread(t->queue, t);
        }
        if (D_80085AE0->priority < D_80085AD8->priority) {
            D_80085AE0->state = 2;
            __osEnqueueAndYield(&D_80085AD8);
        }
    }
    __osRestoreInt(savedMask);
}
