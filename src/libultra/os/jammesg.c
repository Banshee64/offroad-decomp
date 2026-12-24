/* libultra: osJamMesg. One retail object (jammesg.o in the SDK archive). */
/* module: 0x800622B0 0x800623F0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSThread *__osRunningThread; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
/*
 * osJamMesg: puts msg at the front of mq; with OS_MESG_BLOCK (1) waits while the
 * queue is full, otherwise returns -1. Wakes the first thread waiting to receive.
 */
int osJamMesg(OSMesgQueue *mq, void *msg, int flag) {
    register unsigned int savedMask = __osDisableInt();
    while (mq->validCount >= mq->msgCount) {
        if (flag == 1) {
            __osRunningThread->state = 8;
            __osEnqueueAndYield(&mq->fullqueue);
        } else {
            __osRestoreInt(savedMask);
            return -1;
        }
    }
    mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
    mq->msg[mq->first] = msg;
    mq->validCount++;
    if (mq->mtqueue->next != 0) {
        osStartThread(__osPopThread(&mq->mtqueue));
    }
    __osRestoreInt(savedMask);
    return 0;
}
