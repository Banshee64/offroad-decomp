#include "offroad_scheduler_matching.h"

extern int D_8008B67C;

int func_80051324(void) {
    SCHEDULER_RESULT(int, result);
    result = D_8008B67C;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
