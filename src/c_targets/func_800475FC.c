/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8006DA10;
extern s32 D_80081810;
extern s32 D_80081818;
extern s32 D_80081820;
extern void func_800476F8(s32, s32, float, s32 *);

/* Forward to func_800476F8 with one of three parameter blocks. */
void func_800475FC(s32 a, u8 b, float c, s32 mode)
{
    s32 *block;

    if (D_8006DA10 == 1) {
        block = &D_80081820;
    } else {
        block = &D_80081810;
        if (mode == 1) {
            block = &D_80081818;
        }
    }
    func_800476F8(a, b, c, block);
}
