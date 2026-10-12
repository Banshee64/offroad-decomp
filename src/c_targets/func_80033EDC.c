/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern float D_8006D9A8; /* text scale */
extern u32 D_80100130;   /* text flags */
extern u8 D_80094960;
extern s32 D_80082734;
extern s32 D_8009615C;
extern s32 D_800D4264;
extern u32 D_800963B4;
extern u32 D_801021B8;
extern u32 D_80105D80;
extern u32 D_8015E638;
extern u32 D_80105EE0;
extern u32 D_80088298;
extern s32 D_80101B08;
extern s32 D_800920C0;
extern s32 D_80092940;
extern char D_80087704[];
extern char D_80087710[];
extern void func_8002FB10(s32);
extern s32 func_800476BC(s32);
extern void func_800342E4(char *, s32, u32, u32, u32);
extern void func_80030B00(u32, u32, u32, u32);
extern void func_80034524(void);
extern void func_80034388(void);
extern void func_80034134(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* HUD task: counts down context word 6 and then hands over to
   func_80034134 (re-arming the count at 30 and clearing bit 0 of
   D_80094960). While running, either shows the D_80087704 message (sound
   1209 once, sets bit 0 of D_80094960) when D_80082734 is set or
   D_8009615C has reached D_800D4264, or draws the counter at 13/16 scale
   followed by the D_80087710 message. Then runs down the D_80092940
   timer. */
void func_80033EDC(void)
{
    func_8002FB10(1);
    D_8006D9A8 = 1.0f;
    if (D_80106000[6] <= 0) {
        D_80106000[6] = 30;
        D_80094960 &= ~1;
        func_80043EBC((u32)func_80034134, 0);
        return;
    }
    D_80106000[6] -= D_800969AC;
    if (D_80082734 != 0 || D_8009615C >= D_800D4264) {
        if (D_80106000[5] == 0) {
            D_80106000[5] = 1;
            func_800476BC(1209);
        }
        func_800342E4(D_80087704, 0, D_800963B4, D_801021B8, D_80105D80);
        D_80094960 |= 1;
    } else {
        D_8006D9A8 = 0.8125f;
        D_80100130 |= D_80105D80;
        func_80030B00(D_8015E638, D_80105EE0, D_800D4264, D_80088298);
        D_8006D9A8 = 1.0f;
        D_80100130 &= ~D_80105D80;
        if (D_80101B08 >= 2) {
            func_800342E4(D_80087710, 0, D_800963B4, D_801021B8, D_80105D80);
        } else {
            func_800342E4(D_80087710, 1, D_800963B4, D_801021B8, D_80105D80);
        }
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
