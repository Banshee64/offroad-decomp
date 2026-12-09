/* kmc-flags: -g */
#include "offroad_sound.h"

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float gTextScale; /* text scale */
extern u32 gTextFlags;   /* text flags */
extern u8 D_80094960;
extern s32 gFreePlay;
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
extern void TextSetFont(s32);
extern void TextDrawTruncated(char *, s32, u32, u32, u32);
extern void TextDrawIntSuffix(u32, u32, u32, u32);
extern void func_80034524(void);
extern void HudDrawMessageLines(void);
extern void CreditsPromptHide(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* HUD task: counts down context word 6 and then hands over to
   CreditsPromptHide (re-arming the count at 30 and clearing bit 0 of
   D_80094960). While running, either shows the D_80087704 message (sound
   1209 once, sets bit 0 of D_80094960) when gFreePlay is set or
   D_8009615C has reached D_800D4264, or draws the counter at 13/16 scale
   followed by the D_80087710 message. Then runs down the D_80092940
   timer. */
void CreditsPromptShow(void)
{
    TextSetFont(1);
    gTextScale = 1.0f;
    if (gCurrentTask[6] <= 0) {
        gCurrentTask[6] = 30;
        D_80094960 &= ~1;
        TaskSetNext((u32)CreditsPromptHide, 0);
        return;
    }
    gCurrentTask[6] -= gFrameTicks;
    if (gFreePlay != 0 || D_8009615C >= D_800D4264) {
        if (gCurrentTask[5] == 0) {
            gCurrentTask[5] = 1;
            SoundPlayInOwnSlot(1209);
        }
        TextDrawTruncated(D_80087704, 0, D_800963B4, D_801021B8, D_80105D80);
        D_80094960 |= 1;
    } else {
        gTextScale = 0.8125f;
        gTextFlags |= D_80105D80;
        TextDrawIntSuffix(D_8015E638, D_80105EE0, D_800D4264, D_80088298);
        gTextScale = 1.0f;
        gTextFlags &= ~D_80105D80;
        if (D_80101B08 >= 2) {
            TextDrawTruncated(D_80087710, 0, D_800963B4, D_801021B8, D_80105D80);
        } else {
            TextDrawTruncated(D_80087710, 1, D_800963B4, D_801021B8, D_80105D80);
        }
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
