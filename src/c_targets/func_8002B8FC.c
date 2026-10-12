/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80048068(u32 handle);

/* Release the handle in context word 6 (if any), then return to the callback in word 1. */
void func_8002B8FC(void)
{
    u32 handle = D_80106000[6];

    if (handle != 0) {
        func_80048068(handle);
    }
    func_80043EBC(D_80106000[1], -1);
}
