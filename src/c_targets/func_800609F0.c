#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
extern OSDevMgr D_80085A70; /* __osPiDevMgr */
extern int __osPiAccessQueueEnabled;
extern OSThread D_8008F1C0; /* piThread */
extern char piThreadStack[0x1000];
extern OSMesgQueue piEventQueue;
extern OSMesg piEventBuf;
extern void __osPiCreateAccessQueue(void);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osDevMgrMain(void *manager);
extern int osPiRawStartDma(int direction, unsigned int device_address,
                        void *dram_address, unsigned int size);
extern int osEPiRawStartDma(OSPiHandle *handle, int direction,
                        unsigned int device_address, void *dram_address,
                        unsigned int size);
/* osCreatePiManager: once, set up the PI command/event queues and access
 * queue, then start the PI device manager thread. */
void osCreatePiManager(
    int priority, OSMesgQueue *command_queue,
    OSMesg *command_buffer, int command_count
) {
    unsigned int saved_mask;
    int old_priority;
    int current_priority;
    if (!D_80085A70.active) {
        osCreateMesgQueue(command_queue, command_buffer, command_count);
        osCreateMesgQueue(&piEventQueue, &piEventBuf, 1);
        if (!__osPiAccessQueueEnabled) __osPiCreateAccessQueue();
        osSetEventMesg(8, &piEventQueue, (void *)0x22222222);
        old_priority = -1;
        current_priority = osGetThreadPri(0);
        if (current_priority < priority) {
            old_priority = current_priority;
            osSetThreadPri(0, priority);
        }
        saved_mask = __osDisableInt();
        D_80085A70.active = 1;
        D_80085A70.thread = &D_8008F1C0;
        D_80085A70.cmdQueue = command_queue;
        D_80085A70.evtQueue = &piEventQueue;
        D_80085A70.acsQueue = &D_800D53F8;
        D_80085A70.dma = osPiRawStartDma;
        D_80085A70.edma = osEPiRawStartDma;
        osCreateThread(&D_8008F1C0, 0, __osDevMgrMain, &D_80085A70,
                     &piThreadStack[0x1000], priority);
        osStartThread(&D_8008F1C0);
        __osRestoreInt(saved_mask);
        if (old_priority != -1) osSetThreadPri(0, old_priority);
    }
}
