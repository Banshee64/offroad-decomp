/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[];
extern int func_8005FE40(void *, void *, u32);
int PakInit(void *a, u32 b) {
    int result = func_8005FE40(gSiQueue, a, b);
    return result;
}
