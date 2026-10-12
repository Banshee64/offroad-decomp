#include "offroad_scheduler_matching.h"

extern int D_80084B24, D_80084B30;

void func_8005738C(void) {
    D_80084B30 = 0;
    D_80084B24 = 1;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
