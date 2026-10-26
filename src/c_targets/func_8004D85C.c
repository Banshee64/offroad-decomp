/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 D_801067D8[];
extern int func_8005FE40(void *, void *, u32);
int func_8004D85C(void *a, u32 b) {
    int result = func_8005FE40(D_801067D8, a, b);
    return result;
}
