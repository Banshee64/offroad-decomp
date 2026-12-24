/* libultra: osContInit, __osContGetInitData, __osPackRequestData. One retail object (controller.o in the SDK archive). */
/* module: 0x8005E710 0x8005EA50 */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"
#include "offroad_scheduler_matching.h"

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

/* Decode PIF status replies and return a bit for every present controller. */
void __osContGetInitData(u8 *pattern, OSContStatus *data) {
    u8 *input;
    __OSContRequesFormat request;
    s32 index;
    u8 bits;

    bits = 0;
    input = (u8 *)&__osContPifRam;
    for (index = 0; index < __osMaxControllers; index++, input += sizeof(request), data++) {
        request = *(__OSContRequesFormat *)input;
        data->errno = (request.rxsize & 0xc0) >> 4;
        if (data->errno == 0) {
            data->type = (request.typel << 8) | request.typeh;
            data->status = request.status;
            bits |= 1 << index;
        }
    }
    *pattern = bits;
}

/* Build the PIF status-request command list for every active controller. */
void __osPackRequestData(u8 command) {
    u8 *output;
    __OSContRequesFormat request;
    s32 index;
    u32 *word;
    u32 *status;

    for (index = 15, word = &__osContPifRam.pifstatus; index >= 0; index--) {
        *word = 0;
        word--;
    }
    status = &__osContPifRam.pifstatus;
    output = (u8 *)status - 0x3c;
    *status = 1;

    request.dummy = 0xff;
    request.txsize = 1;
    request.rxsize = 3;
    request.cmd = command;
    request.typeh = 0xff;
    request.typel = 0xff;
    request.status = 0xff;
    request.dummy1 = 0xff;

    for (index = 0; index < __osMaxControllers; index++, output += sizeof(request)) {
        *(__OSContRequesFormat *)output = request;
    }
    *output = 0xfe;
}
