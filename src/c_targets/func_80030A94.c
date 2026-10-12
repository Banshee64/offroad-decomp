#include "offroad_dma_matching.h"
extern char D_80087584[];
extern u32 D_801033E0;
extern char *func_80030A18(s32, char *);
extern void func_8002FDD0(s32, s32, char *);
void func_80030A94(s32 x, s32 y, s32 value)
{
    char *text = func_80030A18(value, D_80087584);
    text[-1] = '$';
    D_801033E0 = 0x40;
    func_8002FDD0(x, y, text - 1);
    D_801033E0 = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
