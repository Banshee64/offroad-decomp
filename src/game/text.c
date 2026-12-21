/* Text fonts, drawing, number formatting and string helpers
 * (0x8002F960-0x80030E50).
 * One retail object: a pad word follows it. */
/* module: 0x8002F960 0x80030E50 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087550 */
#include "offroad_types.h"
#include "offroad_draw.h"
#include "offroad_scheduler_matching.h"
#include "offroad_dma_matching.h"

extern s32 gTextFontCount, gTextFont;
extern float gTextScale; /* scale factor */
extern FontDesc gFontTable[];
extern u32 gFontSlotPalettes[], gFontSlotTexels[];
extern s32 gFontSlotIds[];
extern u32 gTextFontWord1;
extern u8 gHexDigits[];
extern s8 gTextGlyphBuf[];
extern s32 gTextCharMap[];
extern DrawBlit gTextQuads[];
extern DrawBlit gTextScratchQuad;
extern char gTextBuf[2];
extern void TextDrawMoney(s32, s32, s32);
extern u8 gTextAamaRating[];
extern void TextSetFont(s32);
extern char gTextBonusSuffix[];
extern s32 gTextCharMapBias[];

/* Reset the text state: mode 0x10800, no fonts loaded, font 0, empty quad batch,
   flags 1, palette 0, cursor (0, 0), scale 1. */
void TextInit(void)
{
    float one = 1.0f;
    gTextMode = 0x10800;
    gTextFontCount = 0;
    gTextFont = 0;
    gTextQuadCount = 0;
    gTextFlags = 1;
    gTextPalette = 0;
    gTextX = 0;
    gTextY = 0;
    gTextScale = one;
}

/* TextFontAdd loads font gFontTable[index] into the next font slot: palette and
   image addresses from its descriptor, and the font id. TextFontAddLoaded does the
   same with a palette address the caller already has. */
