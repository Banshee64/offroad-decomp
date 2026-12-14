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
extern void osCreateMesgQueue(void *queue, void *messages, s32 count);
extern void osSetEventMesg(s32 event, void *queue, void *message);
extern s32 osGetThreadPri(void *thread);
extern void osSetThreadPri(void *thread, s32 priority);
extern u32 __osDisableInt(void);
extern void osCreateThread(void *thread, s32 id, void (*entry)(void *), void *argument,
                          void *stack, s32 priority);
extern void __osViInit(void);
extern void osStartThread(void *thread);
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
