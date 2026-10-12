#include "offroad_scheduler_matching.h"

extern u32 D_80102238;

/* Advance the shared frame identifier. */
void func_8004671C(void)
{
    D_80102238++;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
