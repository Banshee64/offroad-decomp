#include "offroad_scheduler_matching.h"

extern int D_80088390;

void func_8004FBC0(int value) {
    D_80088390 = value;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
