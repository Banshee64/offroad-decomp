#include "offroad_dma_matching.h"
extern u32 D_8010227C[], D_801067C4[], D_8007F974;
extern u32 *D_80105F18[];
extern void func_80043FF0(void);
void func_8004CFA4(u32 mode, u32 index)
{
    if (D_8010227C[index] == mode) D_801067C4[index] = 0;
    else D_801067C4[index] = 1;
    D_8010227C[index] = mode;
    D_80105F18[index][5] &= ~D_8007F974;
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
