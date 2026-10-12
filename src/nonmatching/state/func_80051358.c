#include "offroad_scheduler_matching.h"

extern int D_80084A78;

int func_80051358(void) {
    register int value __asm__("$14");
    SCHEDULER_RESULT(int, result);
    value = D_80084A78;
    result = 1;
    if (value) {
        __asm__ volatile("" : "=r"(result) : "0"(result));
        SCHEDULER_RETURN_BARRIER(result);
        return result;
    }
    result = 0;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
