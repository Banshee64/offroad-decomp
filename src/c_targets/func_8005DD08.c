#include "offroad_types.h"

typedef struct {
    u16 state;
    u16 retrace_count;
    u8 pad04[12];
    void *message_queue;
    void *message;
} OffroadViContext;

typedef struct {
    u8 pad00[12];
    void *event_queue;
} OffroadViDeviceManager;

typedef struct {
    u16 type;
} OffroadIoMessage;

extern u16 gViMgrRetrace;
extern u32 __osViIntrCount;
extern u32 D_80090438;
extern unsigned long long D_80097160;
extern OffroadViContext *__osViGetCurrentContext(void);
extern void func_800623F0(void *queue, void **message, s32 block);
extern void __osViSwapContext(void);
extern void osSendMesg(void *queue, void *message, s32 block);
extern u32 osGetCount(void);
extern void __osTimerInterrupt(void);

/* viMgrMain: process retrace/counter events and maintain the SDK clock. */
void viMgrMain(void *argument)
{
    OffroadViContext *context;
    OffroadViDeviceManager *manager;
    OffroadIoMessage *message;
    u16 retrace;
    s32 first;
    u32 count;

    message = 0;
    first = 0;
    context = __osViGetCurrentContext();
    retrace = context->retrace_count;
    gViMgrRetrace = retrace;
    if (retrace == 0)
        gViMgrRetrace = 1;
    manager = argument;
    while (1) {
        func_800623F0(manager->event_queue, (void **)&message, 1);
        switch (message->type) {
        case 13:
            __osViSwapContext();
            gViMgrRetrace--;
            if (gViMgrRetrace == 0) {
                context = __osViGetCurrentContext();
                if (context->message_queue != 0)
                    osSendMesg(context->message_queue, context->message, 0);
                gViMgrRetrace = context->retrace_count;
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
