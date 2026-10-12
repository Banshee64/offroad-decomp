#include "offroad_scheduler_matching.h"

extern s32 D_80084A88;

s32 func_80051544(void)
{
    SCHEDULER_RESULT(s32, value);

    value = D_80084A88;
    SCHEDULER_RETURN_BARRIER(value);
    return value;
}
SCHEDULER_RETURN_TAIL();
