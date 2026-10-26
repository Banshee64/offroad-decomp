#include "offroad_types.h"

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
extern void func_80061EF0(OffroadMessageQueue *queue, void *buffer, s32 count);
extern s32 func_80062810(OffroadTimer *timer, unsigned long long value,
                          unsigned long long interval, OffroadMessageQueue *queue,
                          void *message);
extern void func_800623F0(void *queue, void *message, s32 flags);
extern void func_8005E994(u8 command);
extern s32 func_80066490(s32 direction, void *buffer);
extern void func_8005E8E0(u8 *pattern, OffroadContStatus *data);
extern void func_80066550(void);

/* osContInit: wait until 0.5 s after boot, probe the controllers once and
   set up the SI access and EEPROM timer queues. */
s32 func_8005E710(void *queue, u8 *pattern, OffroadContStatus *data) {
    void *dummy;
    s32 result = 0;
    unsigned long long time;
    OffroadTimer timer;
    OffroadMessageQueue timer_queue;

    if (D_80085A60 != 0) return 0;
    D_80085A60 = 1;
    time = func_80062010();
    if (time < D_80085AB0 / 2) {
        func_80061EF0(&timer_queue, &dummy, 1);
        func_80062810(&timer, D_80085AB0 / 2 - time, 0, &timer_queue, &dummy);
        func_800623F0(&timer_queue, &dummy, 1);
    }
    D_800970E4 = 4;
    func_8005E994(0);
    result = func_80066490(1, D_80094B00);
    func_800623F0(queue, &dummy, 1);
    result = func_80066490(0, D_80094B00);
    func_800623F0(queue, &dummy, 1);
    func_8005E8E0(pattern, data);
    D_80102110 = 0;
    func_80066550();
    func_80061EF0(&D_8012C470, &D_801021C0, 1);
    return result;
}
