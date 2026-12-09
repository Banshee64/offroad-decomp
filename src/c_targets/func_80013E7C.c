/* kmc-flags: -g */
#include "offroad_types.h"
#define _LANGUAGE_C
#define F3DEX_GBI
#include <PR/mbi.h>
#include <PR/gbi.h>

typedef signed char s8;
typedef struct {
    union {
        s32 flags;
        struct {
            s8 uvExtremes; /* cached 2-bit vertex indices of min T, min S, max T, max S */
            u8 palette;
        } b;
    } u;
    s32 uv01;
    s32 uv23;
    u8 unkC[2];
    u16 tile;
    u32 vi01;
    u32 vi23;
} Face;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Point;

typedef struct {
    u8 unk0[0x48];
    s32 *palettes;
    u8 *paletteBase;
    u8 *textureBase;
} FaceModel;

extern Gfx *gDisplayListHead;
extern Vtx *gVtxHead;
extern u8 gDrawAlpha;
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;
extern s32 GfxQuadOffscreen(Point *, Point *, Point *, Point *);
extern s32 GfxQuadBackfacing(Point *, Point *, Point *, Point *);
extern void GfxLoadTileCI4(u8 *, s32, s32, s32, s32, u8 *);

/* Fill one vertex: position, texture coordinates and alpha. The values are
 * evaluated before the vertex pointer is read. */
#define SET_VTX(vp, x, y, z, s, t, a)                                       \
    {                                                                       \
        s32 _x = (x), _y = (y), _z = (z), _s = (s), _t = (t);               \
        (vp)->v.ob[0] = _x;                                                 \
        (vp)->v.ob[1] = _y;                                                 \
        (vp)->v.ob[2] = _z;                                                 \
        (vp)->v.tc[0] = _s;                                                 \
        (vp)->v.tc[1] = _t;                                                 \
        (vp)->v.cn[3] = (a);                                                \
    }

/* Draw one textured quad (or triangle when its first and last corners match). */
void GfxDrawFace(FaceModel *model, Face *face, s32 *verts)
{
    Point *p0;
    Point *p1;
    Point *p2;
    Point *p3;
    s32 n;
    s32 shade;
    s32 o;
    s32 i;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    s16 t;
    u16 us;
    u8 *tex;
    u8 *pal;

    shade = gDrawAlpha;
    if (!(face->u.flags & 0x100)) {
        return;
    }
    n = 4;
    p0 = (Point *)&verts[(face->vi01 & 0xFFFF) * 2];
    p1 = (Point *)&verts[(face->vi01 >> 16) * 2];
    p2 = (Point *)&verts[(face->vi23 & 0xFFFF) * 2];
    p3 = (Point *)&verts[(face->vi23 >> 16) * 2];
    if (p0 == p3) {
        n = 3;
    }
    if (GfxQuadOffscreen(p0, p1, p2, p3) != 0 || GfxQuadBackfacing(p0, p1, p2, p3) != 0) {
        return;
    }
    SET_VTX(&gVtxHead[0], p0->x, p0->y, p0->z, (face->uv01 & 0xFF) << 5, (face->uv01 >> 3) & 0x1FE0, shade);
    SET_VTX(&gVtxHead[1], p1->x, p1->y, p1->z, ((face->uv01 >> 16) & 0xFF) << 5, ((face->uv01 >> 24) & 0xFF) << 5, shade);
    SET_VTX(&gVtxHead[2], p2->x, p2->y, p2->z, (face->uv23 & 0xFF) << 5, (face->uv23 >> 3) & 0x1FE0, shade);
    if (n == 4) {
        SET_VTX(&gVtxHead[3], p3->x, p3->y, p3->z, ((face->uv23 >> 16) & 0xFF) << 5, ((face->uv23 >> 24) & 0xFF) << 5, shade);
    }
    o = face->u.b.uvExtremes & 0xFF;
    if (o == 0) {
        minT = 0x2000;
        minS = 0x2000;
        maxT = 0;
        i = 0;
        maxS = 0;
        for (; i < n; i++) {
            t = gVtxHead[i].v.tc[1];
            us = gVtxHead[i].v.tc[0];
            if (t < minT) {
                minT = t;
                o &= ~0xC0;
                o |= i << 6;
            }
            if (maxT < t) {
                maxT = t;
                o &= ~0xC;
                o |= i << 2;
            }
            if ((s16)us < minS) {
                minS = (s16)us;
                o &= ~0x30;
                o |= i << 4;
            }
            if (maxS < (s16)us) {
                maxS = (s16)us;
                o &= ~3;
                o |= i;
            }
        }
        face->u.flags |= o << 24;
    } else {
        maxS = gVtxHead[o & 3].v.tc[0];
        o >>= 2;
        maxT = gVtxHead[o & 3].v.tc[1];
        o >>= 2;
        minS = gVtxHead[o & 3].v.tc[0];
        o >>= 2;
        minT = gVtxHead[o & 3].v.tc[1];
    }
    tex = model->textureBase;
    pal = model->paletteBase;
    tex += (face->tile << 7);
    pal += model->palettes[face->u.b.palette] * 2;
    GfxLoadTileCI4(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
    if (shade != 0xFF) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, shade);
        gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    }
    if (n == 3) {
        gSPVertex(gDisplayListHead++, gVtxHead, 3, 0);
        gSP1Triangle(gDisplayListHead++, 1, 0, 2, 0);
        gVtxHead += 3;
    } else {
        gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
        gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
        gVtxHead += 4;
    }
    if (shade != 0xFF) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
        gDPSetRenderMode(gDisplayListHead++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    }
}
