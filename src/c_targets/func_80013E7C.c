/* kmc-flags: -g */
#include "offroad_draw.h"
#define _LANGUAGE_C
#define F3DEX_GBI
#include <PR/mbi.h>
#include <PR/gbi.h>

typedef signed char s8;
extern Gfx *gDisplayListHead;
extern Vtx *gVtxHead;
extern u8 gDrawAlpha;
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;
extern s32 GfxQuadOffscreen(DrawVertex *, DrawVertex *, DrawVertex *, DrawVertex *);
extern s32 GfxQuadBackfacing(DrawVertex *, DrawVertex *, DrawVertex *, DrawVertex *);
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

/* Draw one textured quad (or triangle when its first and last corners match).
 * The owner's words 0x48/0x4C/0x50 are its palette-offset table, palette base
 * and image base (SceneObject paletteTable/paletteBase/imageBase): face byte 1 picks a table
 * entry, doubled onto the palette base; the face row selects a 128-byte
 * CI4 image row. Vertex fields are 3 * index, so * 2 words reach the
 * index's 0x18-byte projected vertex. */
void GfxDrawFace(SceneObject *owner, DrawFace *face, s32 *verts)
{
    DrawVertex *p0;
    DrawVertex *p1;
    DrawVertex *p2;
    DrawVertex *p3;
    s32 n;
    s32 shade;
    s32 extremes;
    s32 i;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    s16 texT;
    u16 texS;
    u8 *tex;
    u8 *pal;

    shade = gDrawAlpha;
    if (!(face->flags & 0x100)) {
        return;
    }
    n = 4;
    p0 = (DrawVertex *)&verts[(face->vert01 & 0xFFFF) * 2];
    p1 = (DrawVertex *)&verts[(face->vert01 >> 16) * 2];
    p2 = (DrawVertex *)&verts[(face->vert23 & 0xFFFF) * 2];
    p3 = (DrawVertex *)&verts[(face->vert23 >> 16) * 2];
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
    extremes = FACE_UV_EXTREMES(face) & 0xFF;
    if (extremes == 0) {
        minT = 0x2000;
        minS = 0x2000;
        maxT = 0;
        i = 0;
        maxS = 0;
        for (; i < n; i++) {
            texT = gVtxHead[i].v.tc[1];
            texS = gVtxHead[i].v.tc[0];
            if (texT < minT) {
                minT = texT;
                extremes &= ~0xC0;
                extremes |= i << 6;
            }
            if (maxT < texT) {
                maxT = texT;
                extremes &= ~0xC;
                extremes |= i << 2;
            }
            if ((s16)texS < minS) {
                minS = (s16)texS;
                extremes &= ~0x30;
                extremes |= i << 4;
            }
            if (maxS < (s16)texS) {
                maxS = (s16)texS;
                extremes &= ~3;
                extremes |= i;
            }
        }
        face->flags |= extremes << 24;
    } else {
        maxS = gVtxHead[extremes & 3].v.tc[0];
        extremes >>= 2;
        maxT = gVtxHead[extremes & 3].v.tc[1];
        extremes >>= 2;
        minS = gVtxHead[extremes & 3].v.tc[0];
        extremes >>= 2;
        minT = gVtxHead[extremes & 3].v.tc[1];
    }
    tex = (u8 *)owner->imageBase;
    pal = (u8 *)owner->paletteBase;
    tex += (face->row << 7);
    pal += ((s32 *)owner->paletteTable)[FACE_PALETTE(face)] * 2;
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
