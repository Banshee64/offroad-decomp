#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSEventState D_8012C178[]; /* __osEventStateTab */
extern OSThread *D_80085AD8; /* __osRunQueue */
extern OSThread *__osPopThread(OSThread **queue);
extern void __osEnqueueThread(OSThread **queue, OSThread *thread);

/* __osLeoResume: post the PI event and wake one waiting message receiver. */
void __osLeoResume(void)
{
    __OSEventState *event;
    OSMesgQueue *queue;
    s32 slot;

    event = &D_8012C178[8];
    queue = event->messageQueue;
    if (queue == 0 || queue->validCount >= queue->msgCount)
        return;
    slot = (queue->first + queue->validCount) % queue->msgCount;
    queue->msg[slot] = event->message;
    queue->validCount++;
    if (queue->mtqueue->next != 0)
        __osEnqueueThread(&D_80085AD8, __osPopThread(&queue->mtqueue));
}
