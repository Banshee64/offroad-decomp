/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8006E658, D_80103B78, D_80097088, D_8006EA20[], D_8006EA58[], D_8007F9B0;
extern u32 *func_8003BDAC(u32 *, u32 *, u32);
extern void func_800448E8(u32 *);
extern float func_8004239C(s32, float *);
u32 *func_8003BE78(u32 *object, u32 *model, u32 *owner, s32 slot, u32 flags)
{
    u32 offset = slot * 104 + 280;
    u32 *part = (u32 *)((u8 *)model + offset);
    u32 *entry = func_8003BDAC(object, owner, flags);
    u32 mode;

    object[18] = D_8006E658;
    {
        u32 index = part[18];
        u32 palette = D_80103B78;
        u32 image = D_80097088;
        u32 base = D_8006EA20[index];

        object[20] = palette;
        object[19] = image + base;
    }
    mode = D_8006EA58[part[18]];
    object[23] = mode;
    if (mode != 255) {
        object[23] = mode | 0x60000000;
    }
    entry[2] = (u32)(unsigned long)part;
    entry[3] = 0;
    entry[4] = 0;
    entry[5] = 0;
    entry[9] = 0;
    if (owner[5] & D_8007F9B0) {
        object[6] |= 4;
        func_800448E8(object);
    } else {
        u32 offset = slot * 20 + 128;

        object[4] = (u32)(unsigned long)owner + offset;
    }
    ((float *)entry)[6] = func_8004239C(model[62], &((float *)entry)[8]);
    if (object[6] & 1) {
        ((float *)entry)[6] *= -10.56f;
        ((float *)entry)[8] *= -10.56f;
        entry[7] = 0;
    } else if (object[6] & 2) {
        ((float *)entry)[6] *= -28.8f;
        ((float *)entry)[8] *= -28.8f;
        ((float *)entry)[7] = 5.94f;
    } else {
        ((float *)entry)[6] *= -28.8f;
        ((float *)entry)[8] *= -28.8f;
        ((float *)entry)[7] = 9.68f;
    }
    return entry;
}
