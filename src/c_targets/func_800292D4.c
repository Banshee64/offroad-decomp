/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern float func_80046888(void);
extern s32 func_800468D8(s32);
extern void func_80028F34(u32, u32 *);

void func_800292D4(void)
{
    u32 *context = D_80106000;
    u32 object = context[5];

    context[6] = (s32)((float)func_800468D8(0x960) + 32000.0f);
    context[11] = (s32)((func_80046888() * 0.1f + 1.0f) * 22.0f);
    func_80028F34(object, context);
}
