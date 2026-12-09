/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gTextX, gTextY;
extern u32 gDigitTexels, gDigitPalette;
extern u32 D_801ACFA0[];
extern void HudDrawNumberSized(s32, u32, u32, u32, u32, s32);
extern void HudDrawSpriteSized(u32, u32, u32, u32, u32 *, u32, u32);

/* Draws a three-field number (first, then second and third with leading zeros)
   from the digit sheet at gDigitTexels + offset * 2. */
void HudDrawTime(u16 first, u16 second, u16 third, u32 offset)
{
    HudDrawNumberSized(first, gTextX, gTextY, gDigitTexels + offset * 2, gDigitPalette, 20);
    HudDrawSpriteSized(gTextX, gTextY, 6, 18, &D_801ACFA0[6], gDigitTexels + offset * 2, gDigitPalette);
    if (second < 10) {
        HudDrawNumberSized(0, gTextX, gTextY, gDigitTexels + offset * 2, gDigitPalette, 20);
    }
    HudDrawNumberSized(second, gTextX, gTextY, gDigitTexels + offset * 2, gDigitPalette, 20);
    HudDrawSpriteSized(gTextX, gTextY, 4, 18, &D_801ACFA0[0], gDigitTexels + offset * 2, gDigitPalette);
    if (third < 10) {
        HudDrawNumberSized(0, gTextX, gTextY, gDigitTexels + offset * 2, gDigitPalette, 20);
    }
    HudDrawNumberSized(third, gTextX, gTextY, gDigitTexels + offset * 2, gDigitPalette, 20);
    HudDrawSpriteSized(gTextX, gTextY, 12, 18, &D_801ACFA0[12], gDigitTexels + offset * 2, gDigitPalette);
}
