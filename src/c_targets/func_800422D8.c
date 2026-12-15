/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

extern float *gSinTablePtr;

/* Quarter-wave sine table interpolation: the low 17 bits of the phase are the
   fraction, bits 17..30 the table index (negative indices walk backwards),
   and the sign bit negates the result. */
float AngleSinLerp(s32 phase) {
    s32 index = phase;
    s32 offset = index & 0x1ffff;
    float fraction = offset;
    float *table = gSinTablePtr;
    u32 sign = index & 0x80000000;
    float base, next;
    index = (index << 1) >> 17;
    fraction *= 0.000007629452738910914f;
    if (sign) {
        if (index >= 0) {
            table += index;
            base = table[0];
            next = table[1];
        } else {
            table -= index;
            base = table[0];
            next = table[-1];
        }
        return (base - next) * fraction - base;
    } else {
        if (index >= 0) {
            table += index;
            base = table[0];
            next = table[1];
        } else {
            table -= index;
            base = table[0];
            next = table[-1];
        }
        return (next - base) * fraction + base;
    }
}
