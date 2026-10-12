#include "offroad_scheduler_matching.h"
extern u8 D_801067D8[];
extern int func_8005FE40(void *, void *, u32);
int func_8004D85C(void *a, u32 b) {
    SCHEDULER_RESULT(int, result) = func_8005FE40(D_801067D8, a, b);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
