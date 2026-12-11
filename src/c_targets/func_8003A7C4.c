/* kmc-flags: -g */
#include "offroad_draw.h"

extern u32 gTextFlags; /* text flags */
extern s32 gTextX; /* text cursor x */
extern char gTextBuf[];
extern signed char gSizedDigitSprites[];
extern DrawSprite gHudGlyphSprites[];
extern s32 gDigitSizes[]; /* (a, b) pairs per digit */
extern void HudDrawSpriteSized(s32, s32, s32, s32, DrawSprite *, s32, s32);

/* Draw `value` (negative values as 0) in decimal with the digit glyphs of
   `font` at (x, y), centred on x when text flag 4 is set. */
void HudDrawNumberSized(s32 value, s32 x, s32 y, s32 arg3, s32 arg4, s32 font)
{
    char *p = &gTextBuf[39];
    s32 width = 0;
    s32 q;
    s32 d;
    char c;

    if (value < 0) {
        value = 0;
    }
    *p = 0;
    if (value == 0) {
        *--p = '0';
        width = gHudGlyphSprites[gSizedDigitSprites[font]].width;
    } else {
        do {
            q = (s32)((float)value * 0.1f + 0.01f);
            d = value - q * 10;
            *--p = d + '0';
            width += gHudGlyphSprites[gSizedDigitSprites[d + font]].width;
            value = q;
        } while (value != 0);
    }
    gTextX = x;
    if (gTextFlags & 4) {
        gTextX = x - (width >> 1);
    }
    while (*p != 0) {
        c = *p;
        HudDrawSpriteSized(gTextX, y, gDigitSizes[(c - '0') << 1], gDigitSizes[((c - '0') << 1) + 1],
                      &gHudGlyphSprites[gSizedDigitSprites[c - '0' + font]], arg3, arg4);
        p++;
    }
}
