#include "offroad_scheduler_matching.h"

typedef struct {
    u32 ramarray[15];
    u32 pif_status;
} OffroadPifRam;

extern u8 D_80102110;
extern OffroadPifRam D_80094B00;
extern void func_800665A4(void);
extern void func_8005E64C(void);
extern s32 func_80066490(s32 direction, void *buffer);
extern void func_800623F0(void *queue, void *message, s32 flags);
extern void func_80066610(void);

/* Submit a controller read, preparing PIF commands only when they changed. */
s32 osContStartReadData(void *queue) {
    s32 result;
    s32 index;
    u32 fill;

    func_800665A4();
    if (D_80102110 != 1) {
        func_8005E64C();
        func_80066490(1, &D_80094B00);
        func_800623F0(queue, 0, 1);
    }

    for (fill = 0xff, index = 15; index >= 0; index--) {
        ((u32 *)&D_80094B00)[index] = fill;
    }
    D_80094B00.pif_status = 0;
    result = func_80066490(0, &D_80094B00);
    D_80102110 = 1;
    func_80066610();
    return result;
}
