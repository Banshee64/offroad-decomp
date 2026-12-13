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
void osSetThreadPri(OSThread *thread, int priority) {
    register unsigned int saved = __osDisableInt();
    if (thread == 0) thread = D_80085AE0;
    if (thread->priority != priority) {
        thread->priority = priority;
        if (thread != D_80085AE0 && thread->state != 1) {
            __osDequeueThread(thread->queue, thread);
            __osEnqueueThread(thread->queue, thread);
        }
        if (D_80085AE0->priority < D_80085AD8->priority) {
            D_80085AE0->state = 2;
            __osEnqueueAndYield(&D_80085AD8);
        }
    }
    __osRestoreInt(saved);
}
