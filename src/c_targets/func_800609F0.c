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
extern int D_80085AA0;
extern SemanticManagerQueue D_800D53F8;
extern char D_8008F1C0;
extern char D_8008F370[0x1000];
extern SemanticManagerQueue D_80090370;
extern void *D_80090388;
extern void func_80061EF0(SemanticManagerQueue *queue, void *buffer, int count);
extern void func_800612D0(void);
extern void osSetEventMesg(int event, SemanticManagerQueue *queue, void *message);
extern int func_80061FF0(void *thread);
extern void func_80062740(void *thread, int priority);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void osCreateThread(
    void *thread, int id, void (*entry)(void *), void *argument,
    void *stack, int priority
);
extern void osStartThread(void *thread);
extern void func_80060F10(void *manager);
extern int func_800683F0(int direction, unsigned int device_address,
                        void *dram_address, unsigned int size);
extern int func_80060B80(void *handle, int direction,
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
        func_80061EF0(&D_80090370, &D_80090388, 1);
        if (!D_80085AA0) func_800612D0();
        osSetEventMesg(8, &D_80090370, (void *)0x22222222);
        old_priority = -1;
        current_priority = func_80061FF0(0);
        if (current_priority < priority) {
            old_priority = current_priority;
            func_80062740(0, priority);
        }
        saved_mask = func_80061D00();
        D_80085A70.active = 1;
        D_80085A70.thread = &D_8008F1C0;
        D_80085A70.command_queue = command_queue;
        D_80085A70.event_queue = &D_80090370;
        D_80085A70.access_queue = &D_800D53F8;
        D_80085A70.dma = func_800683F0;
        D_80085A70.edma = func_80060B80;
        osCreateThread(&D_8008F1C0, 0, func_80060F10, &D_80085A70,
                     &D_8008F370[0x1000], priority);
        osStartThread(&D_8008F1C0);
        func_80061D20(saved_mask);
        if (old_priority != -1) func_80062740(0, old_priority);
    }
}
