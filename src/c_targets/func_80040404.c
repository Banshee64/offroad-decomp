/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 D_8015E5D4, D_8009714C;
extern void func_80040554(u32, u32);
void func_80040404(u32 argument)
{
    u32 mode = D_8015E5D4;
    D_8009714C = 28;
    func_80040554(argument, mode);
}
