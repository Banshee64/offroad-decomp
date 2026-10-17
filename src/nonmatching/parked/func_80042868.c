/* Parked non-matching draft (2026-10-16): asm_diff 130 (from 260). Sibling
 * of the matched func_800426E8, using the same reuse of `zero` (swap
 * temporary, ratio) and zq/xq (integer temporaries). Left: the param copy
 * of z (sdc1/mov.s $f20) is scheduled two slots early, and the
 * interpolation step `x = *p; x -= v` loads into $f12 where retail loads
 * into $f0 and subtracts into $f12 (writing `x = *p - v` gives the load
 * but pushes the abs temporary `step` off $f0, because x then prefers $f0). */
/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_8006EE00[];   /* results on the z axis, by octant >> 1 */
extern s32 D_8006EE08[];   /* results on the x axis, by octant >> 2 */
extern s32 D_8006EE10[];   /* per-octant scale/offset pairs */
extern float D_8007F264[]; /* ratio table */
extern float func_80042A30(float);

/* atan2-like angle of (x, z): octant from the signs, then a linearly
   interpolated table lookup on the min/max magnitude ratio. */
s32 func_80042868(float x, float z)
{
    float zero = 0.0f;
    s32 zq = 0;
    s32 xq = 0;
    u32 octant;
    s32 i;
    float frac;
    float *p;
    s32 *map;
    float v;
    float step;

    if (x < zero) {
        xq = 4;
    }
    if (z < zero) {
        zq = 2;
    }
    if (x == zero) {
        octant = zq + xq;
        goto on_z_axis;
    }
    if (z == zero) {
        octant = xq + zq;
        goto on_x_axis;
    }
    octant = xq + zq;
    step = (x < zero) ? -x : x;
    x = step;
    step = (z < zero) ? -z : z;
    z = step;
    if (!(z <= x)) {
        zero = x;
        x = z;
        z = zero;
    } else {
        octant++;
    }
    octant <<= 1;
    zero = func_80042A30(x) * z;
    zero *= 256.0f;
    p = D_8007F264;
    map = D_8006EE10;
    xq = (s32)zero;
    frac = (float)xq;
    frac = zero - frac;
    p += xq;
    v = *p++;
    if (frac != 0.0f) {
        x = *p;
        x -= v;
        x *= frac;
        v += x;
    }
    map += octant;
    v *= (float)map[0];
    zq = (s32)v;
    return zq + map[1];
on_z_axis:
    octant >>= 1;
    return D_8006EE00[octant];
on_x_axis:
    octant >>= 2;
    return D_8006EE08[octant];
}
