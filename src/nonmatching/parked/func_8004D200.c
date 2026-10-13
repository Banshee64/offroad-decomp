/* Parked non-matching draft (2026-10-12): asm_diff penalty 1693.
 * Body matches structurally; retail schedules the 0.1 multiply before the
 * prologue stores and loads the 10.0 constant late. */
/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80100130; /* text flags */
extern void func_80030544(s32, s32, s32);

/* Draw `value` as a number at (x, y): below 10 as one digit with text
   flags 5, otherwise the tens (flags 3, one unit left) and then the ones
   (flags 1). Restores the text flags. */
void func_8004D200(float value, s32 x, s32 y)
{
    float scaled = value * 0.1f + 0.01f;
    u32 saved = D_80100130;
    s32 tens;
    s32 n;

    if (value < 10.0f) {
        D_80100130 = 5;
        n = value;
    } else {
        tens = scaled;
        n = value;
        n -= tens * 10;
        D_80100130 = 3;
        func_80030544(x - 1, y, tens);
        D_80100130 = 1;
    }
    func_80030544(x, y, n);
    D_80100130 = saved;
}
