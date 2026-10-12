#include "offroad_scheduler_matching.h"

extern void func_80043FF0(void);

void func_80049B1C(void)
{
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
