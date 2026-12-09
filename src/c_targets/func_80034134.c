/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern float gTextScale;   /* text scale */
extern s32 gFrameTicks;
extern s32 gFreePlay;
extern s32 D_8009615C;
extern s32 D_800D4264;
extern u32 gTextFlags;
extern u32 D_80105D80;
extern s32 D_8015E638;
extern s32 D_80105EE0;
extern void *D_80088298;
extern s32 D_800920C0;
extern s32 D_80092940;
extern void TextSetFont(s32);
extern void TextDrawIntSuffix(s32, s32, s32, void *);
extern void func_80034524(void);
extern void HudDrawMessageLines(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void CreditsPromptShow(void);

void CreditsPromptHide(void)
{
    s32 t;

    TextSetFont(1);
    gTextScale = 1.0f;
    t = gCurrentTask[6];
    if (t <= 0) {
        gCurrentTask[7] ^= 1;
        if (gCurrentTask[5] != 0) {
            gCurrentTask[6] = 30;
        } else {
            gCurrentTask[6] = 60;
        }
        TaskSetNext((u32)CreditsPromptShow, 0);
        return;
    }
    gCurrentTask[6] = t - gFrameTicks;
    if (gFreePlay == 0 && D_8009615C < D_800D4264) {
        gTextScale = 0.8125f;
        gTextFlags |= D_80105D80;
        TextDrawIntSuffix(D_8015E638, D_80105EE0, D_800D4264, D_80088298);
        gTextScale = 1.0f;
        gTextFlags &= ~D_80105D80;
    }
    func_80034524();
    if (D_800920C0 == 0) {
        D_80092940 = 0;
    }
    if (D_80092940 != 0) {
        D_80092940 -= gFrameTicks;
        if (D_80092940 < 0) {
            D_80092940 = 0;
        }
        HudDrawMessageLines();
    }
    TextSetFont(0);
    TaskSetNext(gCurrentTask[1], 1);
}
