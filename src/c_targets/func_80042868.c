/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_8006EE00[];   /* results on the z axis, by octant >> 1 */
extern s32 D_8006EE08[];   /* results on the x axis, by octant >> 2 */
extern s32 D_8006EE10[];   /* per-octant scale/offset pairs */
extern float D_8007F264[]; /* ratio table */
extern float func_80042A30(float);

/* atan2-like angle of (x, z): octant from the signs, then a linearly
   interpolated table lookup on the min/max magnitude ratio. The interpolating
   sibling of func_800426E8. The retail source works on a local copy `w` of z
   made after the zero initialisers (the copy's place in the insn stream sets
   the prologue order), and reuses `zero` as the swap temporary, the ratio and
   the table value. */
s32 func_80042868(float x, float z)
{
    float zero = 0.0f;
    s32 zq = 0;
    s32 xq = 0;
    float w = z;
    u32 octant;
    float frac;
    float *p;
    s32 *map;

    if (x < zero) {
        xq = 4;
    }
    if (w < zero) {
        zq = 2;
    }
    if (x == zero) {
        octant = zq + xq;
        goto on_z_axis;
    }
    if (w == zero) {
        octant = xq + zq;
        goto on_x_axis;
    }
    octant = xq + zq;
    x = (x < zero) ? -x : x;
    w = (w < zero) ? -w : w;
    if (!(w <= x)) {
        zero = x;
        x = w;
        w = zero;
    } else {
        octant++;
    }
    octant <<= 1;
    zero = func_80042A30(x) * w;
    zero *= 256.0f;
    p = D_8007F264;
    map = D_8006EE10;
    xq = (s32)zero;
    frac = (float)xq;
    frac = zero - frac;
    p += xq;
    zero = *p++;
    if (frac != 0.0f) {
        x = *p - zero;
        x *= frac;
        zero += x;
    }
    map += octant;
    zero *= (float)map[0];
    zq = (s32)zero;
    return zq + map[1];
on_z_axis:
    octant >>= 1;
    return D_8006EE00[octant];
on_x_axis:
    octant >>= 2;
    return D_8006EE08[octant];
}
