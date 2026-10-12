#include "offroad_scheduler_matching.h"

extern int D_800CF614;

void func_80007894(void) {
    D_800CF614 = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
