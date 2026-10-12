/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80096990;
extern s32 D_8012C340;
extern void func_8003FE94(s32, s32, s32 *, s32, s32, s32);

void func_8003FE58(s32 a, s32 b, s32 *record, s32 d, s32 e)
{
    s32 value = record[5];

    D_80096990 = d;
    D_8012C340 = e;
    func_8003FE94(a, b, record, d, e, value);
}
