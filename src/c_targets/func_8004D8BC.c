#include "offroad_scheduler_matching.h"
extern int func_8005FFF0(void *);
int func_8004D8BC(void *a) {
    SCHEDULER_RESULT(int, result) = func_8005FFF0(a);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
