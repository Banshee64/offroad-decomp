#include "offroad_scheduler_matching.h"
extern int func_8005F540(void *, u32, int, int, int, void *);
int func_8004D8DC(void *a, u32 *b, void *c) {
    SCHEDULER_RESULT(int, result) = func_8005F540(a, *b, 0, 0, 0x800, c);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
