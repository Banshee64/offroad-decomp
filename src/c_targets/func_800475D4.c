/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80081820;
extern void func_800476F8(s32, s32, float, s32 *);

/* Forward a byte-sized second argument and the shared D_80081820 block. */
void func_800475D4(s32 a, u8 b, float c)
{
    func_800476F8(a, b, c, &D_80081820);
}
