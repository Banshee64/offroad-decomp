/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_80096A34;
extern u16 D_80102208;
extern u32 *D_8006E9E8[];
extern u32 D_8006EAC8[];
extern u32 D_801EC758[], D_801EC7AC[];
extern s32 func_8003BD1C(u32 *, u32 *, u32, u32 *);
extern u32 *func_80044510(u32);
extern u32 *func_8003BE78(u32 *, u32 *, u32 *, s32, u32);
/* Successful creation returns the variant table, not the allocated object. */
u32 *func_8003BAE8(u32 *model, u32 slot)
{
    u32 offset = slot * 104 + 280;
    u32 *part = (u32 *)((u8 *)model + offset);
    u32 *owner;
    u32 *variants;
    u32 *object;

    if (!(part[0] & 0xC0000000)) {
        return 0;
    }
    owner = (u32 *)(unsigned long)model[4];
    if ((model[0] & 2) && part[18] == 9) {
        if (!func_8003BD1C(model, owner, slot, D_801EC758)) {
            return 0;
        }
        if (!func_8003BD1C(model, owner, slot, D_801EC7AC)) {
            return 0;
        }
    }
    if ((s32)D_80096A34 >= 90) {
        return 0;
    }
    variants = D_8006E9E8[part[18]];
    if (variants) {
        object = func_80044510(variants[D_80102208 & 3]);
        if (object) {
            func_8003BE78(object, model, owner, slot, D_8006EAC8[part[18]]);
        } else {
            variants = 0;
        }
    }
    return variants;
}
