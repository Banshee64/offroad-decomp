/* Flat-coloured screen quad (1,104 bytes incl. one padding word). Matching notes:
 * - The corners were once a const field; the plain shared DrawBlit compiles
 *   to the same code (x3 is kept from the min/max code).
 * - Each alpha byte store (QImode, varying address) makes CSE drop memory,
 *   so the vertex pointer and the depth are reloaded per vertex.
 * - The depth is converted through an int (`(s32)z`): an SI fix result is a
 *   birthing insn, so each trunc sits next to its store.
 * - x0..x2 are loaded together and offset in place (set twice, so not
 *   pulled down to their stores).
 * - Vertices 1..3 read the depth into their own float (z1..z3) before the
 *   vertex's first store: the load is then emitted before the pointer
 *   reload, and sched's luid tie-break keeps retail's depth-first order.
 * - The colour channels r, g, b are computed right after the colour load
 *   (retail's v0/v1 packing order). */
/* OFFROAD_TRAILING_ZERO_PADDING */
/* kmc-flags: -g */
#include "offroad_draw.h"
#define _LANGUAGE_C
#define F3DEX_GBI
#include <PR/mbi.h>
#include <PR/gbi.h>

extern s32 gScreenBlanked;
extern float gFocalLength;
extern u16 gDefaultQuadColor;
extern Vtx *gVtxHead;
extern Gfx *gDisplayListHead;
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;

/* Draw a flat-coloured screen quad, skipped when fully off screen. */
void GfxDrawFlatQuad(DrawBlit *quad)
{
    u16 *color;
    s32 minx, maxx, miny, maxy;
    s32 x0, x1, x2, x3, y0, y1, y2, y3;
    u32 rgba5551, r, g, b;
    s32 alpha;
    float z1, z2, z3;

    if (gScreenBlanked != 0) {
        return;
    }
    color = (u16 *)quad->palette + BLIT_COLOR_INDEX(quad);
    if ((u32)color - 0x80000000 > 0x400000) {
        color = &gDefaultQuadColor;
    }
    minx = maxx = quad->x0;
    if (quad->x1 < minx) minx = quad->x1;
    if (maxx < quad->x1) maxx = quad->x1;
    if (quad->x2 < minx) minx = quad->x2;
    if (maxx < quad->x2) maxx = quad->x2;
    x3 = quad->x3;
    if (x3 < minx) minx = x3;
    if (maxx < x3) maxx = x3;
    y0 = quad->y0;
    miny = maxy = y0;
    y1 = quad->y1;
    if (y1 < miny) miny = y1;
    if (maxy < y1) maxy = y1;
    y2 = quad->y2;
    if (y2 < miny) miny = y2;
    if (maxy < y2) maxy = y2;
    y3 = quad->y3;
    if (y3 < miny) miny = y3;
    if (maxy < y3) maxy = y3;
    if (minx > 512 || maxx < 0) {
        return;
    }
    if (miny > 400 || maxy < 0) {
        return;
    }
    x0 = quad->x0;
    x1 = quad->x1;
    x2 = quad->x2;
    x0 -= 256;
    x1 -= 256;
    x2 -= 256;
    alpha = (quad->flags & 0x2000) ? 0x80 : 0xFF;
    rgba5551 = *color;
    r = (rgba5551 >> 11) << 3;
    g = ((rgba5551 >> 6) & 0x1F) << 3;
    b = ((rgba5551 >> 1) & 0x1F) << 3;
    gVtxHead[0].v.ob[0] = x0;
    gVtxHead[0].v.ob[1] = 200 - y0;
    gVtxHead[0].v.ob[2] = (s32)gFocalLength;
    gVtxHead[0].v.tc[0] = 0;
    gVtxHead[0].v.tc[1] = 0;
    gVtxHead[0].v.cn[3] = alpha;
    z1 = gFocalLength;
    gVtxHead[1].v.ob[0] = x1;
    gVtxHead[1].v.ob[1] = 200 - y1;
    gVtxHead[1].v.ob[2] = (s32)z1;
    gVtxHead[1].v.tc[0] = 0;
    gVtxHead[1].v.tc[1] = 0;
    gVtxHead[1].v.cn[3] = alpha;
    z2 = gFocalLength;
    gVtxHead[2].v.ob[0] = x2;
    gVtxHead[2].v.ob[1] = 200 - y2;
    gVtxHead[2].v.ob[2] = (s32)z2;
    gVtxHead[2].v.tc[0] = 0;
    gVtxHead[2].v.tc[1] = 0;
    gVtxHead[2].v.cn[3] = alpha;
    z3 = gFocalLength;
    gVtxHead[3].v.ob[0] = x3 - 256;
    gVtxHead[3].v.ob[1] = 200 - y3;
    gVtxHead[3].v.ob[2] = (s32)z3;
    gVtxHead[3].v.tc[0] = 0;
    gVtxHead[3].v.tc[1] = 0;
    gVtxHead[3].v.cn[3] = alpha;
    gDPPipeSync(gDisplayListHead++);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, r, g, b, alpha);
    gDPSetCombineMode(gDisplayListHead++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    if (quad->flags & 0x2000) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    }
    gSPTexture(gDisplayListHead++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
    gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
    gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
    if (quad->flags & 0x2000) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    }
    gSPTexture(gDisplayListHead++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gVtxHead += 4;
}
