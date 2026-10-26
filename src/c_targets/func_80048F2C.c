/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8006DA10;
extern float *D_80105F18[];
extern u32 *D_80096A48[], *D_8015E5CC;
extern s32 D_80105978[];
extern s32 func_8004904C(u32 *, s32, s32);
extern void func_80048A50(u32 *, s32, s32);
extern void func_80048B88(void), func_80048C14(void);

/* Settles each player record on its window (retrying until the selector stops),
   then refreshes every player window. */
void func_80048F2C(void)
{
    s32 i;
    s32 result;

    for (i = 0; i < D_8006DA10; i++) {
        do {
            result = func_8004904C(D_80096A48[i], D_80105F18[i][12], D_80105F18[i][14]);
            D_80096A48[i] = D_8015E5CC;
        } while (result);
    }
    for (i = 0; i < D_8006DA10; i++) {
        func_80048A50(D_80096A48[i], i, D_80105978[i]);
    }
    func_80048B88();
    func_80048C14();
}
