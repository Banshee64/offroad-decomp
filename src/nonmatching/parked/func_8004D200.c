/* Parked non-matching draft (2026-10-12): asm_diff penalty 1693.
 * Body matches structurally; retail schedules the 0.1 multiply before the
 * prologue stores and loads the 10.0 constant late.
 * 2026-10-22 (pass 29): kscore 33 -> 28 with scaled = value * 0.1f;
 * saved = D_80100130; scaled += 0.01f; as separate statements. Left: retail
 * loads each float constant just before its use (all in f0); it copies x
 * into a0 in the first block (the else path computes x - 1 from a0, the
 * then path reaches the shared final call with it); and the digit for the
 * final call goes through v1 in both paths. */
/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80100130; /* text flags */
extern void func_80030544(s32, s32, s32);

/* Draw `value` as a number at (x, y): below 10 as one digit with text
   flags 5, otherwise the tens (flags 3, one unit left) and then the ones
   (flags 1). Restores the text flags. */
void func_8004D200(float value, s32 x, s32 y)
{
    float scaled;
    u32 saved;
    s32 tens;
    s32 n;

    scaled = value * 0.1f;
    saved = D_80100130;
    scaled += 0.01f;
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
