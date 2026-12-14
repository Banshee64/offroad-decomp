/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;
extern s32 gTextFlags;
extern s32 gTextPalette;
extern void TextDrawMoney(s32, s32, s32);

/* Draw a money value centred at (366, 279) in palette 0x40 at scale 1.0,
 * then restore the palette and alignment flags. */
void TextDrawMoneyCentered(s32 value)
{
    gTextPalette = 0x40;
    gTextScale = 1.0f;
    gTextFlags |= 0xC;
    TextDrawMoney(0x16E, 0x117, value);
    gTextPalette = 0;
    gTextFlags &= ~0xC;
}
