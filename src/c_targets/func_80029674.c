/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8012C490;
extern float func_80046888(void);
extern void func_80043FF0(void);

void func_80029674(void)
{
    D_8012C490 = (s32)((func_80046888() * 0.33f + 1.0f) * 96.0f);
    func_80043FF0();
}
