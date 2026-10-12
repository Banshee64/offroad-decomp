/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_80097158, D_800D5414, D_801001B4, D_8010337C;
extern float func_8004239C(s32, float *);
extern void func_8003E69C(float, float, s32, s32, u32 *, s32);

/* Look up obj[+0x20] with func_8004239C (returns one value, stores a companion in
 * D_800D5414), combine both with the offsets (D_8010337C - obj[+0x14],
 * D_80097158 - obj[+0x1C]) in a rotation-like 2x2 form, and pass the pair on. */
void func_8003E5CC(s32 a0, s32 a1, s32 a2, s32 arg3, u32 *object)
{
    s32 parameter = object[0x20 / 4];
    s32 word4 = object[0x04 / 4];
    float primary = func_8004239C(parameter, &D_800D5414);
    float dz = D_80097158 - ((float *)object)[0x1C / 4];
    float dx = D_8010337C - ((float *)object)[0x14 / 4];
    D_801001B4 = primary;
    func_8003E69C(primary * dz - dx * D_800D5414,
                  0.0f - (dz * D_800D5414 + primary * dx),
                  parameter, arg3, object, word4);
}
