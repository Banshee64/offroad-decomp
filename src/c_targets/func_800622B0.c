#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern OSThread *__osPopThread(OSThread **queue);
extern void osStartThread(OSThread *thread);
/*
 * osJamMesg: puts msg at the front of mq; with OS_MESG_BLOCK (1) waits while the
 * queue is full, otherwise returns -1. Wakes the first thread waiting to receive.
 */
int osJamMesg(OSMesgQueue *mq, void *msg, int flag) {
    register unsigned int savedMask = __osDisableInt();
    while (mq->validCount >= mq->msgCount) {
        if (flag == 1) {
            D_80085AE0->state = 8;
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
