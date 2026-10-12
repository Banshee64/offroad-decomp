/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_800CF614;
extern float D_8006CF40;
extern float D_80103A1C;
extern u32 D_80096300; /* hundredths */
extern u32 D_800962FC; /* seconds */
extern u32 D_800962F8; /* minutes */
extern s32 D_80101F7C;
extern s32 D_800963B8;

/* Advance the clock by one or two hundredths (fractional carry in
   D_80103A1C), rolling over into seconds and minutes. */
void func_80007930(void)
{
    if (D_800CF614 != 0) {
        float fraction = D_8006CF40 + D_80103A1C;
        s32 step = 1;
        u32 *hundredths;
        u32 *seconds;
        u32 total;
        u32 count;

        if (fraction >= 1.0f) {
            step = 2;
            fraction -= 1.0f;
        }
        D_80103A1C = fraction;
        hundredths = &D_80096300;
        total = *hundredths;
        total += step;
        if (total < 100) {
            *hundredths = total;
            return;
        }
        if (D_80101F7C != 0 && D_800963B8 != 0) {
            D_800963B8--;
        }
        seconds = &D_800962FC;
        count = *seconds;
        count++;
        if (count >= 60) {
            count = 0;
            D_800962F8++;
        }
        *seconds = count;
        total -= 100;
        D_80096300 = total;
    }
}
