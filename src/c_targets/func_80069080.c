#include "offroad_types.h"

typedef struct OffroadDestroyThread {
    void *pad00;
    s32 priority;
    struct OffroadDestroyThread *queue;
    struct OffroadDestroyThread *next;
    u16 state;
} OffroadDestroyThread;

extern OffroadDestroyThread *D_80085ADC;
extern OffroadDestroyThread *D_80085AE0;
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);
extern void __osDequeueThread(OffroadDestroyThread **queue, OffroadDestroyThread *thread);
extern void __osDispatchThread(void);

/* osDestroyThread: unlink a stopped thread and dispatch if it was current. */
void osDestroyThread(OffroadDestroyThread *thread)
{
    OffroadDestroyThread *previous;
    OffroadDestroyThread *current;
    u32 mask;

    mask = __osDisableInt();
    if (thread == 0) {
        thread = D_80085AE0;
    } else if (thread->state != 1) {
        __osDequeueThread((OffroadDestroyThread **)thread->queue, thread);
    }
    if (D_80085ADC == thread) {
        D_80085ADC = thread->next;
    } else {
        previous = D_80085ADC;
        current = previous->next;
        while (current != 0) {
            if (current == thread) {
                previous->next = thread->next;
                break;
            }
            previous = current;
            current = current->next;
        }
    }
    if (thread == D_80085AE0)
        __osDispatchThread();
    __osRestoreInt(mask);
}
