#include "offroad_scheduler_matching.h"

typedef struct {
    void *head;
    void *tail;
    s32 valid_count;
    s32 first;
    s32 message_count;
    void *buffer;
} OffroadMessageQueue;

typedef struct {
    void *next;
    void *previous;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
} OffroadTimer;

typedef struct {
    u16 type;
    u8 status;
    u8 error;
} OffroadContStatus;

extern u32 D_80085A60;
extern unsigned long long D_80085AB0;
extern u8 D_800970E4;
extern u8 D_80094B00[];
extern u8 D_80102110;
extern OffroadMessageQueue D_8012C470;
extern void *D_801021C0;
extern unsigned long long func_80062010(void);
extern unsigned long long func_80069C40(unsigned long long dividend,
                                        unsigned long long divisor);
extern void func_80061EF0(OffroadMessageQueue *queue, void *buffer, s32 count);
extern s32 func_80062810(OffroadTimer *timer, unsigned long long value,
                          unsigned long long interval, OffroadMessageQueue *queue,
                          void *message);
extern void func_800623F0(void *queue, void *message, s32 flags);
extern void func_8005E994(u8 command);
extern s32 func_80066490(s32 direction, void *buffer);
extern void func_8005E8E0(u8 *pattern, OffroadContStatus *data);
extern void func_80066550(void);

/* Initialize controller PIF state, waiting until the hardware startup interval. */
s32 func_8005E710(void *queue, u8 *pattern, OffroadContStatus *data) {
    void *dummy;
    s32 result;
    unsigned long long time;
    OffroadTimer timer;
    OffroadMessageQueue timer_queue;

    if (D_80085A60 != 0) return 0;
    D_80085A60 = 1;
    time = func_80062010();
    if (time < func_80069C40(D_80085AB0, 2)) {
#ifdef OFFROAD_HOST_TEST
        OffroadMessageQueue *wait_queue = &timer_queue;
        void *wait_message = &dummy;
        OffroadTimer *wait_timer;
        unsigned long long interval;
        unsigned long long delay;
#else
        register OffroadMessageQueue *wait_queue __asm__("$17") = &timer_queue;
        register void *wait_message __asm__("$16") = &dummy;
        register OffroadTimer *wait_timer __asm__("$4");
        register unsigned long long interval __asm__("$8");
        register unsigned long long delay __asm__("$2");
#endif
        func_80061EF0(wait_queue, wait_message, 1);
        delay = func_80069C40(D_80085AB0, 2);
        interval = 0;
        wait_timer = &timer;
#ifndef OFFROAD_HOST_TEST
        /* Preserve the KMC timer-call temporaries without emitting instructions. */
        __asm__ volatile("" : "=r"(delay), "=r"(interval)
                         : "0"(delay), "1"(interval), "r"(wait_timer));
#endif
        delay -= time;
        func_80062810(wait_timer, delay, interval, wait_queue, wait_message);
        func_800623F0(wait_queue, wait_message, 1);
    }
    D_800970E4 = 4;
    func_8005E994(0);
    func_80066490(1, D_80094B00);
    func_800623F0(queue, &dummy, 1);
    result = func_80066490(0, D_80094B00);
    func_800623F0(queue, &dummy, 1);
    func_8005E8E0(pattern, data);
    D_80102110 = 0;
    func_80066550();
    func_80061EF0(&D_8012C470, &D_801021C0, 1);
    return result;
}
