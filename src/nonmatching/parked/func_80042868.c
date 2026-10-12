/* Parked non-matching draft (2026-10-12): asm_diff penalty 260.
 * Structure, scheduling and frame match; only register choices differ
 * (retail keeps zq in a0, i in v1, ratio in f2). Sibling of 800426E8. */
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
    u32 xq = 0;
    u32 zq = 0;
    u32 octant;
    float ratio;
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
    x = (x < zero) ? -x : x;
    z = (z < zero) ? -z : z;
    if (!(z <= x)) {
        ratio = x;
        x = z;
        z = ratio;
    } else {
        octant++;
    }
    octant <<= 1;
    ratio = func_80042A30(x) * z * 256.0f;
    p = D_8007F264;
    map = D_8006EE10;
    i = (s32)ratio;
    frac = ratio - (float)i;
    p += i;
    v = *p++;
    if (frac != 0.0f) {
        step = *p - v;
        v += step * frac;
    }
    map += octant;
    return (s32)(v * (float)map[0]) + map[1];
on_z_axis:
    octant >>= 1;
    return D_8006EE00[octant];
on_x_axis:
    octant >>= 2;
    return D_8006EE08[octant];
}
