#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern OSThread *__osPopThread(OSThread **queue);
extern void osStartThread(OSThread *thread);
int osJamMesg(OSMesgQueue *queue, void *message, int flag) {
    register unsigned int saved = __osDisableInt();
    while (queue->validCount >= queue->msgCount) {
        if (flag == 1) {
            D_80085AE0->state = 8;
            __osEnqueueAndYield(&queue->fullqueue);
        } else {
            __osRestoreInt(saved);
            return -1;
        }
    }
    queue->first = (queue->first + queue->msgCount - 1) % queue->msgCount;
    queue->msg[queue->first] = message;
    queue->validCount++;
    if (queue->mtqueue->next != 0) {
        osStartThread(__osPopThread(&queue->mtqueue));
    }
    __osRestoreInt(saved);
    return 0;
}
