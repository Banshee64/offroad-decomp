/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_800963B8;
extern s32 D_80101F7C;
extern void func_800078D4(void);

/* Store a new value in D_800963B8, zero D_80101F7C, then clear the shared state words. */
void func_800078A4(u32 value)
{
    D_800963B8 = value;
    D_80101F7C = 0;
    func_800078D4();
}
