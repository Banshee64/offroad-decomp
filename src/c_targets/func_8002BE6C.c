/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80101B28;
extern s32 D_800969AC;
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002BEE8(void);

/* Count context word 10 down by D_800969AC; on expiry restore object word 2
   from context word 9, clear word 7 and continue at func_8002BEE8. */
void func_8002BE6C(void)
{
    if (D_80101B28 != 0) {
        u32 *context = D_80106000;
        s32 remaining = context[10] - D_800969AC;

        context[10] = remaining;
        if (remaining <= 0) {
            ((u32 *)context[5])[2] = context[9];
            context[7] = 0;
            func_80043EBC((u32)func_8002BEE8, 0);
            return;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
