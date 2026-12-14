/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gAtanAxisZ[];      /* results on the z axis, by octant >> 1 */
extern s32 gAtanAxisX[];      /* results on the x axis, by octant >> 2 */
extern s32 gAtanOctants[];      /* per-octant scale/offset pairs */
extern float gAtanTable[];    /* 257-entry ratio table */
extern float FloatRecipSafe(float);

/* atan2-like angle of (x, z) in 2^32 units per turn: octant from the signs,
   table lookup on min/max magnitude ratio. The retail source reuses `zero`
   as the swap temporary and the ratio, and zq/xq as integer temporaries. */
s32 AngleAtan2(float x, float z)
{
    float zero = 0.0f;
    s32 zq = 0;
    s32 xq = 0;
    u32 octant;
    float step;
    s32 *map;

    if (x < zero) {
        xq = 4;
    }
    if (z < zero) {
        zq = 2;
    }
    octant = zq + xq;
    if (x == zero) {
        goto on_z_axis; /* retail block order: axis cases after the main return */
    }
    step = (x < zero) ? -x : x;
    x = step;
    step = (z < zero) ? -z : z;
    z = step;
    if (z == zero) {
        goto on_x_axis;
    }
    if (!(z <= x)) {
        zero = x;
        x = z;
        z = zero;
    } else {
        octant++;
    }
    zero = FloatRecipSafe(x);
    zero *= z;
    zero *= 256.0f;
    map = gAtanOctants;
    zq = (s32)zero;
    zero = gAtanTable[zq];
    map += octant * 2;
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
