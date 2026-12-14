/* kmc-flags: -g */
#include "offroad_draw.h"

extern u32 gTextFlags; /* text flags */
extern s32 gTextX; /* text cursor x */
extern char gTextBuf[];
extern signed char gSizedDigitSprites[];
extern DrawSprite gHudGlyphSprites[];
extern s32 gDigitSizes[]; /* (width, height) pairs per digit */
extern void HudDrawSpriteSized(s32, s32, s32, s32, DrawSprite *, s32, s32);

/* Draw `value` (negative values as 0) in decimal with the digit glyphs of
   `font` at (x, y), centred on x when text flag 4 is set. */
void HudDrawNumberSized(s32 value, s32 x, s32 y, s32 paletteBase, s32 imageBase, s32 font)
{
    char *cursor = &gTextBuf[39];
    s32 width = 0;
    s32 quotient;
    s32 digit;
    char digitChar;

    if (value < 0) {
        value = 0;
    }
    *cursor = 0;
    if (value == 0) {
        *--cursor = '0';
        width = gHudGlyphSprites[gSizedDigitSprites[font]].width;
    } else {
        do {
            quotient = (s32)((float)value * 0.1f + 0.01f);
            digit = value - quotient * 10;
            *--cursor = digit + '0';
            width += gHudGlyphSprites[gSizedDigitSprites[digit + font]].width;
            value = quotient;
        } while (value != 0);
    }
    gTextX = x;
    if (gTextFlags & 4) {
        gTextX = x - (width >> 1);
    }
    while (*cursor != 0) {
        digitChar = *cursor;
        HudDrawSpriteSized(gTextX, y, gDigitSizes[(digitChar - '0') << 1], gDigitSizes[((digitChar - '0') << 1) + 1],
                      &gHudGlyphSprites[gSizedDigitSprites[digitChar - '0' + font]], paletteBase, imageBase);
        cursor++;
    }
}
