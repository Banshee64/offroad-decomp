#include "offroad_scheduler_matching.h"

extern int D_800CF614, D_80101F7C;

void func_80007914(void) {
    D_80101F7C = 1;
    D_800CF614 = 1;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
