/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000;
extern u32 D_8015E638, D_80105EE0, D_80105D80, D_80088298, D_80100130, D_800969AC;
extern char D_800877E8[], D_800877F0[];
extern float D_8006D9A8;
extern void func_8002FB10(s32), func_80030B00(u32, u32, u32, u32), func_8002FDD0(s32, s32, char *), func_80043EBC(u32, s32);

/* While the context timer (word 5) runs, draw the countdown panel and its two
   captions, then count the timer down by the frame delta; always reschedule
   the context callback. */
void func_80033438(void)
{
    if ((s32)D_80106000[5] > 0) {
        func_8002FB10(1);
        D_8006D9A8 = 0.8125f;
        D_80100130 |= D_80105D80;
        func_80030B00(D_8015E638, D_80105EE0, D_80106000[6], D_80088298);
        func_8002FB10(0);
        D_80100130 |= 4;
        D_8006D9A8 = 1.5f;
        func_8002FDD0(366, 114, D_800877E8);
        func_8002FDD0(366, 166, D_800877F0);
        D_80100130 &= ~4;
        D_8006D9A8 = 1.0f;
        D_80106000[5] -= D_800969AC;
        if ((s32)D_80106000[5] < 0)
            D_80106000[5] = 0;
    }
    func_80043EBC(D_80106000[1], 1);
}
