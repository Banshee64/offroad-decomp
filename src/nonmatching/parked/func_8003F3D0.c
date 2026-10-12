/* Parked non-matching draft (2026-10-12): asm_diff penalty 310.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80096990;
extern s32 D_8012C340;
extern float D_8010337C;
extern float D_80097158;
extern void func_8003F5CC(float, float, s32 *, s32, s32, s32 *, s32);
extern void func_8003F464(float, float, s32 *, s32, s32, s32 *, s32);

void func_8003F3D0(float x, float y, s32 *record, s32 d, s32 e)
{
    s32 flags = record[5];

    D_80096990 = d;
    D_8010337C = x;
    D_80097158 = y;
    D_8012C340 = e;
    if (flags & 1) {
        func_8003F5CC(((float *)record)[12] - x, ((float *)record)[14] - y, record, d, e, record, record[21]);
    } else {
        func_8003F464(x, y, record, d, e, record, flags);
    }
}
