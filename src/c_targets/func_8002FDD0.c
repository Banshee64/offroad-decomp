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

extern s32 D_8010220C;
extern s32 D_80096410;
extern s8 D_80088250[];
extern s32 D_801A9E48[];
extern s32 D_800D52E0;
extern s32 D_800907C0;
extern s32 D_80105FA0;
extern TextQuad D_800CF630[];
extern TextQuad D_80088210;
extern s32 D_80100130;
extern Glyph *D_801037B8;
extern float D_8006D9A8;
extern s32 D_8012C48C;
extern s32 D_80102114;
extern s32 D_8012C228;
extern s32 D_801033E0;
extern void func_80015160(TextQuad *);

/* Text string -> glyph quads. Maps up to 40 characters through the
 * character table into D_80088250, applies the alignment flags in
 * D_80100130 (4: centre horizontally, 1: proportional widths, 8: centre
 * vertically, 2: right-to-left), then fills one quad per glyph: appended to
 * the batch at D_800CF630 when D_800907C0 bit 16 is set, otherwise drawn
 * immediately through func_80015160. At scale 1.0 the right edge is nudged
 * until the 0.625-scaled width equals the glyph width. */
void func_8002FDD0(s32 x, s32 y, s8 *str)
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
    D_8010220C = x;
    D_80096410 = y;
    while (len < 40) {
        c = *str - 0x20;
        if (c < 0) {
            break;
        }
        str++;
        D_80088250[len++] = D_801A9E48[c];
    }
    if (len + D_800D52E0 >= 0x145) {
        return;
    }
    total = D_80105FA0;
    if (D_800907C0 & 0x10000) {
        q = &D_800CF630[D_800D52E0];
        D_800D52E0 = len + D_800D52E0;
    } else {
        q = &D_80088210;
    }
    if (D_80100130 & 4) {
        if (D_80100130 & 1) {
            total = 0;
            for (i = 0; i < len; i++) {
                total += 1 + D_801037B8[D_80088250[i]].width;
            }
            D_8010220C -= (s32)((D_8006D9A8 * 0.5f * total + 0.5f) * 1.6f);
        } else {
            D_8010220C -= (s32)((total * 0.5f * D_8006D9A8 * len + 0.5f) * 1.6f);
        }
    }
    if (D_80100130 & 8) {
        top = y - (s32)((D_8012C48C * 0.5f * D_8006D9A8 + 0.5f) * 1.67f);
    } else {
        top = y;
    }
    i = len - 1;
    if (D_80100130 & 2) {
        end = -1;
        step = -1;
    } else {
        i = 0;
        end = len;
        step = 1;
    }
    gap = 0;
    h = D_8012C48C - 1;
    while (i != end) {
        w = D_801037B8[D_80088250[i]].width;
        packed = D_801037B8[D_80088250[i]].packed;
        if (D_80100130 & 1) {
            total = w;
        } else {
            gap = total - w;
        }
        if (D_80100130 & 2) {
            D_8010220C -= (s32)(((total - (gap >> 1)) * D_8006D9A8 + 0.5f) * 1.6f);
        } else {
            D_8010220C += (s32)(((gap >> 1) * D_8006D9A8 + 0.5f) * 1.6f);
        }
        v = (packed >> 8) * D_8012C48C;
        w1 = w - 1;
        u = packed & 0xFF;
        gap -= gap >> 1;
        q->uv[0] = (v << 8) + u;
        q->uv[1] = (v << 8) + (u + w1);
        q->uv[2] = ((v + h) << 8) + (u + w1);
        q->uv[3] = ((v + h) << 8) + u;
        cx = D_8010220C;
        right = cx + (s32)(w1 * D_8006D9A8 * 1.6f + 0.5f);
        if (D_8006D9A8 == 1.0f) {
            s32 want = w;
            left = cx * 0.625f;
            do {
                d = (s32)(right * 0.625f) - left;
                right -= (want < d);
                right += (d < want);
            } while (d != want);
        }
        bottom = top + (s32)(h * D_8006D9A8 * 1.67f + 0.5f);
        q->color = D_80102114;
        q->x0 = cx;
        q->y0 = top;
        q->x1 = right;
        q->y1 = top;
        q->x2 = right;
        q->x3 = cx;
        q->y2 = bottom;
        q->y3 = bottom;
        q->base = D_8012C228 + D_801033E0;
        q->mode = (D_800907C0 & 0x2C00) | 0x300;
        if (D_800907C0 & 0x10000) {
            q++;
        } else {
            func_80015160(q);
        }
        if (!(D_80100130 & 2)) {
            D_8010220C += (s32)(((total + gap) * D_8006D9A8 + 1.5f) * 1.6f);
        } else {
            D_8010220C -= (s32)((gap * D_8006D9A8 + 0.5f) * 1.6f);
        }
        i += step;
    }
}
