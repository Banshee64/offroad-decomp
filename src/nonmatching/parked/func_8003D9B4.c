/* Parked non-matching draft (2026-10-12): asm_diff penalty 95.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern float func_80042A30(float);

/* For four 104-byte records: count flag bit 0 into word 25 and recompute the
   float at +0x40 from the combination of fields below it. */
void func_8003D9B4(s32 *record)
{
    s32 i;

    for (i = 0; i < 4; i++, record += 26) {
        float *f = (float *)record;
        float scale;
        float b;
        float a;
        s32 bit = record[0];

        bit &= 1;
        if (bit) {
            bit = 1;
        }
        record[25] += bit;
        scale = func_80042A30(f[11]);
        a = (f[13] - f[7]) * f[10];
        b = (f[15] - f[9]) * f[12];
        a = b + a;
        f[16] = a * scale + f[14];
    }
}
