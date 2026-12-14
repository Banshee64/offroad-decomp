#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern u16 gViMgrRetrace;
extern u32 __osViIntrCount;
extern u32 D_80090438;
extern unsigned long long D_80097160;
extern __OSViContext *__osViGetCurrentContext(void);
extern void osRecvMesg(void *queue, void **message, s32 block);
extern void __osViSwapContext(void);
extern void osSendMesg(void *queue, void *message, s32 block);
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
                D_80097160 = count;
                first = 0;
            }
            count = D_80090438;
            D_80090438 = osGetCount();
            count = D_80090438 - count;
            D_80097160 += count;
            break;
        case 14:
            __osTimerInterrupt();
            break;
        }
    }
}
