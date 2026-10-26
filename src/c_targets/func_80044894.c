/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 D_8007F970;
extern u32 func_800041AC(u32 *, u32);
extern void func_800448E8(u32 *);
void func_80044894(u32 *object)
{
    if (object[5] & D_8007F970) {
        u32 value = object[21];
        object[22] = func_800041AC(object, value);
    }
    func_800448E8(object);
}
