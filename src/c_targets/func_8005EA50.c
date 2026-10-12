#include "offroad_scheduler_matching.h"

extern u8 D_800970E4;
extern u8 D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);

/* Set the active controller channel count and invalidate the PIF command cache. */
s32 func_8005EA50(u8 channels) {
    s32 result;

    result = 0;
    func_800665A4();
    if (channels > 4) {
        D_800970E4 = 4;
    } else {
        D_800970E4 = channels;
    }
    D_80102110 = 0xfe;
    func_80066610();
    return result;
}
