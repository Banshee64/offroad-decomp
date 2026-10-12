/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_80097158, D_800D5414, D_801001B4, D_8010337C;
extern float func_8004239C(s32, float *);
extern void func_8003F078(float, float, s32, s32, s32, u32 *, s32);

/* Sibling of func_8003E5CC with one extra pass-through argument: same
 * func_8004239C lookup and rotation-like combination, forwarded to func_8003F078. */
void func_8003EF98(s32 a0, s32 a1, s32 a2, s32 arg3, s32 arg4, u32 *object)
{
    s32 parameter = object[0x20 / 4];
    s32 word4 = object[0x04 / 4];
    float primary = func_8004239C(parameter, &D_800D5414);
    float dz = D_80097158 - ((float *)object)[0x1C / 4];
    float dx = D_8010337C - ((float *)object)[0x14 / 4];
    D_801001B4 = primary;
    func_8003F078(primary * dz - dx * D_800D5414,
                  0.0f - (dz * D_800D5414 + primary * dx),
                  parameter, arg3, arg4, object, word4);
}
