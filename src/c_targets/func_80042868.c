/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gAtanAxisZ[];   /* results on the z axis, by octant >> 1 */
extern s32 gAtanAxisX[];   /* results on the x axis, by octant >> 2 */
extern s32 gAtanOctants[];   /* per-octant scale/offset pairs */
extern float gAtanTable[]; /* ratio table */
extern float FloatRecipSafe(float);

/* atan2-like angle of (x, z): octant from the signs, then a linearly
   interpolated table lookup on the min/max magnitude ratio. The interpolating
   sibling of AngleAtan2. The retail source works on a local copy `zCopy` of z
   made after the zero initialisers (the copy's place in the insn stream sets
   the prologue order), and reuses `zero` as the swap temporary, the ratio and
   the table value. */
s32 AngleAtan2Lerp(float x, float z)
{
    float zero = 0.0f;
    s32 zq = 0;
    s32 xq = 0;
    float zCopy = z;
    u32 octant;
    float frac;
    float *entry;
    s32 *map;

    if (x < zero) {
        xq = 4;
    }
    if (zCopy < zero) {
        zq = 2;
    }
    if (x == zero) {
        octant = zq + xq;
        goto on_z_axis; /* retail block order: axis cases after the main return */
    }
    if (zCopy == zero) {
        octant = xq + zq;
        goto on_x_axis;
    }
    octant = xq + zq;
    x = (x < zero) ? -x : x;
    zCopy = (zCopy < zero) ? -zCopy : zCopy;
    if (!(zCopy <= x)) {
        zero = x;
        x = zCopy;
        zCopy = zero;
    } else {
        octant++;
    }
    octant <<= 1;
    zero = FloatRecipSafe(x) * zCopy;
    zero *= 256.0f;
    entry = gAtanTable;
    map = gAtanOctants;
    xq = (s32)zero;
    frac = (float)xq;
    frac = zero - frac;
    entry += xq;
    zero = *entry++;
    if (frac != 0.0f) {
        x = *entry - zero;
        x *= frac;
        zero += x;
    }
    map += octant;
    zero *= (float)map[0];
    zq = (s32)zero;
    return zq + map[1];
on_z_axis:
    octant >>= 1;
    return gAtanAxisZ[octant];
on_x_axis:
    octant >>= 2;
    return gAtanAxisX[octant];
}
