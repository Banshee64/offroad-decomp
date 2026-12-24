/* libultra: osCreatePiManager. One retail object (pimgr.o in the SDK archive). */
/* module: 0x800609F0 0x80060B80 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern OSDevMgr __osPiDevMgr;
extern int __osPiAccessQueueEnabled;
extern OSThread piThread;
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
    if (!__osPiDevMgr.active) {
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
        __osPiDevMgr.active = 1;
        __osPiDevMgr.thread = &piThread;
        __osPiDevMgr.cmdQueue = command_queue;
        __osPiDevMgr.evtQueue = &piEventQueue;
        __osPiDevMgr.acsQueue = &__osPiAccessQueue;
        __osPiDevMgr.dma = osPiRawStartDma;
        __osPiDevMgr.edma = osEPiRawStartDma;
        osCreateThread(&piThread, 0, __osDevMgrMain, &__osPiDevMgr,
                     &piThreadStack[0x1000], priority);
        osStartThread(&piThread);
        __osRestoreInt(saved_mask);
        if (old_priority != -1) osSetThreadPri(0, old_priority);
    }
}
