#include "offroad_scheduler_matching.h"
extern u32 *D_8007F870;
extern void func_8004C954(u32 *, u32, u32);

void func_8004CAC8(u32 id, u32 mask)
{
    func_8004C954(D_8007F870, id, mask);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
