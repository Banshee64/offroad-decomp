#include "offroad_scheduler_matching.h"

typedef struct {
    u32 ramarray[15];
    u32 pif_status;
} OffroadPifRam;

extern u8 D_80102110;
extern OffroadPifRam D_80094B00;
extern void __osSiGetAccess(void);
extern void __osPackReadData(void);
extern s32 __osSiRawStartDma(s32 direction, void *buffer);
extern void func_800623F0(void *queue, void *message, s32 flags);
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
        func_800623F0(queue, 0, 1);
    }

    for (fill = 0xff, index = 15; index >= 0; index--) {
        ((u32 *)&D_80094B00)[index] = fill;
    }
    D_80094B00.pif_status = 0;
    result = __osSiRawStartDma(0, &D_80094B00);
    D_80102110 = 1;
    __osSiRelAccess();
    return result;
}
