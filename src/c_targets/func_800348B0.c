/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gTextFlags;
extern s32 gTextPalette;
extern u8 gTextFreeRaceBang[];
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, void *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Draw the centred "free race!" banner every frame. */
void HudFreeRaceBanner(void)
{
    TextSetFont(0);
    gTextPalette = 0x20;
    gTextFlags |= 4;
    TextDraw(0x100, 0x34, gTextFreeRaceBang);
    TextSetFont(0);
    TaskSetNext(gCurrentTask[1], 1);
}
