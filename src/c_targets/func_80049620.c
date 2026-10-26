/* kmc-flags: -g */
#include "offroad_types.h"
/* Settle a flagged object: snap or rescale its position words, then clear its pending bits. */
extern u32 D_80101F90[], D_80100200[];
extern u32 D_8007F970, D_8007F9AC, D_8007F96C;
extern float func_8004239C(s32, float *);
extern u32 func_8002837C(float *);
extern void func_80004278(u32 *);
void func_80049620(u32 *object)
{
    u32 index = ((u16 *)object)[14];
    float first, second;
    float scale;
    u32 bit;
    bit = index & 31;
    if (D_80101F90[index >> 5] & (1 << bit)) {
        if (!(object[5] & 4)) {
            second = func_8004239C(object[16] - D_80100200[index], &first);
            scale = 1073741824.0f;
            first *= scale;
            object[15] -= func_8002837C(&first);
            second *= scale;
            object[17] -= func_8002837C(&second);
        } else {
            object[16] = D_80100200[index];
            object[15] += 0xC0000000U;
        }
        if (object[5] & D_8007F970) func_80004278(object);
        object[22] = 0;
        object[5] &= ~D_8007F9AC;
        object[5] &= ~D_8007F96C;
    }
}
