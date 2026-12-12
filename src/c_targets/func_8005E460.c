#include "offroad_scheduler_matching.h"

extern u8 D_80102110;
extern u8 D_80094B00[];
extern void func_800665A4(void);
extern void func_8005E994(s32 value);
extern s32 func_80066490(s32 direction, void *buffer);
extern void func_800623F0(void *queue, void *message, s32 flags);
extern void func_80066610(void);

/* Submit a controller-status query, first flushing any pending PIF command. */
s32 osContStartQuery(void *queue) {
    s32 result;

    func_800665A4();
    if (D_80102110 != 0) {
        func_8005E994(0);
        func_80066490(1, D_80094B00);
        func_800623F0(queue, 0, 1);
    }
    result = func_80066490(0, D_80094B00);
    D_80102110 = 0;
    func_80066610();
    return result;
}
