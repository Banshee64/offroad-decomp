#include "offroad_scheduler_matching.h"

extern int D_800839A0, D_800839A4;

void func_8004DFD0(int first, int second) {
    D_800839A4 = first;
    D_800839A0 = second;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
