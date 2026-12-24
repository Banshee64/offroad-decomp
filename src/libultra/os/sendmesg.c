/* libultra: osSendMesg. One retail object (sendmesg.o in the SDK archive). */
/* module: 0x80062570 0x800626A0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSThread *__osRunningThread; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
/*
 * osSendMesg: appends msg to mq; with OS_MESG_BLOCK (1) waits while the queue is
 * full, otherwise returns -1. Wakes the first thread waiting to receive.
 */
int osSendMesg(OSMesgQueue *mq, void *msg, int flags) {
    register unsigned int savedMask;
    register int last;
    savedMask = __osDisableInt();
    while (mq->validCount >= mq->msgCount) {
        if (flags == 1) {
            __osRunningThread->state = 8;
            __osEnqueueAndYield(&mq->fullqueue);
        } else {
            __osRestoreInt(savedMask);
            return -1;
        }
    }
    last = (mq->first + mq->validCount) % mq->msgCount;
    mq->msg[last] = msg;
    mq->validCount++;
    if (mq->mtqueue->next != 0) {
        osStartThread(__osPopThread(&mq->mtqueue));
    }
    __osRestoreInt(savedMask);
    return 0;
}
