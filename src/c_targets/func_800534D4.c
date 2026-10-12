#include "offroad_scheduler_matching.h"

extern u8 D_80084CE4;

s32 func_800534D4(void)
{
    SCHEDULER_RESULT(s32, value);

    value = D_80084CE4;
    SCHEDULER_RETURN_BARRIER(value);
    return value;
}
SCHEDULER_RETURN_TAIL();
