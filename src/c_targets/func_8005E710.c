#include "offroad_types.h"
#include "offroad_os.h"

extern u32 D_80085A60;
extern unsigned long long osClockRate;
extern u8 D_800970E4;
extern OSPifRam D_80094B00; /* __osContPifRam */
extern u8 D_80102110;
extern OSMesgQueue D_8012C470;
extern OSMesg __osEepromTimerMsg;
extern unsigned long long osGetTime(void);
extern void func_80061EF0(OSMesgQueue *queue, void *buffer, s32 count);
extern s32 osSetTimer(OSTimer *timer, unsigned long long value,
                          unsigned long long interval, OSMesgQueue *queue,
                          void *message);
extern void func_800623F0(void *queue, void *message, s32 flags);
extern void __osPackRequestData(u8 command);
extern s32 __osSiRawStartDma(s32 direction, void *buffer);
extern void __osContGetInitData(u8 *pattern, OSContStatus *data);
extern void __osSiCreateAccessQueue(void);

/* osContInit: wait until 0.5 s after boot, probe the controllers once and
   set up the SI access and EEPROM timer queues. */
s32 osContInit(void *queue, u8 *pattern, OSContStatus *data) {
    void *dummy;
    s32 result = 0;
    unsigned long long time;
    OSTimer timer;
    OSMesgQueue timer_queue;

    if (D_80085A60 != 0) return 0;
    D_80085A60 = 1;
    time = osGetTime();
    if (time < osClockRate / 2) {
        func_80061EF0(&timer_queue, &dummy, 1);
        osSetTimer(&timer, osClockRate / 2 - time, 0, &timer_queue, &dummy);
        func_800623F0(&timer_queue, &dummy, 1);
    }
    D_800970E4 = 4;
    __osPackRequestData(0);
    result = __osSiRawStartDma(1, &D_80094B00);
    func_800623F0(queue, &dummy, 1);
    result = __osSiRawStartDma(0, &D_80094B00);
    func_800623F0(queue, &dummy, 1);
    __osContGetInitData(pattern, data);
    D_80102110 = 0;
    __osSiCreateAccessQueue();
    func_80061EF0(&D_8012C470, &__osEepromTimerMsg, 1);
    return result;
}
