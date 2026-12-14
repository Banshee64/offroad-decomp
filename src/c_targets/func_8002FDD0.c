/* kmc-flags: -g */
#include "offroad_draw.h"
typedef signed char s8;

extern s32 gTextX;
extern s32 gTextY;
extern s8 gTextGlyphBuf[];
extern s32 gTextCharMap[];
extern s32 gTextQuadCount;
extern s32 gTextMode;
extern s32 gTextCellWidth;
extern DrawBlit gTextQuads[];
extern DrawBlit gTextScratchQuad;
extern s32 gTextFlags;
extern TextGlyph *gTextGlyphs;
extern float gTextScale;
extern s32 gTextGlyphHeight;
extern s32 gTextFontTexels;
extern s32 gTextFontPalette;
extern s32 gTextPalette;
extern void GfxDrawSprite(DrawBlit *);

/* Text string -> glyph quads. Maps up to 40 characters through the
 * character table into gTextGlyphBuf, applies the alignment flags in
 * gTextFlags (4: centre horizontally, 1: proportional widths, 8: centre
 * vertically, 2: right-to-left), then fills one quad per glyph: appended to
 * the batch at gTextQuads when gTextMode bit 16 is set, otherwise drawn
 * immediately through GfxDrawSprite. At scale 1.0 the right edge is nudged
 * until the 0.625-scaled width equals the glyph width. */
void TextDraw(s32 x, s32 y, s8 *str)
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
