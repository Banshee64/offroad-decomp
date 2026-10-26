/* kmc-flags: -g */
/* Detach the current object, run cleanup, and terminate through the live context. */
#include "offroad_dma_matching.h"
extern u32 *D_80106000,D_8007F96C;
extern void func_8004C658(u32 *),func_80043EBC(u32,s32);
void func_8002F4A4(void)
{
    u32 * context=D_80106000;
    u32 * object=(u32 *)(unsigned long)context[5];
    object[5]&=~D_8007F96C;
    ((u32 *)(unsigned long)context[5])[22]=0;
    func_8004C658((u32 *)(unsigned long)context[5]);
    func_80043EBC(D_80106000[1],-1);
}
