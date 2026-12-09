/* kmc-flags: -g */
#include "offroad_types.h"
extern float FloatRecipSafe(float);

/* For four 104-byte records: count flag bit 0 into word 25 and recompute the
   float at +0x40 from the combination of fields below it. */
void WheelReprojectPlane(s32 *record)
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
        scale = FloatRecipSafe(f[11]);
        a = f[13] - f[7];
        a *= f[10];
        b = f[15];
        b -= f[9];
        b *= f[12];
        b += a;
        f[16] = b * scale + f[14];
    }
}
