/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f *D_80095780;
extern Vec3f *D_8009040C;
extern Vec3f *D_8007F87C;
extern s32 func_80042868(float, float);
extern float func_8004239C(s32, float *);

void func_80003DF0(u8 *object)
{
    s32 index = *(s32 *)(object + 0x40) + 3;

    D_8007F87C->x = (D_80095780[index].x + D_8009040C[index].x) * 0.5f - *(float *)(object + 0x70);
    D_8007F87C->z = (D_80095780[index].z + D_8009040C[index].z) * 0.5f - *(float *)(object + 0x78);
    *(float *)(object + 0x7C) = func_8004239C(func_80042868(D_8007F87C->x, D_8007F87C->z), (float *)(object + 0x84)) * 31.288889f;
    *(float *)(object + 0x84) *= 31.288889f;
}
