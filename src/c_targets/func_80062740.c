#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticPriorityThread {
    struct SemanticPriorityThread *next;
    int priority;
    struct SemanticPriorityThread **queue;
    struct SemanticPriorityThread *tlnext;
    unsigned short state;
} SemanticPriorityThread;
extern SemanticPriorityThread *D_80085AD8;
extern SemanticPriorityThread *D_80085AE0;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osDequeueThread(
    SemanticPriorityThread **queue, SemanticPriorityThread *thread
);
extern void __osEnqueueAndYield(SemanticPriorityThread **queue);
extern void __osEnqueueThread(
    SemanticPriorityThread **queue, SemanticPriorityThread *thread
);
void osSetThreadPri(SemanticPriorityThread *thread, int priority) {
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
