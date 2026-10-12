#include "offroad_scheduler_matching.h"
extern s32 D_8008DF38;

s32 func_8005B5CC(s32 index)
{
    SCHEDULER_RESULT(s32, result);
#ifdef OFFROAD_HOST_TEST
    s32 limit;
#else
    register s32 limit __asm__("$14");
#endif
    if (index < 0) {
        result = 0;
    } else {
        limit = D_8008DF38;
        result = 1;
        if (index >= limit) result = 0;
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
