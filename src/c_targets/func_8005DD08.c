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

extern u16 D_8008DFA0;
extern u32 D_8009613C;
extern u32 D_80090438;
extern unsigned long long D_80097160;
extern OffroadViContext *func_80066380(void);
extern void func_800623F0(void *queue, void **message, s32 block);
extern void func_8005E110(void);
extern void func_80062570(void *queue, void *message, s32 block);
extern u32 func_80061B60(void);
extern void func_80062A64(void);

/* viMgrMain: process retrace/counter events and maintain the SDK clock. */
void func_8005DD08(void *argument)
{
    OffroadViContext *context;
    OffroadViDeviceManager *manager;
    OffroadIoMessage *message;
    u16 retrace;
    s32 first;
    u32 count;

    message = 0;
    first = 0;
    context = func_80066380();
    retrace = context->retrace_count;
    D_8008DFA0 = retrace;
    if (retrace == 0)
        D_8008DFA0 = 1;
    manager = argument;
    while (1) {
        func_800623F0(manager->event_queue, (void **)&message, 1);
        switch (message->type) {
        case 13:
            func_8005E110();
            D_8008DFA0--;
            if (D_8008DFA0 == 0) {
                context = func_80066380();
                if (context->message_queue != 0)
                    func_80062570(context->message_queue, context->message, 0);
                D_8008DFA0 = context->retrace_count;
            }
            D_8009613C++;
            if (first) {
                count = func_80061B60();
                D_80097160 = count;
                first = 0;
            }
            count = D_80090438;
            D_80090438 = func_80061B60();
            count = D_80090438 - count;
            D_80097160 += count;
            break;
        case 14:
            func_80062A64();
            break;
        }
    }
}
