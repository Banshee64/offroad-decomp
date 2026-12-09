/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *D_80106000; /* current scheduler context */
extern u8 *gSoundSlotsPtr;
extern void func_80043EBC(u32 callback, s32 delay);

/* Keep the handle in context word 5 only while its record id (s16 at +2 of a
   16-byte entry) is 0x1B3; otherwise (re)create it, then resume word 1. */
void func_80037988(void)
{
    u32 handle = D_80106000[5];

    if (handle != 0 && *(s16 *)(gSoundSlotsPtr + handle * 16 + 2) != 0x1B3) {
        D_80106000[5] = 0;
    }
    if (D_80106000[5] == 0) {
        D_80106000[5] = SoundPlayScaled(0x1B3, 0xB0, 1.0f);
    }
    func_80043EBC(D_80106000[1], 1);
}
