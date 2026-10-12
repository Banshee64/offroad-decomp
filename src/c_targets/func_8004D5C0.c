#include "offroad_scheduler_matching.h"
extern int func_8005FBA0(void *, u16, u32, u8 *, u8 *, int *);
int func_8004D5C0(void *a, u32 b, u32 c, u8 *d, u8 *e, int *f) {
    SCHEDULER_RESULT(int, result) = func_8005FBA0(a, (u16)b, c, d, e, f);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
