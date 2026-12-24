/* libultra: osRecvMesg. One retail object (recvmesg.o in the SDK archive). */
/* module: 0x800623F0 0x80062520 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern OSThread *__osRunningThread; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
/*
 * osRecvMesg: takes the oldest message from mq into *msg (if msg is not null);
 * with flags 0 returns -1 when empty, otherwise blocks. Wakes a blocked sender.
 */
int osRecvMesg(OSMesgQueue *mq, void **msg, int flags) {
    register unsigned int savedMask;
    savedMask = __osDisableInt();
    while (mq->validCount == 0) {
        if (flags == 0) {
            __osRestoreInt(savedMask);
            return -1;
        }
        __osRunningThread->state = 8;
        __osEnqueueAndYield(&mq->mtqueue);
    }
    if (msg != 0) {
        *msg = mq->msg[mq->first];
    }
    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;
    if (mq->fullqueue->next != 0) {
        osStartThread(__osPopThread(&mq->fullqueue));
    }
    __osRestoreInt(savedMask);
    return 0;
}
