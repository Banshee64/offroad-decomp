/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *D_80106000; /* current scheduler context */
extern u8 *gSoundSlotsPtr;
extern OffroadSchedulerItem *func_8004424C(void *entry);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002AB20(void);
extern void func_8002B8FC(void);

/* Wait while the handle in context word 6 is a 0x57 record and a
   func_8002AB20 task still exists; then continue at func_8002B8FC. */
void func_8002B860(void)
{
    u32 handle = D_80106000[6];

    if (handle != 0) {
        if (*(s16 *)(gSoundSlotsPtr + handle * 16 + 2) != 0x57) {
            func_80043EBC(D_80106000[1], -1);
            return;
        }
    } else {
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    if (func_8004424C(func_8002AB20) == 0) {
        func_80043EBC((u32)func_8002B8FC, 0);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
