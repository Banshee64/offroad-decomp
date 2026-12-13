#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern OSThread *__osPopThread(OSThread **queue);
extern void osStartThread(OSThread *thread);
int func_800623F0(OSMesgQueue *queue, void **message, int flags) {
    register unsigned int saved;
    saved = __osDisableInt();
    while (queue->validCount == 0) {
        if (flags == 0) {
            __osRestoreInt(saved);
            return -1;
        }
        D_80085AE0->state = 8;
        __osEnqueueAndYield(&queue->mtqueue);
    }
    if (message != 0) {
        *message = queue->msg[queue->first];
    }
    queue->first = (queue->first + 1) % queue->msgCount;
    queue->validCount--;
    if (queue->fullqueue->next != 0) {
        osStartThread(__osPopThread(&queue->fullqueue));
    }
    __osRestoreInt(saved);
    return 0;
}
