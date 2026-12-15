/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_draw.h"
extern u8 gTextFreeRaceBang[];
extern void TextSetFont(s32);

/* Draw the centred "free race!" banner every frame. */
void HudFreeRaceBanner(void)
{
    TextSetFont(0);
    gTextPalette = 0x20;
    gTextFlags |= 4;
    TextDraw(0x100, 0x34, gTextFreeRaceBang);
    TextSetFont(0);
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
