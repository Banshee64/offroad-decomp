#include "offroad_scheduler_matching.h"

extern void func_80046ED0(s32 value);

/* Initialize the runtime parameter to its default value. */
void func_80046EB0(void) {
    func_80046ED0(0x20);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
