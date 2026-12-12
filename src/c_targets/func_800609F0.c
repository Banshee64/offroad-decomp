#include "offroad_names.h"
typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticManagerQueue;
typedef struct {
    int active;
    void *thread;
    SemanticManagerQueue *command_queue;
    SemanticManagerQueue *event_queue;
    SemanticManagerQueue *access_queue;
    void *dma;
    void *edma;
} SemanticDeviceManager;
extern SemanticDeviceManager D_80085A70;
extern int __osPiAccessQueueEnabled;
extern SemanticManagerQueue D_800D53F8;
extern char D_8008F1C0;
extern char piThreadStack[0x1000];
extern SemanticManagerQueue piEventQueue;
extern void *piEventBuf;
extern void func_80061EF0(SemanticManagerQueue *queue, void *buffer, int count);
extern void __osPiCreateAccessQueue(void);
extern void osSetEventMesg(int event, SemanticManagerQueue *queue, void *message);
extern int osGetThreadPri(void *thread);
extern void osSetThreadPri(void *thread, int priority);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void osCreateThread(
    void *thread, int id, void (*entry)(void *), void *argument,
    void *stack, int priority
);
extern void osStartThread(void *thread);
extern void __osDevMgrMain(void *manager);
extern int osPiRawStartDma(int direction, unsigned int device_address,
                        void *dram_address, unsigned int size);
extern int osEPiRawStartDma(void *handle, int direction,
                        unsigned int device_address, void *dram_address,
                        unsigned int size);
void osCreatePiManager(
    int priority, SemanticManagerQueue *command_queue,
    void *command_buffer, int command_count
) {
    unsigned int saved_mask;
    int old_priority;
    int current_priority;
    if (!D_80085A70.active) {
        func_80061EF0(command_queue, command_buffer, command_count);
        func_80061EF0(&piEventQueue, &piEventBuf, 1);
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
        D_80085A70.command_queue = command_queue;
        D_80085A70.event_queue = &piEventQueue;
        D_80085A70.access_queue = &D_800D53F8;
        D_80085A70.dma = osPiRawStartDma;
        D_80085A70.edma = osEPiRawStartDma;
        osCreateThread(&D_8008F1C0, 0, __osDevMgrMain, &D_80085A70,
                     &piThreadStack[0x1000], priority);
        osStartThread(&D_8008F1C0);
        __osRestoreInt(saved_mask);
        if (old_priority != -1) osSetThreadPri(0, old_priority);
    }
}
