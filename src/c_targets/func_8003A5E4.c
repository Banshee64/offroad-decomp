/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern signed char gTextNumBuf[16], gGlyphMap[];
extern volatile u32 gTextFlags, gTextX;
extern s32 gHudGlyphSprites[][6];
extern void HudDrawSprite(void *, u32, u32, u32, u32);

/* Draw value (negative as 0) in decimal with the HUD glyph sprites of glyph
 * bank `bank` (gGlyphMap) at (x, y), centred on x when text flag 4 is set. */
void HudDrawNumber(s32 value, u32 x, u32 y, u32 paletteBase, u32 imageBase, s32 bank)
{
    signed char *cursor = &gTextNumBuf[15];
    s32 width = 0;
    if (value < 0) value = 0;
    *cursor = 0;
    if (!value) {
        *--cursor = '0';
        width = gHudGlyphSprites[gGlyphMap[bank + '0']][2];
    } else {
        float tenth;
        float bias;
        tenth = 0.1f;
        bias = 0.01f;
        do {
            s32 quotient = (s32)((float)value * tenth + bias);
            s32 digit = (u32)value - (u32)quotient * 10;
            *--cursor = digit + '0';
            width += gHudGlyphSprites[gGlyphMap[digit + bank + '0']][2];
            value = quotient;
        } while (value);
    }
    {
        u32 flags = gTextFlags;
        gTextX = x;
        if (flags & 4) gTextX = x - (width >> 1);
    }
    {
      signed char ch = *cursor;
      if (ch) {
        signed char *map = bank + gGlyphMap;
        do {
            s32 glyph = map[ch];
            cursor++;
            HudDrawSprite(gHudGlyphSprites[glyph], gTextX, y, paletteBase, imageBase);
            ch = *cursor;
        } while (ch);
      }
    }
}
