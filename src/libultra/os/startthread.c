/* libultra: osStartThread. One retail object (startthread.o in the SDK archive). */
/* module: 0x800628B0 0x800629D0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSThread *__osRunQueue; /* __osRunQueue */
extern OSThread *__osRunningThread; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern void __osEnqueueThread(OSThread **queue, OSThread *thread);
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
        __osEnqueueThread(&__osRunQueue, t);
        break;
    case 1:
        if (t->queue == 0 || t->queue == &__osRunQueue) {
            t->state = 2;
            __osEnqueueThread(&__osRunQueue, t);
        } else {
            t->state = 8;
            __osEnqueueThread(t->queue, t);
            __osEnqueueThread(&__osRunQueue, __osPopThread(t->queue));
        }
        break;
    }
    if (__osRunningThread == 0) {
        __osDispatchThread();
    } else if (__osRunningThread->priority < __osRunQueue->priority) {
        __osRunningThread->state = 2;
        __osEnqueueAndYield(&__osRunQueue);
    }
    __osRestoreInt(savedMask);
}
