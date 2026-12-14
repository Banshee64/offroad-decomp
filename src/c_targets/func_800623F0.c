#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSThread *D_80085AE0; /* __osRunningThread */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(OSThread **queue);
extern OSThread *__osPopThread(OSThread **queue);
extern void osStartThread(OSThread *thread);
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
        D_80085AE0->state = 8;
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
