/* kmc-flags: -g */
#include "offroad_types.h"
extern void *func_80030A18(s32, void *);
extern void func_8002FDD0(s32, s32, void *);

void func_80030B00(s32 x, s32 y, s32 a, void *b)
{
    func_8002FDD0(x, y, func_80030A18(a, b));
}
