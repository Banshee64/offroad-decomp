/* Parked non-matching draft (2026-10-12): asm_diff penalty 1930, size differs.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern float *D_80100100;
extern float D_8007F94C;

/* Transform the object's position (floats 12..14) by the 3x4 matrix at
   D_80100100 + 0xC, scale, and store the squared length, signed by the third
   row, as an int in object word 10 + slot. */
void func_8004CCA4(u32 *object, s32 slot)
{
    float *m = D_80100100;
    float px = ((float *)object)[12];
    float py = ((float *)object)[13];
    float pz = ((float *)object)[14];
    float a = px * m[3] + py * m[4] + pz * m[5] + m[6];
    float b = px * m[11] + py * m[12] + pz * m[13] + m[14];
    float c = px * m[7] + py * m[8] + pz * m[9] + m[10];
    float sign;
    float sum;

    sum = (b * D_8007F94C) * (b * D_8007F94C) + (a * D_8007F94C) * (a * D_8007F94C)
        + (c * D_8007F94C) * (c * D_8007F94C);
    sign = 1.0f;
    if (b < 0.0f) {
        sign = -1.0f;
    }
    object[slot + 10] = (s32)(sum * sign);
}
