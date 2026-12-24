/* libultra: osSetThreadPri. One retail object (setthreadpri.o in the SDK archive). */
/* module: 0x80062740 0x80062810 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSThread *__osRunQueue; /* __osRunQueue */
extern OSThread *__osRunningThread; /* __osRunningThread */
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
    if (t == 0) t = __osRunningThread;
    if (t->priority != pri) {
        t->priority = pri;
        if (t != __osRunningThread && t->state != 1) {
            __osDequeueThread(t->queue, t);
            __osEnqueueThread(t->queue, t);
        }
        if (__osRunningThread->priority < __osRunQueue->priority) {
            __osRunningThread->state = 2;
            __osEnqueueAndYield(&__osRunQueue);
        }
    }
    __osRestoreInt(savedMask);
}
