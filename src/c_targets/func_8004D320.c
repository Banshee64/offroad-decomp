/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 D_801001D4;
extern s32 D_800969AC;
extern s32 D_800963B0;
extern s32 D_80103A5C;
extern s32 D_8015E62C;
extern s32 D_80105ED8;

/* Animate a 3-frame ping-pong sprite: frame D_801001D4 selects the
   source offsets (x 86 per odd frame, y 82 per frame pair), advancing
   every 6 ticks and reversing direction at the ends. */
void func_8004D320(void)
{
    s32 frame = D_801001D4;
    s32 next;

    D_800963B0 = (frame & 1) * 86;
    D_80103A5C = (frame >> 1) * 82;
    D_8015E62C -= D_800969AC;
    if (D_8015E62C <= 0) {
        D_8015E62C = 6;
        if (D_80105ED8 == 0) {
            next = frame + 1;
            D_801001D4 = next;
            if (next >= 3) {
                D_80105ED8 = 1;
            }
        } else {
            next = frame - 1;
            D_801001D4 = next;
            if (next == 0) {
                D_80105ED8 = 0;
            }
        }
    }
}
