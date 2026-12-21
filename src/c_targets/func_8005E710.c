#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern u32 __osContinitialized;
extern unsigned long long osClockRate;
extern u8 __osMaxControllers;
extern u8 __osContLastCmd;
extern OSMesgQueue __osEepromTimerQ;
extern OSMesg __osEepromTimerMsg;
extern unsigned long long osGetTime(void);
extern void __osSiCreateAccessQueue(void);

/* osContInit: wait until 0.5 s after boot, probe the controllers once and
   set up the SI access and EEPROM timer queues. */
s32 osContInit(OSMesgQueue *queue, u8 *pattern, OSContStatus *data) {
    void *dummy;
    s32 result = 0;
    unsigned long long time;
    OSTimer timer;
    OSMesgQueue timer_queue;

    if (__osContinitialized != 0) return 0;
    __osContinitialized = 1;
    time = osGetTime();
    if (time < osClockRate / 2) {
        osCreateMesgQueue(&timer_queue, &dummy, 1);
        osSetTimer(&timer, osClockRate / 2 - time, 0, &timer_queue, &dummy);
        osRecvMesg(&timer_queue, &dummy, 1);
    }
    __osMaxControllers = 4;
    __osPackRequestData(0);
    result = __osSiRawStartDma(1, &__osContPifRam);
    osRecvMesg(queue, &dummy, 1);
    result = __osSiRawStartDma(0, &__osContPifRam);
    osRecvMesg(queue, &dummy, 1);
    __osContGetInitData(pattern, data);
    __osContLastCmd = 0;
    __osSiCreateAccessQueue();
    osCreateMesgQueue(&__osEepromTimerQ, &__osEepromTimerMsg, 1);
    return result;
}
