/* kmc-flags: -g */
/* Advance the signed channel level by four, clamp, and dispatch the live continuation. */
#include "offroad_types.h"
extern s16 *D_80081830;
extern s32 D_800D5924;
extern u32 *D_80106000;
extern void func_80046EE0(u32, s32), func_80043EBC(u32, s32);

void func_8002F42C(void)
{
    s32 current = D_80081830[0];
    s32 limit = D_800D5924;
    s32 value;

    if (current >= limit) {
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    value = current + 4;
    if (limit < value) value = limit;
    func_80046EE0(0, value);
    func_80043EBC(D_80106000[1], 1);
}
