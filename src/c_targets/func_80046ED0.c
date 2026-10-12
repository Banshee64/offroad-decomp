#include "offroad_scheduler_matching.h"

extern int D_80090428;

void func_80046ED0(int value) {
    D_80090428 = value;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
