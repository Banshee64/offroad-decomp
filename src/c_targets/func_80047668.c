/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80081820;
extern void func_800476F8(s32, s32, float, s32 *);

/* Forward with 255, 1.0f and the shared D_80081820 block. */
void func_80047668(s32 a)
{
    func_800476F8(a, 255, 1.0f, &D_80081820);
}
