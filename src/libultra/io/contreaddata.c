/* libultra: osContStartReadData, osContGetReadData, __osPackReadData. One retail object (contreaddata.o in the SDK archive). */
/* module: 0x8005E500 0x8005E710 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern u8 __osContLastCmd;
extern void __osSiGetAccess(void);
extern void __osPackReadData(void);
extern void __osSiRelAccess(void);

/* Submit a controller read, preparing PIF commands only when they changed. */
s32 osContStartReadData(OSMesgQueue *queue) {
    s32 result;
    s32 index;
    u32 fill;

    __osSiGetAccess();
    if (__osContLastCmd != 1) {
        __osPackReadData();
        __osSiRawStartDma(1, &__osContPifRam);
        osRecvMesg(queue, 0, 1);
    }

    for (fill = 0xff, index = 15; index >= 0; index--) {
        ((u32 *)&__osContPifRam)[index] = fill;
    }
    __osContPifRam.pifstatus = 0;
    result = __osSiRawStartDma(0, &__osContPifRam);
    __osContLastCmd = 1;
    __osSiRelAccess();
    return result;
}

extern u8 __osMaxControllers;

/* Decode each controller response record from the PIF DMA buffer. */
void osContGetReadData(OSContPad *data) {
    u8 *input = (u8 *)&__osContPifRam;
    s32 index;
    __OSContReadFormat read_format;

    for (index = 0; index < __osMaxControllers; index++, input += 8, data++) {
        read_format = *(__OSContReadFormat *)input;
        data->errno = (read_format.rxsize & 0xc0) >> 4;
        if (data->errno == 0) {
            data->button = read_format.button;
            data->stick_x = read_format.stick_x;
            data->stick_y = read_format.stick_y;
        }
    }
}

/* __osPackReadData: build one controller-read PIF command for each channel. */
void __osPackReadData(void)
{
    __OSContReadFormat read_format;
    u8 *output;
    s32 index;

    output = (u8 *)&__osContPifRam;
    for (index = 15; index >= 0; index--)
        ((u32 *)output)[index] = 0;
    __osContPifRam.pifstatus = 1;
    read_format.dummy = 0xff;
    read_format.txsize = 1;
    read_format.rxsize = 4;
    read_format.cmd = 1;
    read_format.button = -1;
    read_format.stick_x = -1;
    read_format.stick_y = -1;
    for (index = 0; index < __osMaxControllers; index++) {
        *(__OSContReadFormat *)output = read_format;
        output += sizeof(read_format);
    }
    *output = 0xfe;
}

