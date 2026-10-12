/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f *D_80095780;
extern Vec3f *D_8009040C;
extern Vec3f *D_8007F87C;
extern s32 func_800426E8(float, float);

/* Heading difference in degrees (wrapped to [-180, 180]) between the
   direction from point word 15 to point word 16 (midpoints of the two point
   lists) and the object's angle at float 38 (2^32 units per turn). */
float func_8001A250(u8 *object)
{
    float d;

    D_8007F87C->x = ((D_80095780[*(s32 *)(object + 0x40)].x + D_8009040C[*(s32 *)(object + 0x40)].x)
                     - (D_80095780[*(s32 *)(object + 0x3C)].x + D_8009040C[*(s32 *)(object + 0x3C)].x)) * 0.5f;
    D_8007F87C->z = ((D_80095780[*(s32 *)(object + 0x40)].z + D_8009040C[*(s32 *)(object + 0x40)].z)
                     - (D_80095780[*(s32 *)(object + 0x3C)].z + D_8009040C[*(s32 *)(object + 0x3C)].z)) * 0.5f;
    d = func_800426E8(D_8007F87C->x, D_8007F87C->z);
    d = (d - *(float *)(object + 0x98)) * 8.38190317e-08f;
    if (d < -180.0f) {
        d += 360.0f;
    }
    if (d > 180.0f) {
        d -= 360.0f;
    }
    return d;
}
