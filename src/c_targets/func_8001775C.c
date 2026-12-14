/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_draw.h"

extern s32 gViewIndex;
extern Camera gCameras[];
extern float gCameraRoadClearance[];
extern float gSkyPitchScale;
extern u32 gSkyTexture;
extern DrawBlit gSkyQuads[];
extern float AngleSinLerp(s32);
extern float AngleSinCosLerp(s32, float *);
extern void GfxDrawSprite(DrawBlit *);

/* Draw the scrolling backdrop: an optional fill strip below the horizon and
   four pairs of 256x256 texture quads rotated by the view roll. */
void SkyDraw(s32 mode)
{
    float corners[8];
    float rollCos;
    float s;
    float pitch;
    DrawBlit *quad;
    DrawBlit *fill;
    s32 i;
    s32 row;
    s32 n;
    s16 t;
    s32 base;
    s16 tex;
    s16 x;
    s16 y;

    /* s first holds the scroll position, then the pitch sine. */
    s = (float)gCameras[gViewIndex].angle[1] * 3.5762787e-7f;
    s /= 2.0f;
    pitch = AngleSinLerp(gCameras[gViewIndex].angle[0]);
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
    s = AngleSinCosLerp(-gCameras[gViewIndex].angle[2], &rollCos);
    y -= 200;
    corners[0] = y * rollCos;
    corners[2] = s * 288.0f;
    corners[1] = corners[0] - corners[2] + 200.0f;
    corners[3] = corners[0] + corners[2] + 200.0f;
    if (corners[1] > 0.0f || corners[3] > 0.0f) {
        fill = &gSkyQuads[8];
        if (corners[1] < 0.0f) {
            corners[1] = 0.0f;
        } else if (corners[3] < 0.0f) {
            corners[3] = 0.0f;
        }
        fill->x0 = 0;
        fill->y0 = 0;
        fill->x1 = 0x200;
        fill->y1 = 0;
        fill->x2 = 0x200;
        fill->x3 = 0;
        fill->y2 = (s32)corners[3] + 2;
        fill->y3 = (s32)corners[1] + 2;
        GfxDrawSprite(fill);
    }
    for (i = 0, quad = gSkyQuads; i < 4; i++) {
        corners[0] = x;
        corners[1] = y;
        corners[2] = x + 0x100;
        corners[3] = y;
        corners[4] = x + 0x100;
        corners[5] = y + 0x100;
        corners[6] = x;
        corners[7] = y + 0x100;
        quad->x0 = (s32)(corners[0] * rollCos - corners[1] * s) + 256;
        quad->y0 = (s32)(corners[1] * rollCos + corners[0] * s) + 200;
        quad->x1 = (s32)(corners[2] * rollCos - corners[3] * s) + 256;
        quad->y1 = (s32)(corners[3] * rollCos + corners[2] * s) + 200;
        quad->x2 = (s32)(corners[4] * rollCos - corners[5] * s) + 256;
        quad->y2 = (s32)(corners[5] * rollCos + corners[4] * s) + 200;
        quad->x3 = (s32)(corners[6] * rollCos - corners[7] * s) + 256;
        quad->y3 = (s32)(corners[7] * rollCos + corners[6] * s) + 200;
        row = tex >> 8;
        quad->texture = gSkyTexture + row * 0x4D00;
        GfxDrawSprite(quad++);
        corners[1] += 256.0f;
        corners[3] += 256.0f;
        corners[5] += 256.0f;
        corners[7] += 256.0f;
        quad->x0 = (s32)(corners[0] * rollCos - corners[1] * s) + 256;
        quad->y0 = (s32)(corners[1] * rollCos + corners[0] * s) + 200;
        quad->x1 = (s32)(corners[2] * rollCos - corners[3] * s) + 256;
        quad->y1 = (s32)(corners[3] * rollCos + corners[2] * s) + 200;
        quad->x2 = (s32)(corners[4] * rollCos - corners[5] * s) + 256;
        quad->y2 = (s32)(corners[5] * rollCos + corners[4] * s) + 200;
        quad->x3 = (s32)(corners[6] * rollCos - corners[7] * s) + 256;
        quad->y3 = (s32)(corners[7] * rollCos + corners[6] * s) + 200;
        quad->texture = gSkyTexture + 0xE700;
        if (mode != 0) {
            quad->texture += (s32)(row * 13440.0f);
        }
        GfxDrawSprite(quad++);
        x += 0x100;
        tex += 0x100;
        if (tex >= 0x300) {
            tex -= 0x300;
        }
    }
}
