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
extern u8 D_8008DFA8;
extern u8 D_8008F160;
extern u8 vimgr_bss_11C0;
extern u8 D_8008F178;
extern OffroadIoMessage D_8008F190;
extern OffroadIoMessage D_8008F1A8;
extern void func_80062A10(void);
extern void func_80061EF0(void *queue, void *messages, s32 count);
extern void osSetEventMesg(s32 event, void *queue, void *message);
extern s32 func_80061FF0(void *thread);
extern void func_80062740(void *thread, s32 priority);
extern u32 func_80061D00(void);
extern void osCreateThread(void *thread, s32 id, void (*entry)(void *), void *argument,
                          void *stack, s32 priority);
extern void func_80066270(void);
extern void osStartThread(void *thread);
extern void func_80061D20(u32 mask);
extern void func_8005DD08(void *argument);

/* osCreateViManager: initialize the VI event manager once and start its thread. */
void osCreateViManager(s32 priority)
{
    u32 saved_mask;
    s32 old_priority;
    s32 current_priority;

    if (D_80084D20.active == 0) {
        func_80062A10();
        func_80061EF0(&D_8008F160, &D_8008F178, 5);
        D_8008F190.type = 13;
        D_8008F190.priority = 0;
        D_8008F190.return_queue = 0;
        D_8008F1A8.type = 14;
        D_8008F1A8.priority = 0;
        D_8008F1A8.return_queue = 0;
        osSetEventMesg(7, &D_8008F160, &D_8008F190);
        osSetEventMesg(3, &D_8008F160, &D_8008F1A8);
        old_priority = -1;
        current_priority = func_80061FF0(0);
        if (current_priority < priority) {
            old_priority = current_priority;
            func_80062740(0, priority);
        }
        saved_mask = func_80061D00();
        D_80084D20.active = 1;
        D_80084D20.thread = &D_8008DFA8;
        D_80084D20.command_queue = &D_8008F160;
        D_80084D20.event_queue = &D_8008F160;
        D_80084D20.access_queue = 0;
        D_80084D20.dma = 0;
        D_80084D20.edma = 0;
        osCreateThread(&D_8008DFA8, 0, func_8005DD08, &D_80084D20,
                       &vimgr_bss_11C0, priority);
        func_80066270();
        osStartThread(&D_8008DFA8);
        func_80061D20(saved_mask);
        if (old_priority != -1)
            func_80062740(0, old_priority);
    }
}
