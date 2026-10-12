/* Parked non-matching draft (2026-10-12): asm_diff penalty 755.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 scale;
    s32 offset;
} OctantMap;

extern s32 D_8006EE00[];      /* results on the z axis, by octant >> 1 */
extern s32 D_8006EE08[];      /* results on the x axis, by octant >> 2 */
extern OctantMap D_8006EE10[]; /* per-octant scale/offset */
extern float D_8007F264[];    /* 257-entry ratio table */
extern float func_80042A30(float);

/* atan2-like angle of (x, z) in 2^32 units per turn: octant from the signs,
   table lookup on min/max magnitude ratio. */
s32 func_800426E8(float x, float z)
{
    float zero = 0.0f;
    u32 zq = 0;
    u32 xq = 0;
    u32 octant;
    float ratio;

    if (x < zero) {
        xq = 4;
    }
    if (z < zero) {
        zq = 2;
    }
    octant = zq + xq;
    if (x == zero) {
        goto on_z_axis;
    }
    x = (x < zero) ? -x : x;
    z = (z < zero) ? -z : z;
    if (z == zero) {
        goto on_x_axis;
    }
    if (!(z <= x)) {
        float t = x;

        x = z;
        z = t;
    } else {
        octant++;
    }
    ratio = func_80042A30(x) * z * 256.0f;
    return (s32)(D_8007F264[(s32)ratio] * (float)D_8006EE10[octant].scale) + D_8006EE10[octant].offset;
on_z_axis:
    octant >>= 1;
    return D_8006EE00[octant];
on_x_axis:
    octant >>= 2;
    return D_8006EE08[octant];
}
