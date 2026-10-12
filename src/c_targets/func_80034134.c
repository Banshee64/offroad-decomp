/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern float D_8006D9A8;   /* text scale */
extern s32 D_800969AC;
extern s32 D_80082734;
extern s32 D_8009615C;
extern s32 D_800D4264;
extern u32 D_80100130;
extern u32 D_80105D80;
extern s32 D_8015E638;
extern s32 D_80105EE0;
extern void *D_80088298;
extern s32 D_800920C0;
extern s32 D_80092940;
extern void func_8002FB10(s32);
extern void func_80030B00(s32, s32, s32, void *);
extern void func_80034524(void);
extern void func_80034388(void);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80033EDC(void);

void func_80034134(void)
{
    s32 t;

    func_8002FB10(1);
    D_8006D9A8 = 1.0f;
    t = D_80106000[6];
    if (t <= 0) {
        D_80106000[7] ^= 1;
        if (D_80106000[5] != 0) {
            D_80106000[6] = 30;
        } else {
            D_80106000[6] = 60;
        }
        func_80043EBC((u32)func_80033EDC, 0);
        return;
    }
    D_80106000[6] = t - D_800969AC;
    if (D_80082734 == 0 && D_8009615C < D_800D4264) {
        D_8006D9A8 = 0.8125f;
        D_80100130 |= D_80105D80;
        func_80030B00(D_8015E638, D_80105EE0, D_800D4264, D_80088298);
        D_8006D9A8 = 1.0f;
        D_80100130 &= ~D_80105D80;
    }
    func_80034524();
    if (D_800920C0 == 0) {
        D_80092940 = 0;
    }
    if (D_80092940 != 0) {
        D_80092940 -= D_800969AC;
        if (D_80092940 < 0) {
            D_80092940 = 0;
        }
        func_80034388();
    }
    func_8002FB10(0);
    func_80043EBC(D_80106000[1], 1);
}
