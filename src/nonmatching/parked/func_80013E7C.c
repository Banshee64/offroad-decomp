/* Parked non-matching draft: kscore 40 of 321 lines (registers included). Twin of
 * func_80014384; batch sibling func_80014820.
 * 2026-10-22 (pass 27): rebuilt with the inline SetVtx helper that matched
 * func_80015160/func_80015BC8 (int parameters, so the s/t values are stored
 * from sign-extended registers), `o &= mask; o |= bits;` in the min/max loop
 * (keeps o in place, as in func_80014820), and tex/pal pointers computed
 * before the texture-load call.
 * Left: per-vertex scheduling (retail keeps each vertex's D_800971C4 reload
 * after the previous vertex's stores; here it is hoisted) and, as in
 * func_80014820, retail loads textureBase/paletteBase before the palettes
 * table. Body store order inside the helper makes no difference. */
/* kmc-flags: -g */
/* Parked non-matching draft (2026-10-21): kscore 112 of 294 lines, 45 with registers masked. Twin of
 * func_80013E7C.
 * Built from src/nonmatching/func_80014384.c (2026-10-18) plus this pass:
 * - Built with -g (the hazard nops match only with -g).
 * - Each vertex reads D_800971C4 and its inputs into locals before its
 *   stores (retail loads a whole vertex first).
 * - The corner mask is read as a signed byte & 0xFF and shifted
 *   progressively (o >>= 2); the search loop indexes D_800971C4[i] (no +8
 *   pointer giv) and reads tc[0] as u16 compared signed (lhu + sign-extend).
 * - The alpha is a variable (saved register), 0x40 in 80014384 and
 *   D_800D5500 in 80013E7C.
 * Left: retail's frame has 24 more bytes of locals (three phantom pseudos:
 * combine moves a death note to a block label after merging away a
 * register's only set, see 80002E64), Face lands in s3 and the third vertex
 * pointer in s2, and the vertex loads' order inside each vertex. */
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

extern Gfx *D_80103894;
extern Vtx *D_800971C4;
extern u8 D_800D5500;
extern u8 D_8012C170;
extern u8 D_800971CC;
extern u8 D_80102328;
extern s32 func_80014F90(Point *, Point *, Point *, Point *);
extern s32 func_80015084(Point *, Point *, Point *, Point *);
extern void func_80016FC8(u8 *, s32, s32, s32, s32, u8 *);

/* Fill one vertex: position, texture coordinates and alpha. */
static __inline__ void SetVtx(Vtx *v, s32 x, s32 y, s32 z, s32 s, s32 t, s32 a)
{
    v->v.ob[0] = x;
    v->v.ob[1] = y;
    v->v.ob[2] = z;
    v->v.tc[0] = s;
    v->v.tc[1] = t;
    v->v.cn[3] = a;
}

/* Draw one textured quad (or triangle when its first and last corners match). */
void func_80013E7C(FaceModel *model, Face *face, s32 *verts)
{
    Point *p0;
    Point *p1;
    Point *p2;
    Point *p3;
    s32 n;
    s32 x;
    s32 y;
    s32 z;
    s32 uv;
    s32 shade;
    s32 o;
    s32 i;
    Vtx *v;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    s16 t;
    s32 ss;
    s32 tt;
    s16 st;
    u16 us;
    u8 *tex;
    u8 *pal;

    shade = D_800D5500;
    if (!(face->flags & 0x100)) {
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
    if (func_80014F90(p0, p1, p2, p3) != 0 || func_80015084(p0, p1, p2, p3) != 0) {
        return;
    }
    SetVtx(&D_800971C4[0], p0->x, p0->y, p0->z, (face->uv01 & 0xFF) << 5, (face->uv01 >> 3) & 0x1FE0, shade);
    SetVtx(&D_800971C4[1], p1->x, p1->y, p1->z, ((face->uv01 >> 16) & 0xFF) << 5, ((face->uv01 >> 24) & 0xFF) << 5, shade);
    SetVtx(&D_800971C4[2], p2->x, p2->y, p2->z, (face->uv23 & 0xFF) << 5, (face->uv23 >> 3) & 0x1FE0, shade);
    if (n == 4) {
        SetVtx(&D_800971C4[3], p3->x, p3->y, p3->z, ((face->uv23 >> 16) & 0xFF) << 5, ((face->uv23 >> 24) & 0xFF) << 5, shade);
    }
    o = ((s8 *)face)[0] & 0xFF;
    if (o == 0) {
        minT = 0x2000;
        minS = 0x2000;
        maxT = 0;
        i = 0;
        maxS = 0;
        for (; i < n; i++) {
            t = D_800971C4[i].v.tc[1];
            us = D_800971C4[i].v.tc[0];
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
        face->flags |= o << 24;
    } else {
        maxS = D_800971C4[o & 3].v.tc[0];
        o >>= 2;
        maxT = D_800971C4[o & 3].v.tc[1];
        o >>= 2;
        minS = D_800971C4[o & 3].v.tc[0];
        o >>= 2;
        minT = D_800971C4[o & 3].v.tc[1];
    }
    tex = model->textureBase + (face->tile << 7);
    pal = model->paletteBase + model->palettes[((u8 *)face)[1]] * 2;
    func_80016FC8(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
    if (shade != 0xFF) {
        gDPSetPrimColor(D_80103894++, 0xFF, 0xFF, D_8012C170, D_800971CC, D_80102328, shade);
        gDPSetRenderMode(D_80103894++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    }
    if (n == 3) {
        gSPVertex(D_80103894++, D_800971C4, 3, 0);
        gSP1Triangle(D_80103894++, 1, 0, 2, 0);
        D_800971C4 += 3;
    } else {
        gSPVertex(D_80103894++, D_800971C4, 4, 0);
        gSP2Triangles(D_80103894++, 1, 0, 3, 0, 1, 3, 2, 0);
        D_800971C4 += 4;
    }
    if (shade != 0xFF) {
        gDPSetPrimColor(D_80103894++, 0xFF, 0xFF, D_8012C170, D_800971CC, D_80102328, 0xFF);
        gDPSetRenderMode(D_80103894++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    }
}
