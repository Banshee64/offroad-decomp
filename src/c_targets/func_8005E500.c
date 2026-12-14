#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern u8 D_80102110;
extern OSPifRam D_80094B00; /* __osContPifRam */
extern void __osSiGetAccess(void);
extern void __osPackReadData(void);
extern s32 __osSiRawStartDma(s32 direction, void *buffer);
extern void osRecvMesg(void *queue, void *message, s32 flags);
extern void __osSiRelAccess(void);

/* Submit a controller read, preparing PIF commands only when they changed. */
s32 osContStartReadData(void *queue) {
    s32 result;
    s32 index;
    u32 fill;

    __osSiGetAccess();
    if (D_80102110 != 1) {
        __osPackReadData();
        __osSiRawStartDma(1, &D_80094B00);
        osRecvMesg(queue, 0, 1);
    }

    for (fill = 0xff, index = 15; index >= 0; index--) {
        ((u32 *)&D_80094B00)[index] = fill;
    }
    D_80094B00.pifstatus = 0;
    result = __osSiRawStartDma(0, &D_80094B00);
    D_80102110 = 1;
    __osSiRelAccess();
    return result;
}
