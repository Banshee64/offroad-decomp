/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_800033D0(void);

void func_8000334C(s32 *object)
{
    float *f = (float *)object;

    if (object[11] != 1) {
        object[0] |= 0x400;
    }
    object[11] = 1;
    object[9] = 0;
    f[10] = 1.0f;
    if (f[23] < 0.5f) {
        f[8] = 1.0f;
    } else {
        f[8] = -1.0f;
    }
    object[12] = 140;
    object[6] = (s32)func_800033D0;
}
