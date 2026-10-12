#include "offroad_scheduler_matching.h"

extern int D_8008DF38;

int func_8005B5BC(void) {
    SCHEDULER_RESULT(int, result);
    result = D_8008DF38;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
