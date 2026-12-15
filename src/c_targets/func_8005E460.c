#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"
#include "offroad_os.h"

extern u8 D_80102110;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);

/* Submit a controller-status query, first flushing any pending PIF command. */
s32 osContStartQuery(OSMesgQueue *queue) {
    s32 result;

    __osSiGetAccess();
    if (D_80102110 != 0) {
        __osPackRequestData(0);
        __osSiRawStartDma(1, &D_80094B00);
        osRecvMesg(queue, 0, 1);
    }
    result = __osSiRawStartDma(0, &D_80094B00);
    D_80102110 = 0;
    __osSiRelAccess();
    return result;
}
