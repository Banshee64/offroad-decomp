#include "offroad_types.h"
#include "offroad_os.h"

extern OSThread *D_80085ADC; /* __osActiveQueue */
extern OSThread *__osRunningThread; /* __osRunningThread */
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);
extern void __osDequeueThread(OSThread **queue, OSThread *thread);
extern void __osDispatchThread(void);

/* osDestroyThread: unlink a stopped thread and dispatch if it was current. */
void osDestroyThread(OSThread *thread)
{
    OSThread *previous;
    OSThread *current;
    u32 mask;

    mask = __osDisableInt();
    if (thread == 0) {
        thread = __osRunningThread;
    } else if (thread->state != 1) {
        __osDequeueThread(thread->queue, thread);
    }
    if (D_80085ADC == thread) {
        D_80085ADC = thread->tlnext;
    } else {
        previous = D_80085ADC;
        current = previous->tlnext;
        while (current != 0) {
            if (current == thread) {
                previous->tlnext = thread->tlnext;
                break;
            }
            previous = current;
            current = current->tlnext;
        }
    }
    if (thread == __osRunningThread)
        __osDispatchThread();
    __osRestoreInt(mask);
}
