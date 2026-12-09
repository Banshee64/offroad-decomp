/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;
extern s32 gTextFlags;
extern s32 gTextPalette;
extern u8 gTextAamaRating[];
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, void *);

/* Draw item 0x175 at scale 1.0, restoring the previous scale. */
void TextDrawAamaRating(void)
{
    float saved = gTextScale;

    TextSetFont(1);
    gTextPalette = 0x40;
    gTextScale = 1.0f;
    gTextFlags |= 4;
    TextDraw(0x100, 0x175, gTextAamaRating);
    TextSetFont(0);
    gTextScale = saved;
}
