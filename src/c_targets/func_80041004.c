#include "offroad_scheduler_matching.h"

extern void func_8004DFE8(int index, int dramOverride);

void func_80041004(void) {
    func_8004DFE8(4, 0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
