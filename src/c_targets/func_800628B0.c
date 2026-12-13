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
void osStartThread(OSThread *thread) {
    register unsigned int saved = __osDisableInt();
    switch (thread->state) {
    case 8:
        thread->state = 2;
        __osEnqueueThread(&D_80085AD8, thread);
        break;
    case 1:
        if (thread->queue == 0 || thread->queue == &D_80085AD8) {
            thread->state = 2;
            __osEnqueueThread(&D_80085AD8, thread);
        } else {
            thread->state = 8;
            __osEnqueueThread(thread->queue, thread);
            __osEnqueueThread(&D_80085AD8, __osPopThread(thread->queue));
        }
        break;
    }
    if (D_80085AE0 == 0) {
        __osDispatchThread();
    } else if (D_80085AE0->priority < D_80085AD8->priority) {
        D_80085AE0->state = 2;
        __osEnqueueAndYield(&D_80085AD8);
    }
    __osRestoreInt(saved);
}
