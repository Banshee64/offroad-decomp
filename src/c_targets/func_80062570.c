#include "offroad_names.h"
#include "offroad_os.h"
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern OSThread *__osPopThread(OSThread **queue);
extern void osStartThread(OSThread *thread);
int osSendMesg(OSMesgQueue *queue, void *message, int flags) {
    register unsigned int saved;
    register int last;
    saved = __osDisableInt();
    while (queue->validCount >= queue->msgCount) {
        if (flags == 1) {
            D_80085AE0->state = 8;
            __osEnqueueAndYield(&queue->fullqueue);
        } else {
            __osRestoreInt(saved);
            return -1;
        }
    }
    last = (queue->first + queue->validCount) % queue->msgCount;
    queue->msg[last] = message;
    queue->validCount++;
    if (queue->mtqueue->next != 0) {
        osStartThread(__osPopThread(&queue->mtqueue));
    }
    __osRestoreInt(saved);
    return 0;
}
