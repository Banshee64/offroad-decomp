/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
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

/* Draw a whole mesh: upload its vertices in batches of 32, then set each
 * visible face's texture coordinates and draw it. ObjDrawWheel calls it only
 * when the LOD's last vertex index is below 32 (one cache load, faces patch
 * their ST with gSPModifyVertex) and passes the LOD record minus 0x1C, so the
 * SceneModel's lastVert..faces are that LOD. Face fields as in GfxDrawFace;
 * retail divides the vertex offsets as signed words, hence the (s32) casts. */
void GfxDrawMesh(SceneObject *owner, SceneModel *mesh, DrawVertex *pts)
{
    s32 alpha;
    s32 i;
    s32 i0;
    s32 i1;
    s32 i2;
    s32 i3;
    s16 s[4];
    s16 t[4];
    s32 base;
    s32 cnt;
    s32 n;
    s32 j;
    DrawFace *face;
    DrawVertex *p0;
    DrawVertex *p1;
    DrawVertex *p2;
    DrawVertex *p3;
    s32 o;
    s32 x;
    s32 y;
    s32 z;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    u8 *tex;
    u8 *pal;

    base = 0;
    n = mesh->lastVert + 1;
    alpha = gDrawAlpha;
    while (n != 0) {
        cnt = 32;
        if (n < 33) {
            cnt = n;
        }
        for (j = 0; j < cnt; j++) {
            x = pts[j + base].x;
            y = pts[j + base].y;
            z = pts[j + base].z;
            gVtxHead[j].v.tc[0] = 0;
            gVtxHead[j].v.tc[1] = 0;
            gVtxHead[j].v.ob[0] = x;
            gVtxHead[j].v.ob[1] = y;
            gVtxHead[j].v.ob[2] = z;
            gVtxHead[j].v.cn[3] = alpha;
        }
        n -= cnt;
        gSPVertex(gDisplayListHead++, gVtxHead, cnt, base);
        gVtxHead += cnt;
        base += cnt;
    }
    if (alpha != 0xFF) {
        gDPPipeSync(gDisplayListHead++);
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, alpha);
        gDPSetRenderMode(gDisplayListHead++, 0x504240, 0);
    }
    i = 0;
    face = mesh->faces;
    for (; i <= mesh->lastFace; i++, face++) {
        n = 4;
        if (!(face->flags & 0x100)) {
            continue;
        }
        i0 = ((s32)face->vert01 & 0xFFFF) / 3;
        i1 = (((s32)face->vert01 >> 16) & 0xFFFF) / 3;
        i2 = ((s32)face->vert23 & 0xFFFF) / 3;
        i3 = (((s32)face->vert23 >> 16) & 0xFFFF) / 3;
        p0 = &pts[i0];
        p1 = &pts[i1];
        p2 = &pts[i2];
        p3 = &pts[i3];
        if (p0 == p3) {
            n = 3;
        }
        if (GfxQuadOffscreen(p0, p1, p2, p3) != 0 || GfxQuadBackfacing(p0, p1, p2, p3) != 0) {
            continue;
        }
        s[0] = (face->uv01 & 0xFF) << 5;
        t[0] = ((face->uv01 >> 8) & 0xFF) << 5;
        gSPModifyVertex(gDisplayListHead++, i0, G_MWO_POINT_ST, (s[0] << 16) | t[0]);
        s[1] = ((face->uv01 >> 16) & 0xFF) << 5;
        t[1] = ((face->uv01 >> 24) & 0xFF) << 5;
        gSPModifyVertex(gDisplayListHead++, i1, G_MWO_POINT_ST, (s[1] << 16) | t[1]);
        s[2] = (face->uv23 & 0xFF) << 5;
        t[2] = ((face->uv23 >> 8) & 0xFF) << 5;
        gSPModifyVertex(gDisplayListHead++, i2, G_MWO_POINT_ST, (s[2] << 16) | t[2]);
        if (n == 4) {
            s[3] = ((face->uv23 >> 16) & 0xFF) << 5;
            t[3] = ((face->uv23 >> 24) & 0xFF) << 5;
            gSPModifyVertex(gDisplayListHead++, i3, G_MWO_POINT_ST, (s[3] << 16) | t[3]);
        }
        o = (face->flags >> 24) & 0xFF;
        if (o == 0) {
            minT = 0x2000;
            minS = 0x2000;
            maxT = 0;
            j = 0;
            maxS = 0;
            for (; j < n; j++) {
                if (t[j] < minT) {
                    minT = t[j];
                    o &= ~0xC0;
                    o |= j << 6;
                }
                if (maxT < t[j]) {
                    maxT = t[j];
                    o &= ~0xC;
                    o |= j << 2;
                }
                if (s[j] < minS) {
                    minS = s[j];
                    o &= ~0x30;
                    o |= j << 4;
                }
                if (maxS < s[j]) {
                    maxS = s[j];
                    o &= ~3;
                    o |= j;
                }
            }
            face->flags |= o << 24;
        } else {
            maxS = s[o & 3];
            o >>= 2;
            maxT = t[o & 3];
            o >>= 2;
            minS = s[o & 3];
            o >>= 2;
            minT = t[o & 3];
        }
        tex = (u8 *)owner->imageBase;
        pal = (u8 *)owner->paletteBase;
        tex += (FACE_NORMAL_ROW(face) & 0xFFFF) << 7;
        pal += ((s32 *)owner->paletteTable)[(face->flags >> 16) & 0xFF] * 2;
        GfxLoadTileCI4(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
        if (n == 3) {
            gSP1Triangle(gDisplayListHead++, i1, i0, i2, 0);
        } else {
            gSP2Triangles(gDisplayListHead++, i1, i0, i3, 0, i1, i3, i2, 0);
        }
    }
    if (alpha != 0xFF) {
        gDPPipeSync(gDisplayListHead++);
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
        gDPSetRenderMode(gDisplayListHead++, 0xF0A7008, 0);
    }
}
