#include "offroad_scheduler_matching.h"
extern u32 *D_80106000;
extern u8 D_80094960;
extern void func_8004CFA4(u32, u32);
void func_8004D0B4(void)
{
    u32 value = D_80106000[5];
    D_80094960 &= 0xf1;
    func_8004CFA4(4, value);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
