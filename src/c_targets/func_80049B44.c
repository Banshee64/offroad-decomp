#include "offroad_scheduler_matching.h"

extern void func_80049B84(s32 mode);

void func_80049B44(void)
{
    func_80049B84(0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
