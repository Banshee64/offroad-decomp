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
extern u32 func_80061D00(void);
extern void func_80061D20(u32 mask);
extern void func_800629D0(OffroadDestroyThread **queue, OffroadDestroyThread *thread);
extern void func_80068D94(void);

/* osDestroyThread: unlink a stopped thread and dispatch if it was current. */
void func_80069080(OffroadDestroyThread *thread)
{
    OffroadDestroyThread *previous;
    OffroadDestroyThread *current;
    u32 mask;

    mask = func_80061D00();
    if (thread == 0) {
        thread = D_80085AE0;
    } else if (thread->state != 1) {
        func_800629D0((OffroadDestroyThread **)thread->queue, thread);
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
        func_80068D94();
    func_80061D20(mask);
}
