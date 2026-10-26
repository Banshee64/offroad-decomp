/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 D_801067D8[];
extern int func_800605D0(void *, void *, u32);
int func_8004D88C(void *a, u32 b) {
    int result = func_800605D0(D_801067D8, a, b);
    return result;
}
