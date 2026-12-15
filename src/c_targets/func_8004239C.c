/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

extern float *gSinTablePtr; /* quarter-wave sine table, 16384 entries */

/* Interpolated quarter-wave lookup, like AngleSinLerp, that also stores the
   companion (mirrored-index) value through `companion`. The low 17 bits of
   the phase are the fraction and bits 16..30 the table index (retail overlaps
   them at bit 16); the sign bit selects the half. Each arm advances `table`
   before re-reading gSinTablePtr for the mirrored entry, so CSE cannot reuse
   the top load (retail reloads it in every arm). */

float AngleSinCosLerp(s32 index, float *companion) {
    float fraction = index & 0x1ffff;
    float *table = gSinTablePtr;
    u32 sign = index & 0x80000000;
    float *reverse;
    float first, next;
    index = (index << 1) >> 17;
    fraction *= 0.000007629452738910914f;
    if (sign) {
        if (index >= 0) {
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[-1];
            next = first - next;
            next = next * fraction - first;
            first = table[0];
            *companion = next;
            next = table[1];
        } else {
            index = -index;
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[1];
            next -= first;
            next = next * fraction + first;
            first = table[0];
            *companion = next;
            next = table[-1];
        }
        return (first - next) * fraction - first;
    } else {
        if (index >= 0) {
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[-1];
            next -= first;
            next = next * fraction + first;
            first = table[0];
            *companion = next;
            next = table[1];
        } else {
            index = -index;
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[1];
            next = first - next;
            next = next * fraction - first;
            first = table[0];
            *companion = next;
            next = table[-1];
        }
        return first + (next - first) * fraction;
    }
}
