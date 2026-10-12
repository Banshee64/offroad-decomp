/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80036464(void);

/* Retry func_800476BC(context word 7) each frame, accumulating elapsed time
   in word 8, until it yields a handle (kept in word 6). */
void func_80036904(void)
{
    s32 handle = func_800476BC(D_80106000[7]);

    D_80106000[6] = handle;
    if (handle == 0) {
        D_80106000[8] += D_800969AC;
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    func_80043EBC((u32)func_80036464, 0);
}
