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
