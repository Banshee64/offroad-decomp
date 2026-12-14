#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AD8; /* __osRunQueue */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern void __osEnqueueThread(OSThread **queue, OSThread *thread);
extern OSThread *__osPopThread(OSThread **queue);
extern void __osDispatchThread(void);
/*
 * osStartThread: makes a waiting or stopped thread runnable (a stopped thread with
 * its own wait queue moves the queue head to the run queue instead), then
 * dispatches or yields if the run queue now has a higher priority.
 */
void osStartThread(OSThread *t) {
    register unsigned int savedMask = __osDisableInt();
    switch (t->state) {
    case 8:
        t->state = 2;
        __osEnqueueThread(&D_80085AD8, t);
        break;
    case 1:
        if (t->queue == 0 || t->queue == &D_80085AD8) {
            t->state = 2;
            __osEnqueueThread(&D_80085AD8, t);
        } else {
            t->state = 8;
            __osEnqueueThread(t->queue, t);
            __osEnqueueThread(&D_80085AD8, __osPopThread(t->queue));
        }
        break;
    }
    if (D_80085AE0 == 0) {
        __osDispatchThread();
    } else if (D_80085AE0->priority < D_80085AD8->priority) {
        D_80085AE0->state = 2;
        __osEnqueueAndYield(&D_80085AD8);
    }
    __osRestoreInt(savedMask);
}
