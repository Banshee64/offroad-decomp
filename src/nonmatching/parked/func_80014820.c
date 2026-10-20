/* Parked non-matching draft (2026-10-22): kscore 8 of 475 lines (register
 * names included). Batch path of the 80013E7C/80014384 face renderers.
 * Findings:
 * - Face fields are read as whole words (uv01, uv23, tex, vi01, vi23) and
 *   narrowed later by combine to lbu/lhu; loop.c then bases its face giv at
 *   face+0xC (combine_givs merges every address giv into the last one
 *   found), as retail does. Byte/halfword fields give a face+1 giv instead.
 * - Vertex indices are signed int / 3 of the 16-bit halves.
 * - The batch loop loads x/y/z into locals before the vertex stores; the
 *   remaining-vertex count shares a variable with the face's corner count.
 * - `o &= mask; o |= bits;` keeps o's register in the min/max loop.
 * - The texture-load call through a small inline wrapper (texture and
 *   palette pointers as parameters) gives retail's t0/t1 for them.
 * Left: retail loads textureBase/paletteBase before the shifts and the
 *   palettes table; here they come after the palettes load (sched1 order).
 *   The twins show the same difference at the same call. */
/* kmc-flags: -g */
#include "offroad_types.h"
#define _LANGUAGE_C
#define F3DEX_GBI
#include <PR/mbi.h>
#include <PR/gbi.h>

typedef signed char s8;

typedef struct {
    s32 flags;
    s32 uv01;
    s32 uv23;
    s32 tex;
    s32 vi01;
    s32 vi23;
} Face;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 unkC[3];
} Point;

typedef struct {
    u8 unk0[0x1C];
    s32 lastVert;
    u8 unk20[8];
    s32 lastFace;
    Face *faces;
} Mesh;

typedef struct {
    u8 unk0[0x48];
    s32 *palettes;
    u8 *paletteBase;
    u8 *textureBase;
} FaceModel;

extern Gfx *D_80103894;
extern Vtx *D_800971C4;
extern u8 D_800D5500;
extern u8 D_8012C170;
extern u8 D_800971CC;
extern u8 D_80102328;
extern s32 func_80014F90(Point *, Point *, Point *, Point *);
extern s32 func_80015084(Point *, Point *, Point *, Point *);
extern void func_80016FC8(u8 *, s32, s32, s32, s32, u8 *);

static __inline__ void LoadFaceTexture(u8 *tex, s32 minT, s32 minS, s32 maxT, s32 maxS, u8 *pal)
{
    func_80016FC8(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
}

/* Draw a whole mesh: upload its vertices in batches of 32, then set each
 * visible face's texture coordinates and draw it. */
void func_80014820(FaceModel *model, Mesh *mesh, Point *pts)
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
    Face *face;
    Point *p0;
    Point *p1;
    Point *p2;
    Point *p3;
    s32 o;
    s32 x;
    s32 y;
    s32 z;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;

    base = 0;
    n = mesh->lastVert + 1;
    alpha = D_800D5500;
    while (n != 0) {
        cnt = 32;
        if (n < 33) {
            cnt = n;
        }
        for (j = 0; j < cnt; j++) {
            x = pts[j + base].x;
            y = pts[j + base].y;
            z = pts[j + base].z;
            D_800971C4[j].v.tc[0] = 0;
            D_800971C4[j].v.tc[1] = 0;
            D_800971C4[j].v.ob[0] = x;
            D_800971C4[j].v.ob[1] = y;
            D_800971C4[j].v.ob[2] = z;
            D_800971C4[j].v.cn[3] = alpha;
        }
        n -= cnt;
        gSPVertex(D_80103894++, D_800971C4, cnt, base);
        D_800971C4 += cnt;
        base += cnt;
    }
    if (alpha != 0xFF) {
        gDPPipeSync(D_80103894++);
        gDPSetPrimColor(D_80103894++, 0xFF, 0xFF, D_8012C170, D_800971CC, D_80102328, alpha);
        gDPSetRenderMode(D_80103894++, 0x504240, 0);
    }
    i = 0;
    face = mesh->faces;
    for (; i <= mesh->lastFace; i++, face++) {
        n = 4;
        if (!(face->flags & 0x100)) {
            continue;
        }
        i0 = (face->vi01 & 0xFFFF) / 3;
        i1 = ((face->vi01 >> 16) & 0xFFFF) / 3;
        i2 = (face->vi23 & 0xFFFF) / 3;
        i3 = ((face->vi23 >> 16) & 0xFFFF) / 3;
        p0 = &pts[i0];
        p1 = &pts[i1];
        p2 = &pts[i2];
        p3 = &pts[i3];
        if (p0 == p3) {
            n = 3;
        }
        if (func_80014F90(p0, p1, p2, p3) != 0 || func_80015084(p0, p1, p2, p3) != 0) {
            continue;
        }
        s[0] = (face->uv01 & 0xFF) << 5;
        t[0] = ((face->uv01 >> 8) & 0xFF) << 5;
        gSPModifyVertex(D_80103894++, i0, G_MWO_POINT_ST, (s[0] << 16) | t[0]);
        s[1] = ((face->uv01 >> 16) & 0xFF) << 5;
        t[1] = ((face->uv01 >> 24) & 0xFF) << 5;
        gSPModifyVertex(D_80103894++, i1, G_MWO_POINT_ST, (s[1] << 16) | t[1]);
        s[2] = (face->uv23 & 0xFF) << 5;
        t[2] = ((face->uv23 >> 8) & 0xFF) << 5;
        gSPModifyVertex(D_80103894++, i2, G_MWO_POINT_ST, (s[2] << 16) | t[2]);
        if (n == 4) {
            s[3] = ((face->uv23 >> 16) & 0xFF) << 5;
            t[3] = ((face->uv23 >> 24) & 0xFF) << 5;
            gSPModifyVertex(D_80103894++, i3, G_MWO_POINT_ST, (s[3] << 16) | t[3]);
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
        LoadFaceTexture(model->textureBase + ((face->tex & 0xFFFF) << 7), minT, minS, maxT, maxS, model->paletteBase + model->palettes[(face->flags >> 16) & 0xFF] * 2);
        if (n == 3) {
            gSP1Triangle(D_80103894++, i1, i0, i2, 0);
        } else {
            gSP2Triangles(D_80103894++, i1, i0, i3, 0, i1, i3, i2, 0);
        }
    }
    if (alpha != 0xFF) {
        gDPPipeSync(D_80103894++);
        gDPSetPrimColor(D_80103894++, 0xFF, 0xFF, D_8012C170, D_800971CC, D_80102328, 0xFF);
        gDPSetRenderMode(D_80103894++, 0xF0A7008, 0);
    }
}
