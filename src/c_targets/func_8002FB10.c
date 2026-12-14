/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_draw.h"
extern s32 gTextFontCount, gTextFont, gFontSlotIds[];
extern u32 gFontSlotTexels[], gFontSlotPalettes[];
extern FontDesc gFontTable[];
extern u32 gTextMode, gTextFontTexels, gTextFontPalette, D_8009617C;
extern u32 gTextGlyphHeight, gTextCellWidth, gTextLineHeight, gTextGlyphs;
extern s32 gTextFlags, gTextX, gTextY, gTextPalette;
extern float gTextScale;

/* TextSetFont makes font slot current: image, palette and the gFontTable metrics
   (glyph height, cell width, line height, glyph table; flags 1 when it has one),
   resets mode, scale, cursor and palette, and hangs on a slot not loaded.
   TextSetBatching, TextSetRenderMode and TextSetFlags set the mode bits and flags. */
void TextSetFont(s32 argument)
{
    u32 word1, glyphHeight, cellWidth, lineHeight, glyphs;
    s32 slot = argument;
    s32 index;
    u32 palette, image;
    float one;
    if (slot >= gTextFontCount) {
        s32 valid = 0;
        while (!valid) ;
    }
    index = gFontSlotIds[slot];
    image = gFontSlotTexels[slot];
    palette = gFontSlotPalettes[slot];
    one = 1.0f;
    gTextFont = slot;
    word1 = gFontTable[index].unk04;
    glyphHeight = gFontTable[index].glyphHeight;
    cellWidth = gFontTable[index].cellWidth;
    lineHeight = gFontTable[index].lineHeight;
    glyphs = gFontTable[index].glyphs;
    gTextMode = 0x10800;
    gTextFontTexels = image;
    gTextFontPalette = palette;
    gTextScale = one;
    D_8009617C = word1;
    gTextGlyphHeight = glyphHeight;
    gTextCellWidth = cellWidth;
    gTextLineHeight = lineHeight;
    gTextGlyphs = glyphs;
    if (glyphs == 0) gTextFlags = 0;
    else gTextFlags = 1;
    gTextX = 0;
    gTextY = 0;
    gTextPalette = 0;
}
void TextSetBatching(s32 enable)
{
    if (enable == 1) gTextMode |= 0x10000;
    else gTextMode &= ~0x10000U;
}
void TextSetRenderMode(u32 flags)
{
    u32 value = (gTextMode & 0x10000) | (flags & 0x2C00);
    gTextMode = value;
    if (!(value & 0x400)) gTextMode = value | 0x800;
}
void TextSetFlags(s32 value)
{
    gTextFlags = value;
}
