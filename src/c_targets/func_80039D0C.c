/* kmc-flags: -g */
#include "offroad_draw.h"

/* Draws a three-field number (first, then second and third with leading zeros)
   from the digit sheet at gDigitPaletteBase + offset * 2. */
void HudDrawTime(u16 first, u16 second, u16 third, u32 offset)
{
    HudDrawNumberSized(first, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    HudDrawSpriteSized(gTextX, gTextY, 6, 18, &gHudGlyphSprites[37], gDigitPaletteBase + offset * 2, gDigitImageBase);
    if (second < 10) {
        HudDrawNumberSized(0, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    }
    HudDrawNumberSized(second, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    HudDrawSpriteSized(gTextX, gTextY, 4, 18, &gHudGlyphSprites[36], gDigitPaletteBase + offset * 2, gDigitImageBase);
    if (third < 10) {
        HudDrawNumberSized(0, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    }
    HudDrawNumberSized(third, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    HudDrawSpriteSized(gTextX, gTextY, 12, 18, &gHudGlyphSprites[38], gDigitPaletteBase + offset * 2, gDigitImageBase);
}
