/* libultra: osCreateViManager, viMgrMain. One retail object (vimgr.o in the SDK archive). */
/* module: 0x8005DB70 0x8005DEA0 */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern OSDevMgr __osViDevMgr; /* __osViDevMgr */
extern OSThread viThread;
extern OSMesgQueue viEventQueue;
extern u8 vimgr_bss_11C0;
extern OSMesg viEventBuf[];
extern OSIoMesg viRetraceMsg;
extern OSIoMesg viCounterMsg;
extern void __osTimerServicesInit(void);
extern u32 __osDisableInt(void);
extern void __osViInit(void);
extern void __osRestoreInt(u32 mask);
extern void viMgrMain(void *argument);

/* osCreateViManager: initialize the VI event manager once and start its thread. */
void osCreateViManager(s32 priority)
{
    u32 saved_mask;
    s32 old_priority;
    s32 current_priority;

    if (__osViDevMgr.active == 0) {
        __osTimerServicesInit();
        osCreateMesgQueue(&viEventQueue, viEventBuf, 5);
        viRetraceMsg.hdr.type = 13;
        viRetraceMsg.hdr.pri = 0;
        viRetraceMsg.hdr.retQueue = 0;
        viCounterMsg.hdr.type = 14;
        viCounterMsg.hdr.pri = 0;
        viCounterMsg.hdr.retQueue = 0;
        osSetEventMesg(7, &viEventQueue, &viRetraceMsg);
        osSetEventMesg(3, &viEventQueue, &viCounterMsg);
        old_priority = -1;
        current_priority = osGetThreadPri(0);
        if (current_priority < priority) {
            old_priority = current_priority;
            osSetThreadPri(0, priority);
        }
        saved_mask = __osDisableInt();
        __osViDevMgr.active = 1;
        __osViDevMgr.thread = &viThread;
        __osViDevMgr.cmdQueue = &viEventQueue;
        __osViDevMgr.evtQueue = &viEventQueue;
        __osViDevMgr.acsQueue = 0;
        __osViDevMgr.dma = 0;
        __osViDevMgr.edma = 0;
        osCreateThread(&viThread, 0, viMgrMain, &__osViDevMgr,
                       &vimgr_bss_11C0, priority);
        __osViInit();
        osStartThread(&viThread);
        __osRestoreInt(saved_mask);
        if (old_priority != -1)
            osSetThreadPri(0, old_priority);
    }
}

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
