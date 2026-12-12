#include "offroad_types.h"

typedef struct {
    u32 active;
    void *thread;
    void *command_queue;
    void *event_queue;
    void *access_queue;
    void *dma;
    void *edma;
} OffroadViDeviceManager;

typedef struct {
    u16 type;
    u8 priority;
    u8 pad03;
    void *return_queue;
} OffroadIoMessage;

extern OffroadViDeviceManager D_80084D20;
extern u8 viThread;
extern u8 viEventQueue;
extern u8 vimgr_bss_11C0;
extern u8 viEventBuf;
extern OffroadIoMessage viRetraceMsg;
extern OffroadIoMessage viCounterMsg;
extern void __osTimerServicesInit(void);
extern void func_80061EF0(void *queue, void *messages, s32 count);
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

    if (D_80084D20.active == 0) {
        __osTimerServicesInit();
        func_80061EF0(&viEventQueue, &viEventBuf, 5);
        viRetraceMsg.type = 13;
        viRetraceMsg.priority = 0;
        viRetraceMsg.return_queue = 0;
        viCounterMsg.type = 14;
        viCounterMsg.priority = 0;
        viCounterMsg.return_queue = 0;
        osSetEventMesg(7, &viEventQueue, &viRetraceMsg);
        osSetEventMesg(3, &viEventQueue, &viCounterMsg);
        old_priority = -1;
        current_priority = osGetThreadPri(0);
        if (current_priority < priority) {
            old_priority = current_priority;
            osSetThreadPri(0, priority);
        }
        saved_mask = __osDisableInt();
        D_80084D20.active = 1;
        D_80084D20.thread = &viThread;
        D_80084D20.command_queue = &viEventQueue;
        D_80084D20.event_queue = &viEventQueue;
        D_80084D20.access_queue = 0;
        D_80084D20.dma = 0;
        D_80084D20.edma = 0;
        osCreateThread(&viThread, 0, viMgrMain, &D_80084D20,
                       &vimgr_bss_11C0, priority);
        __osViInit();
        osStartThread(&viThread);
        __osRestoreInt(saved_mask);
        if (old_priority != -1)
            osSetThreadPri(0, old_priority);
    }
}
