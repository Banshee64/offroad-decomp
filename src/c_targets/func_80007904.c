#include "offroad_scheduler_matching.h"

extern int D_80101F7C;

void func_80007904(void) {
    D_80101F7C = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