void TextFontAdd(s32 index)
{
    u32 handle = TextFontPaletteAddr(gFontTable[index].sheet->paletteAddr);
    gFontSlotPalettes[gTextFontCount] = handle;
    handle = AssetImageAddr(gFontTable[index].sheet->imageAddr,
                         gFontTable[index].sheet->imageMeta);
    gFontSlotTexels[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}

void TextFontAddLoaded(s32 index, u32 handle)
{
    gFontSlotPalettes[gTextFontCount] = handle;
    handle = AssetImageAddr(gFontTable[index].sheet->imageAddr,
                         gFontTable[index].sheet->imageMeta);
    gFontSlotTexels[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}

/* TextSetFont makes font slot current: image, palette and the gFontTable metrics
   (glyph height, cell width, line height, glyph table; flags 1 when it has one),
   resets mode, scale, cursor and palette, and hangs on a slot not loaded.
   TextSetBatching, TextSetRenderMode and TextSetFlags set the mode bits and flags. */
void TextSetFont(s32 argument)
{
    u32 word1, glyphHeight, cellWidth, lineHeight;
    TextGlyph *glyphs;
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
    gTextFontWord1 = word1;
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

/* Format value as "0X" plus eight hex digits (gHexDigits) into output, 11
 * bytes with the terminator. */
void TextFormatHex(s32 value, char *output)
{
    output += 10;
    *output = 0;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15];
    *--output = 'X';
    *--output = '0';
}

/* Text string -> glyph quads. Maps up to 40 characters through the
 * character table into gTextGlyphBuf, applies the alignment flags in
 * gTextFlags (4: centre horizontally, 1: proportional widths, 8: centre
 * vertically, 2: right-to-left), then fills one quad per glyph: appended to
 * the batch at gTextQuads when gTextMode bit 16 is set, otherwise drawn
 * immediately through GfxDrawSprite. At scale 1.0 the right edge is nudged
 * until the 0.625-scaled width equals the glyph width. */
void TextDraw(s32 x, s32 y, const char *str)
{
    s32 len;
    s32 charIndex;
    s32 total;
    DrawBlit *quad;
    s32 i;
    s32 end;
    s32 step;
    s32 gap;
    s32 lastRow;
    s32 top;
    s32 width;
    s32 lastColumn;
    u32 packed;
    s32 u;
    s32 v;
    s32 right;
    s32 bottom;
    s32 left;
    s32 cx;
    s32 scaledWidth;

    len = 0;
    gTextX = x;
    gTextY = y;
    while (len < 40) {
        charIndex = *str - 0x20;
        if (charIndex < 0) {
            break;
        }
        str++;
        gTextGlyphBuf[len++] = gTextCharMap[charIndex];
    }
    if (len + gTextQuadCount >= 0x145) {
        return;
    }
    total = gTextCellWidth;
    if (gTextMode & 0x10000) {
        quad = &gTextQuads[gTextQuadCount];
        gTextQuadCount = len + gTextQuadCount;
    } else {
        quad = &gTextScratchQuad;
    }
    if (gTextFlags & 4) {
        if (gTextFlags & 1) {
            total = 0;
            for (i = 0; i < len; i++) {
                total += 1 + gTextGlyphs[gTextGlyphBuf[i]].width;
            }
            gTextX -= (s32)((gTextScale * 0.5f * total + 0.5f) * 1.6f);
        } else {
            gTextX -= (s32)((total * 0.5f * gTextScale * len + 0.5f) * 1.6f);
        }
    }
    if (gTextFlags & 8) {
        top = y - (s32)((gTextGlyphHeight * 0.5f * gTextScale + 0.5f) * 1.67f);
    } else {
        top = y;
    }
    i = len - 1;
    if (gTextFlags & 2) {
        end = -1;
        step = -1;
    } else {
        i = 0;
        end = len;
        step = 1;
    }
    gap = 0;
    lastRow = gTextGlyphHeight - 1;
    while (i != end) {
        width = gTextGlyphs[gTextGlyphBuf[i]].width;
        packed = gTextGlyphs[gTextGlyphBuf[i]].cell;
        if (gTextFlags & 1) {
            total = width;
        } else {
            gap = total - width;
        }
        if (gTextFlags & 2) {
            gTextX -= (s32)(((total - (gap >> 1)) * gTextScale + 0.5f) * 1.6f);
        } else {
            gTextX += (s32)(((gap >> 1) * gTextScale + 0.5f) * 1.6f);
        }
        v = (packed >> 8) * gTextGlyphHeight;
        lastColumn = width - 1;
        u = packed & 0xFF;
        gap -= gap >> 1;
        quad->st[0] = (v << 8) + u;
        quad->st[1] = (v << 8) + (u + lastColumn);
        quad->st[2] = ((v + lastRow) << 8) + (u + lastColumn);
        quad->st[3] = ((v + lastRow) << 8) + u;
        cx = gTextX;
        right = cx + (s32)(lastColumn * gTextScale * 1.6f + 0.5f);
        if (gTextScale == 1.0f) {
            s32 want = width;
            left = cx * 0.625f;
            do {
                scaledWidth = (s32)(right * 0.625f) - left;
                right -= (want < scaledWidth);
                right += (scaledWidth < want);
            } while (scaledWidth != want);
        }
        bottom = top + (s32)(lastRow * gTextScale * 1.67f + 0.5f);
        quad->texture = gTextFontTexels;
        quad->x0 = cx;
        quad->y0 = top;
        quad->x1 = right;
        quad->y1 = top;
        quad->x2 = right;
        quad->x3 = cx;
        quad->y2 = bottom;
        quad->y3 = bottom;
        quad->palette = gTextFontPalette + gTextPalette;
        quad->flags = (gTextMode & 0x2C00) | 0x300;
        if (gTextMode & 0x10000) {
            quad++;
        } else {
            GfxDrawSprite(quad);
        }
        if (!(gTextFlags & 2)) {
            gTextX += (s32)(((total + gap) * gTextScale + 1.5f) * 1.6f);
        } else {
            gTextX -= (s32)((gap * gTextScale + 0.5f) * 1.6f);
        }
        i += step;
    }
}

/* Scale x/y by the extents times gTextScale, then call TextDraw. */
void TextDrawScaled(s32 x, s32 y, void * extra)
{
    TextDraw((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), extra);
}

/* Draw a single character at (x, y). */
void TextDrawChar(s32 x, s32 y, char character)
{
    char *text = gTextBuf;

    text[0] = character;
    text[1] = 0;
    TextDraw(x, y, text);
}

/* Scale x/y by the extents times gTextScale, then call TextDrawChar. */
void TextDrawCharScaled(s32 x, s32 y, signed char extra)
{
    TextDrawChar((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), extra);
}

/* Draw `value` as decimal text at (x, y). Text flag 0x10 hands the value
   to TextFormatHex instead; flag 0x20 prints negative values unsigned.
   Values above 0xFFFFFF are split into the low seven digits and the
   rest (scaled by 1e-7 in float). */
void TextDrawInt(s32 x, s32 y, s32 value)
{
    u32 n;
    s32 negative = 0;
    char *cursor;

    if (gTextFlags & 0x10) {
        TextFormatHex(value, gTextBuf);
        TextDraw(x, y, gTextBuf);
        return;
    }
    if (value < 0 && !(gTextFlags & 0x20)) {
        negative = 1;
        value = -value;
    }
    n = value;
    cursor = &gTextBuf[39];
    *cursor = 0;
    if (n == 0) {
        *--cursor = '0';
    } else {
        if (n > 0xFFFFFF) {
            TextPrependDigits(&cursor, n % 10000000);
            n = (float)n * 1e-07f;
        }
        TextPrependDigits(&cursor, n);
        if (negative) {
            *--cursor = '-';
        }
    }
    TextDraw(x, y, cursor);
}

/* Prepend the decimal digits of value at *cursor (writing backwards). */
void TextPrependDigits(char **cursor, u32 value)
{
    if (value != 0) {
        do {
            u32 quotient = (u32)((float)value * 0.1f + 0.01f);
            u32 digit = value - quotient * 10;

            value = quotient;
            *--*cursor = digit + '0';
        } while (value != 0);
    }
}

/* Scale x/y by the extents times gTextScale, then call TextDrawInt. */
void TextDrawIntScaled(s32 x, s32 y, s32 value)
{
    TextDrawInt((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), value);
}

/* Draw "$<value>" at (x, y); non-positive values print as "$0". */
void TextDrawMoney(s32 x, s32 y, s32 value)
{
    char *cursor = &gTextNumBuf[15];

    *cursor = 0;
    if (value <= 0) {
        *--cursor = '0';
    } else {
        do {
            s32 quotient = (s32)(value * 0.1f + 0.01f);
            s32 digit = value - quotient * 10;

            value = quotient;
            *--cursor = digit + '0';
        } while (value != 0);
    }
    *--cursor = '$';
    TextDraw(x, y, cursor);
}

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

/* Format value followed by suffix into the end of gTextNumBuf ("0" when
 * value <= 0); returns the start of the text. */
char *TextFormatIntSuffix(s32 value, const char *suffix)
{
    char *text;
    char * result;
    s32 length = StrLen(suffix);
    text = gTextNumBuf + 15 - length;
    StrCopy(text, suffix);
    if (value <= 0) {
        *--text = '0';
    } else {
        TextPrependDigits(&text, value);
    }
    result = text;
    return result;
}

/* Draw "$<value><bonus suffix>" at (x, y) in palette 0x40. */
void TextDrawBonus(s32 x, s32 y, s32 value)
{
    char *text = TextFormatIntSuffix(value, gTextBonusSuffix);
    text[-1] = '$';
    gTextPalette = 0x40;
    TextDraw(x, y, text - 1);
    gTextPalette = 0;
}

/* Draw value followed by suffix at (x, y). */
void TextDrawIntSuffix(s32 x, s32 y, s32 value, const char *suffix)
{
    TextDraw(x, y, TextFormatIntSuffix(value, suffix));
}

/* Draw "<value> <suffix>" at (x, y); the suffix text comes from
   StrCopy and its length from StrLen. */
void TextDrawIntSpaceSuffix(s32 x, s32 y, s32 value, void *suffix)
{
    char *cursor = &gTextNumBuf[14] - StrLen(suffix);

    StrCopy(cursor, suffix);
    *--cursor = ' ';
    if (value <= 0) {
        *--cursor = '0';
    } else {
        do {
            s32 quotient = (s32)(value * 0.1f + 0.01f);
            s32 digit = value - quotient * 10;

            value = quotient;
            *--cursor = digit + '0';
        } while (value != 0);
    }
    TextDraw(x, y, cursor);
}

/* Flag and submit every queued text quad, then empty the queue. */
void TextFlushBatch(void)
{
    DrawBlit *command = gTextQuads;
    while (--gTextQuadCount != -1) {
        command->flags |= 0x200;
        GfxDrawSprite(command);
        command++;
    }
    gTextQuadCount = 0;
}

/* strcpy: copy the zero-terminated source into destination. */
void StrCopy(char *destination, const char *source)
{
    char character;

    while ((character = *source++)) {
        *destination++ = character;
    }
    *destination = 0;
}

/* Copy at most count characters of source into destination (stops at the
 * terminator) and terminate it. */
void StrCopyN(char *destination, char *source, u32 count)
{
    char character;

    while (count--) {
        if ((character = *source++) == 0) break;
        *destination++ = character;
    }
    *destination = 0;
}

/* strcat: append source to the end of destination. */
void StrCat(char *destination, char *source)
{
    char character;

    while (*destination) destination++;
    while ((character = *source++) != 0) {
        *destination++ = character;
    }
    *destination = 0;
}

/* strlen: number of characters before the terminator. */
s32 StrLen(const char *source)
{
    s32 length=0;
    while(*source++) length++;
    return length;
}

/* Text width: sum over the characters of (s32)(gTextScale * glyph width
 * + 1.5). gTextCharMapBias is gTextCharMap minus 0x80 bytes, indexed by the raw
 * character. */
u32 TextMeasure(unsigned char *text)
{
    u32 byte=*text;
    u32 total=0;
    s32 character;
    character=byte << 24;
    text++;
    if(character) {
        s32 *map=gTextCharMapBias;
        TextGlyph *metrics=gTextGlyphs;
        float scale=gTextScale;
        float bias=1.5f;
        do {
            float width;
            s32 offset;
            offset=character >> 22;
            width=scale*(float)metrics[*(s32 *)(offset+(unsigned long)map)].width+bias;
            byte=*text++;
            character=byte << 24;
            total+=(s32)width;
        } while(character);
    }
    return total;
}
