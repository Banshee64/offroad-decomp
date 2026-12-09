/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
#define _LANGUAGE_C
#define F3DEX_GBI
#include <PR/mbi.h>
#include <PR/gbi.h>

/* Screen-space textured quad: four corners (x right, y down) and per-corner
 * texture coordinates (st[i][3] = s, st[i][2] = t). */
typedef struct {
    s32 flags;
    u8 *palette;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 x3;
    s32 y3;
    u8 st[4][4];
    u8 *texture;
} Sprite;

extern s32 gScreenBlanked;
extern Gfx *gDisplayListHead;
extern Vtx *gVtxHead;
extern float gFocalLength;
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;
extern void GfxDrawFlatQuad();
extern void GfxDrawSpriteCI8(Sprite *);
extern void GfxLoadTileCI4(u8 *, s32, s32, s32, s32, u8 *);

/* Fill one vertex: position, texture coordinates and opaque alpha. */
static __inline__ void SetVtx(Vtx *v, s32 x, s32 y, s32 z, s32 s, s32 t)
{
    v->v.ob[0] = x;
    v->v.ob[1] = y;
    v->v.ob[2] = z;
    v->v.tc[0] = s;
    v->v.tc[1] = t;
    v->v.cn[3] = 0xFF;
}

/* Draw a screen-space textured quad as a strip of quads, each small enough for
 * one texture load (at most 0x708 texels per strip). */
void GfxDrawSprite(Sprite *spr)
{
    s32 s[4];
    s32 t[4];
    s32 i;
    s32 k;
    s32 minX;
    s32 maxX;
    s32 minY;
    s32 maxY;
    s32 w;
    s32 h;
    s32 rows;
    s32 n;
    s32 dt;
    s32 dya;
    s32 dyb;
    s32 dxa;
    s32 dxb;
    s16 xa;
    s16 xb;
    s16 ya;
    s16 yb;
    s16 ta;
    s16 nxa;
    s16 nxb;
    s16 nya;
    s16 nyb;
    s16 tb;
    s16 s0;
    s16 s1;
    u8 *texture;
    u8 *palette;

    if (gScreenBlanked != 0) {
        return;
    }
    if (!(spr->flags & 0x100)) {
        GfxDrawFlatQuad();
        return;
    }
    if (spr->flags & 0x4000) {
        GfxDrawSpriteCI8(spr);
        return;
    }
    texture = spr->texture;
    palette = spr->palette;
    if ((u32)(texture - 0x80000000) > 0x400000 || (u32)(palette - 0x80000000) > 0x400000) {
        return;
    }
    if ((s32)texture & 7 || (s32)palette & 7) {
        return;
    }
    minX = maxX = spr->x0;
    if (spr->x1 < minX) minX = spr->x1;
    if (maxX < spr->x1) maxX = spr->x1;
    if (spr->x2 < minX) minX = spr->x2;
    if (maxX < spr->x2) maxX = spr->x2;
    if (spr->x3 < minX) minX = spr->x3;
    if (maxX < spr->x3) maxX = spr->x3;
    minY = maxY = spr->y0;
    if (spr->y1 < minY) minY = spr->y1;
    if (maxY < spr->y1) maxY = spr->y1;
    if (spr->y2 < minY) minY = spr->y2;
    if (maxY < spr->y2) maxY = spr->y2;
    if (spr->y3 < minY) minY = spr->y3;
    if (maxY < spr->y3) maxY = spr->y3;
    if (minX > 0x200 || maxX < 0) {
        return;
    }
    if (minY > 0x190 || maxY < 0) {
        return;
    }
    if (spr->flags & 0x200) {
        for (i = 0; i < 4; i++) {
            s[i] = spr->st[i][3];
            t[i] = spr->st[i][2];
        }
    } else {
        for (i = 0; i < 4; i++) {
            s[i] = spr->st[i][3] * 0.625f;
            t[i] = spr->st[i][2] * 0.6f;
        }
    }
    w = (s[1] - s[0] < 0 ? s[0] - s[1] : s[1] - s[0]) + 1;
    h = (t[2] - t[1] < 0 ? t[1] - t[2] : t[2] - t[1]) + 1;
    w += w & 1;
    w >>= 1;
    rows = 0x708 / ((w + 7) & ~7);
    n = h / rows;
    if (h % rows != 0) {
        n++;
    }
    dya = ((spr->y3 - spr->y0) << 5) / n;
    dyb = ((spr->y2 - spr->y1) << 5) / n;
    dxa = ((spr->x3 - spr->x0) << 5) / n;
    dxb = ((spr->x2 - spr->x1) << 5) / n;
    if ((dya == 0 || dyb == 0) && n >= 2) {
        return;
    }
    xa = (spr->x0 - 0x100) << 5;
    xb = (spr->x1 - 0x100) << 5;
    ya = (0xC8 - spr->y0) << 5;
    dt = (h << 5) / n;
    yb = (0xC8 - spr->y1) << 5;
    s0 = s[0] << 5;
    s1 = s[1] << 5;
    ta = t[0] << 5;
    if (!(spr->flags & 0x1000)) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    for (k = 0; k < n - 1; k++) {
        nxb = xb + dxb;
        nxa = xa + dxa;
        nyb = yb - dyb;
        nya = ya - dya;
        tb = ta + dt;
        if (s0 < s1) {
            minX = s0 >> 5;
            maxX = s1 >> 5;
        } else {
            minX = s1 >> 5;
            maxX = s0 >> 5;
        }
        if (ta < tb) {
            minY = ta >> 5;
            maxY = tb >> 5;
        } else {
            minY = tb >> 5;
            maxY = ta >> 5;
        }
        SetVtx(&gVtxHead[0], xa >> 5, ya >> 5, gFocalLength, s0, ta);
        SetVtx(&gVtxHead[1], xb >> 5, yb >> 5, gFocalLength, s1, ta);
        SetVtx(&gVtxHead[2], nxb >> 5, nyb >> 5, gFocalLength, s1, tb);
        SetVtx(&gVtxHead[3], nxa >> 5, nya >> 5, gFocalLength, s0, tb);
        GfxLoadTileCI4(texture, minY, minX, maxY, maxX, palette);
        gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
        gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
        gVtxHead += 4;
        xa = nxa;
        xb = nxb;
        ya = nya;
        yb = nyb;
        ta = tb;
    }
    nxb = (spr->x2 - 0x100) << 5;
    nxa = (spr->x3 - 0x100) << 5;
    nyb = (0xC8 - spr->y2) << 5;
    nya = (0xC8 - spr->y3) << 5;
    tb = t[3] << 5;
    if (s0 < s1) {
        minX = s0 >> 5;
        maxX = s1 >> 5;
    } else {
        minX = s1 >> 5;
        maxX = s0 >> 5;
    }
    if (ta < tb) {
        minY = ta >> 5;
        maxY = tb >> 5;
    } else {
        minY = tb >> 5;
        maxY = ta >> 5;
    }
    SetVtx(&gVtxHead[0], xa >> 5, ya >> 5, gFocalLength, s0, ta);
    SetVtx(&gVtxHead[1], xb >> 5, yb >> 5, gFocalLength, s1, ta);
    SetVtx(&gVtxHead[2], nxb >> 5, nyb >> 5, gFocalLength, s1, tb);
    SetVtx(&gVtxHead[3], nxa >> 5, nya >> 5, gFocalLength, s0, tb);
    GfxLoadTileCI4(texture, minY, minX, maxY, maxX, palette);
    gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
    gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
    gVtxHead += 4;
}
