#include "offroad_scheduler_matching.h"

/* Retained as a standalone no-op stack wrapper in the retail image. */
void func_80043BF8(void) {
    s32 local[3];
    __asm__ volatile("" : : "r"(&local));
#ifndef OFFROAD_HOST_TEST
    SCHEDULER_VOID_RETURN_BARRIER();
#endif
}
SCHEDULER_RETURN_TAIL();
