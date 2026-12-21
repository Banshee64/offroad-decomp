#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSEventState __osEventStateTab[]; /* __osEventStateTab */
extern OSThread *__osRunQueue; /* __osRunQueue */
extern void __osEnqueueThread(OSThread **queue, OSThread *thread);

/* __osLeoResume: post the PI event and wake one waiting message receiver. */
void __osLeoResume(void)
{
    __OSEventState *event;
    OSMesgQueue *queue;
    s32 slot;

    event = &__osEventStateTab[8];
    queue = event->messageQueue;
    if (queue == 0 || queue->validCount >= queue->msgCount)
        return;
    slot = (queue->first + queue->validCount) % queue->msgCount;
    queue->msg[slot] = event->message;
    queue->validCount++;
    if (queue->mtqueue->next != 0)
        __osEnqueueThread(&__osRunQueue, __osPopThread(&queue->mtqueue));
}
