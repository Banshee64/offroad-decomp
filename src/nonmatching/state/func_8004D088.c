#include "offroad_scheduler_matching.h"
extern u32 *D_80106000;
extern void func_8004CFA4(u32, u32);
void func_8004D088(void)
{
    func_8004CFA4(2, D_80106000[5]);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
