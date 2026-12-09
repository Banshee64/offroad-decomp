/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    u8 unkC[0x48 - 0xC];
} SkyView; /* 0x48 bytes */

typedef struct {
    u32 flags;
    u32 palette;
    s32 x0, y0;
    s32 x1, y1;
    s32 x2, y2;
    s32 x3, y3;
    u32 word28, word2C, word30, word34;
    u32 texture;
} SkyQuad; /* 0x3C bytes */

extern s32 gViewIndex;
extern SkyView gCameras[];
extern float gCameraRoadClearance[];
extern float gSkyPitchScale;
extern u32 gSkyTexture;
extern SkyQuad gSkyQuads[];
extern float AngleSinLerp(s32);
extern float AngleSinCosLerp(s32, float *);
extern void GfxDrawSprite(SkyQuad *);

/* Draw the scrolling backdrop: an optional fill strip below the horizon and
   four pairs of 256x256 texture quads rotated by the view roll. */
void SkyDraw(s32 mode)
{
    float v[8];
    float c;
    float s;
    float pitch;
    SkyQuad *q;
    SkyQuad *fill;
    s32 i;
    s32 row;
    s32 n;
    s16 t;
    s32 base;
    s16 tex;
    s16 x;
    s16 y;

    /* s first holds the scroll position, then the pitch sine. */
    s = (float)gCameras[gViewIndex].unk4 * 3.5762787e-7f;
    s /= 2.0f;
    pitch = AngleSinLerp(gCameras[gViewIndex].unk0);
    tex = s;
    s = pitch;
    if (mode == 1) {
        n = (s * 5512.0f + gCameraRoadClearance[gViewIndex]) * 8.0f * gSkyPitchScale;
    } else if (mode == 2) {
        n = (s * 11024.0f + gCameraRoadClearance[gViewIndex]) * 4.0f * gSkyPitchScale;
    } else {
        n = (s * 63679.0f + gCameraRoadClearance[gViewIndex]) * gSkyPitchScale;
    }
    t = tex - 0x180;
    base = t & 0xFF00;
    x = base - t - 0x180;
    tex = base;
    while (tex < 0) {
        tex += 0x300;
    }
    while (tex >= 0x300) {
        tex -= 0x300;
    }
    y = n - 0x30;
    if (mode == 1) {
        if (y > 0x90) {
            y = 0x90;
        } else if (y < -0x130) {
            y = -0x130;
        }
    } else {
        if (y > 0x30) {
            y = 0x30;
        } else if (y < -0xA0) {
            y = -0xA0;
        }
    }
    s = AngleSinCosLerp(-gCameras[gViewIndex].unk8, &c);
    y -= 200;
    v[0] = y * c;
    v[2] = s * 288.0f;
    v[1] = v[0] - v[2] + 200.0f;
    v[3] = v[0] + v[2] + 200.0f;
    if (v[1] > 0.0f || v[3] > 0.0f) {
        fill = &gSkyQuads[8];
        if (v[1] < 0.0f) {
            v[1] = 0.0f;
        } else if (v[3] < 0.0f) {
            v[3] = 0.0f;
        }
        fill->x0 = 0;
        fill->y0 = 0;
        fill->x1 = 0x200;
        fill->y1 = 0;
        fill->x2 = 0x200;
        fill->x3 = 0;
        fill->y2 = (s32)v[3] + 2;
        fill->y3 = (s32)v[1] + 2;
        GfxDrawSprite(fill);
    }
    for (i = 0, q = gSkyQuads; i < 4; i++) {
        v[0] = x;
        v[1] = y;
        v[2] = x + 0x100;
        v[3] = y;
        v[4] = x + 0x100;
        v[5] = y + 0x100;
        v[6] = x;
        v[7] = y + 0x100;
        q->x0 = (s32)(v[0] * c - v[1] * s) + 256;
        q->y0 = (s32)(v[1] * c + v[0] * s) + 200;
        q->x1 = (s32)(v[2] * c - v[3] * s) + 256;
        q->y1 = (s32)(v[3] * c + v[2] * s) + 200;
        q->x2 = (s32)(v[4] * c - v[5] * s) + 256;
        q->y2 = (s32)(v[5] * c + v[4] * s) + 200;
        q->x3 = (s32)(v[6] * c - v[7] * s) + 256;
        q->y3 = (s32)(v[7] * c + v[6] * s) + 200;
        row = tex >> 8;
        q->texture = gSkyTexture + row * 0x4D00;
        GfxDrawSprite(q++);
        v[1] += 256.0f;
        v[3] += 256.0f;
        v[5] += 256.0f;
        v[7] += 256.0f;
        q->x0 = (s32)(v[0] * c - v[1] * s) + 256;
        q->y0 = (s32)(v[1] * c + v[0] * s) + 200;
        q->x1 = (s32)(v[2] * c - v[3] * s) + 256;
        q->y1 = (s32)(v[3] * c + v[2] * s) + 200;
        q->x2 = (s32)(v[4] * c - v[5] * s) + 256;
        q->y2 = (s32)(v[5] * c + v[4] * s) + 200;
        q->x3 = (s32)(v[6] * c - v[7] * s) + 256;
        q->y3 = (s32)(v[7] * c + v[6] * s) + 200;
        q->texture = gSkyTexture + 0xE700;
        if (mode != 0) {
            q->texture += (s32)(row * 13440.0f);
        }
        GfxDrawSprite(q++);
        x += 0x100;
        tex += 0x100;
        if (tex >= 0x300) {
            tex -= 0x300;
        }
    }
}
