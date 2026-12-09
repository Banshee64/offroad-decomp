/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern s32 gTextFontCount, gTextFont, D_80096340[];
extern u32 D_800920B8[], D_80096A2C[], gFontTable[][6];
extern u32 gTextMode, D_80102114, D_8012C228, D_8009617C;
extern u32 gTextGlyphHeight, gTextCellWidth, gTextLineHeight, gTextGlyphs;
extern s32 gTextFlags, gTextX, gTextY, gTextPalette;
extern float gTextScale;

void TextSetFont(s32 argument)
{
    u32 a, b, c, d, e;
    s32 slot = argument;
    s32 index;
    u32 first, second;
    float one;
    if (slot >= gTextFontCount) {
        s32 valid = 0;
        while (!valid) ;
    }
    index = D_80096340[slot];
    second = D_800920B8[slot];
    first = D_80096A2C[slot];
    one = 1.0f;
    gTextFont = slot;
    a = gFontTable[index][1];
    b = gFontTable[index][2];
    c = gFontTable[index][3];
    d = gFontTable[index][4];
    e = gFontTable[index][5];
    gTextMode = 0x10800;
    D_80102114 = second;
    D_8012C228 = first;
    gTextScale = one;
    D_8009617C = a;
    gTextGlyphHeight = b;
    gTextCellWidth = c;
    gTextLineHeight = d;
    gTextGlyphs = e;
    if (e == 0) gTextFlags = 0;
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
