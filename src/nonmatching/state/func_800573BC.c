#include "offroad_scheduler_matching.h"

extern int D_8008B6B0[2];

void func_800573BC(int value) {
    D_8008B6B0[0] = value;
    D_8008B6B0[1] = value;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
