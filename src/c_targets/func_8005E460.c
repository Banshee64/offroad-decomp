#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"

extern u8 D_80102110;
extern u8 D_80094B00[];
extern void __osSiGetAccess(void);
extern void __osPackRequestData(s32 value);
extern s32 __osSiRawStartDma(s32 direction, void *buffer);
extern void osRecvMesg(void *queue, void *message, s32 flags);
extern void __osSiRelAccess(void);

/* Submit a controller-status query, first flushing any pending PIF command. */
s32 osContStartQuery(void *queue) {
    s32 result;

    __osSiGetAccess();
    if (D_80102110 != 0) {
        __osPackRequestData(0);
        __osSiRawStartDma(1, D_80094B00);
        osRecvMesg(queue, 0, 1);
    }
    result = __osSiRawStartDma(0, D_80094B00);
    D_80102110 = 0;
    __osSiRelAccess();
    return result;
}
