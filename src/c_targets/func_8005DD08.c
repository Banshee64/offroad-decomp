#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern u16 gViMgrRetrace;
extern u32 __osViIntrCount;
extern u32 __osBaseCounter;
extern unsigned long long __osCurrentTime;
extern void __osViSwapContext(void);
extern u32 osGetCount(void);
extern void __osTimerInterrupt(void);

/* viMgrMain: process retrace/counter events and maintain the SDK clock. */
void viMgrMain(void *argument)
{
    __OSViContext *context;
    OSDevMgr *manager;
    OSIoMesg *message;
    u16 retrace;
    s32 first;
    u32 count;

    message = 0;
    first = 0;
    context = __osViGetCurrentContext();
    retrace = context->retraceCount;
    gViMgrRetrace = retrace;
    if (retrace == 0)
        gViMgrRetrace = 1;
    manager = argument;
    while (1) {
        osRecvMesg(manager->evtQueue, (void **)&message, 1);
        switch (message->hdr.type) {
        case 13:
            __osViSwapContext();
            gViMgrRetrace--;
            if (gViMgrRetrace == 0) {
                context = __osViGetCurrentContext();
                if (context->msgq != 0)
                    osSendMesg(context->msgq, context->msg, 0);
                gViMgrRetrace = context->retraceCount;
            }
            __osViIntrCount++;
            if (first) {
                count = osGetCount();
                __osCurrentTime = count;
                first = 0;
            }
            count = __osBaseCounter;
            __osBaseCounter = osGetCount();
            count = __osBaseCounter - count;
            __osCurrentTime += count;
            break;
        case 14:
            __osTimerInterrupt();
            break;
        }
    }
}
