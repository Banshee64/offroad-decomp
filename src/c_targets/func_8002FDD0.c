/* kmc-flags: -g */
#include "offroad_types.h"
typedef signed char s8;

typedef struct {
    u32 packed;
    s32 width;
} Glyph;

typedef struct {
    u32 mode;
    s32 base;
    s32 x0, y0;
    s32 x1, y1;
    s32 x2, y2;
    s32 x3, y3;
    s32 uv[4];
    s32 color;
} TextQuad;

extern s32 gTextX;
extern s32 gTextY;
extern s8 gTextGlyphBuf[];
extern s32 gTextCharMap[];
extern s32 gTextQuadCount;
extern s32 gTextMode;
extern s32 gTextCellWidth;
extern TextQuad gTextQuads[];
extern TextQuad gTextScratchQuad;
extern s32 gTextFlags;
extern Glyph *gTextGlyphs;
extern float gTextScale;
extern s32 gTextGlyphHeight;
extern s32 gTextFontTexels;
extern s32 gTextFontPalette;
extern s32 gTextPalette;
extern void GfxDrawSprite(TextQuad *);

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
    s32 c;
    s32 total;
    TextQuad *q;
    s32 i;
    s32 end;
    s32 step;
    s32 gap;
    s32 h;
    s32 top;
    s32 w;
    s32 w1;
    u32 packed;
    s32 u;
    s32 v;
    s32 right;
    s32 bottom;
    s32 left;
    s32 cx;
    s32 d;

    len = 0;
    gTextX = x;
    gTextY = y;
    while (len < 40) {
        c = *str - 0x20;
        if (c < 0) {
            break;
        }
        str++;
        gTextGlyphBuf[len++] = gTextCharMap[c];
    }
    if (len + gTextQuadCount >= 0x145) {
        return;
    }
    total = gTextCellWidth;
    if (gTextMode & 0x10000) {
        q = &gTextQuads[gTextQuadCount];
        gTextQuadCount = len + gTextQuadCount;
    } else {
        q = &gTextScratchQuad;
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
    h = gTextGlyphHeight - 1;
    while (i != end) {
        w = gTextGlyphs[gTextGlyphBuf[i]].width;
        packed = gTextGlyphs[gTextGlyphBuf[i]].packed;
        if (gTextFlags & 1) {
            total = w;
        } else {
            gap = total - w;
        }
        if (gTextFlags & 2) {
            gTextX -= (s32)(((total - (gap >> 1)) * gTextScale + 0.5f) * 1.6f);
        } else {
            gTextX += (s32)(((gap >> 1) * gTextScale + 0.5f) * 1.6f);
        }
        v = (packed >> 8) * gTextGlyphHeight;
        w1 = w - 1;
        u = packed & 0xFF;
        gap -= gap >> 1;
        q->uv[0] = (v << 8) + u;
        q->uv[1] = (v << 8) + (u + w1);
        q->uv[2] = ((v + h) << 8) + (u + w1);
        q->uv[3] = ((v + h) << 8) + u;
        cx = gTextX;
        right = cx + (s32)(w1 * gTextScale * 1.6f + 0.5f);
        if (gTextScale == 1.0f) {
            s32 want = w;
            left = cx * 0.625f;
            do {
                d = (s32)(right * 0.625f) - left;
                right -= (want < d);
                right += (d < want);
            } while (d != want);
        }
        bottom = top + (s32)(h * gTextScale * 1.67f + 0.5f);
        q->color = gTextFontTexels;
        q->x0 = cx;
        q->y0 = top;
        q->x1 = right;
        q->y1 = top;
        q->x2 = right;
        q->x3 = cx;
        q->y2 = bottom;
        q->y3 = bottom;
        q->base = gTextFontPalette + gTextPalette;
        q->mode = (gTextMode & 0x2C00) | 0x300;
        if (gTextMode & 0x10000) {
            q++;
        } else {
            GfxDrawSprite(q);
        }
        if (!(gTextFlags & 2)) {
            gTextX += (s32)(((total + gap) * gTextScale + 1.5f) * 1.6f);
        } else {
            gTextX -= (s32)((gap * gTextScale + 0.5f) * 1.6f);
        }
        i += step;
    }
}
