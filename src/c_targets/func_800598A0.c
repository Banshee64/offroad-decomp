#include "offroad_scheduler_matching.h"

extern int D_80084CE8;

int func_800598A0(void) {
    SCHEDULER_RESULT(int, result);
    result = D_80084CE8;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
