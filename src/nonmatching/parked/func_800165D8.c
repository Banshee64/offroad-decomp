/* Parked non-matching draft (2026-10-20, kscore 131 of 275 lines; a
 * dependency-checked reorder of the vertex stores reaches 100, scrambled
 * per vertex). Structure findings:
 * - The quad's coordinates behave as unchanging memory (`const` field):
 *   sched hoists the vertex x loads above the vertex stores and CSE keeps
 *   x3 from the min/max code, while the flags word is reloaded at each test.
 * - Each vertex's alpha byte store (QImode, varying address) makes CSE drop
 *   all memory (cse.c note_mem_written), so D_800971C4 and D_8006D090 are
 *   reloaded per vertex; the byte store is last in source and sched moves it
 *   to the front of its vertex.
 * - `s32 alpha` gives retail's andi 0xff; the colour word must be unsigned.
 * - 2026-10-21: the function is built with -g (retail has the six hazard
 *   nops only the -g build gives; same score). Retail per vertex stores
 *   ob/tc then the alpha byte, sched lifting the byte store to the front.
 * Left: vertex-block scheduling (retail loads x0..x2 at the top and keeps
 * x3 from the min/max code; a free reorder reaches 85 but is scrambled).
 * 2026-10-22 (pass 34): 131 -> 21 (masked 56 -> 14).
 * - The depth is converted through an int, `ob[2] = (s32)D_8006D090`:
 *   the fix result is then a plain SI pseudo (a HImode subreg dest is not
 *   a "birthing" insn for sched), so each trunc sits just before its store.
 * - The vertex x values are loaded into x0..x2 at the top and offset in
 *   place (`x0 -= 256`). A variable set twice is not birthing either, so
 *   its load is not pulled down to the store; retail loads x0..x2 first.
 *   x3 is kept from the min/max code.
 * - alpha is computed before the colour load.
 * Left: per vertex retail loads the depth before reloading D_800971C4
 *   (we reload the pointer first; every per-vertex statement order and
 *   depth temporary was worse), and the primitive-colour packing order
 *   (v0/v1 swapped). */
/* kmc-flags: -g */
#include "offroad_types.h"
#define _LANGUAGE_C
#define F3DEX_GBI
#include <PR/mbi.h>
#include <PR/gbi.h>

typedef struct {
    union {
        s32 flags;
        u8 bytes[4];
    } u;
    u16 *colors;
    const s32 pt[4][2];
} Quad;

extern s32 D_8015E5B4;
extern float D_8006D090;
extern u16 D_8006D09C;
extern Vtx *D_800971C4;
extern Gfx *D_80103894;
extern u8 D_8012C170;
extern u8 D_800971CC;
extern u8 D_80102328;

/* Draw a flat-coloured screen quad, skipped when fully off screen. */
void func_800165D8(Quad *q)
{
    u16 *color;
    s32 minx, maxx, miny, maxy;
    s32 x0, x1, x2, x3, y0, y1, y2, y3;
    u32 c;
    s32 alpha;

    if (D_8015E5B4 != 0) {
        return;
    }
    color = q->colors + q->u.bytes[3];
    if ((u32)color - 0x80000000 > 0x400000) {
        color = &D_8006D09C;
    }
    minx = maxx = q->pt[0][0];
    if (q->pt[1][0] < minx) minx = q->pt[1][0];
    if (maxx < q->pt[1][0]) maxx = q->pt[1][0];
    if (q->pt[2][0] < minx) minx = q->pt[2][0];
    if (maxx < q->pt[2][0]) maxx = q->pt[2][0];
    x3 = q->pt[3][0];
    if (x3 < minx) minx = x3;
    if (maxx < x3) maxx = x3;
    y0 = q->pt[0][1];
    miny = maxy = y0;
    y1 = q->pt[1][1];
    if (y1 < miny) miny = y1;
    if (maxy < y1) maxy = y1;
    y2 = q->pt[2][1];
    if (y2 < miny) miny = y2;
    if (maxy < y2) maxy = y2;
    y3 = q->pt[3][1];
    if (y3 < miny) miny = y3;
    if (maxy < y3) maxy = y3;
    if (minx > 512 || maxx < 0) {
        return;
    }
    if (miny > 400 || maxy < 0) {
        return;
    }
    x0 = q->pt[0][0];
    x1 = q->pt[1][0];
    x2 = q->pt[2][0];
    x0 -= 256;
    x1 -= 256;
    x2 -= 256;
    alpha = (q->u.flags & 0x2000) ? 0x80 : 0xFF;
    c = *color;
    D_800971C4[0].v.ob[0] = x0;
    D_800971C4[0].v.ob[1] = 200 - y0;
    D_800971C4[0].v.ob[2] = (s32)D_8006D090;
    D_800971C4[0].v.tc[0] = 0;
    D_800971C4[0].v.tc[1] = 0;
    D_800971C4[0].v.cn[3] = alpha;
    D_800971C4[1].v.ob[0] = x1;
    D_800971C4[1].v.ob[1] = 200 - y1;
    D_800971C4[1].v.ob[2] = (s32)D_8006D090;
    D_800971C4[1].v.tc[0] = 0;
    D_800971C4[1].v.tc[1] = 0;
    D_800971C4[1].v.cn[3] = alpha;
    D_800971C4[2].v.ob[0] = x2;
    D_800971C4[2].v.ob[1] = 200 - y2;
    D_800971C4[2].v.ob[2] = (s32)D_8006D090;
    D_800971C4[2].v.tc[0] = 0;
    D_800971C4[2].v.tc[1] = 0;
    D_800971C4[2].v.cn[3] = alpha;
    D_800971C4[3].v.ob[0] = x3 - 256;
    D_800971C4[3].v.ob[1] = 200 - y3;
    D_800971C4[3].v.ob[2] = (s32)D_8006D090;
    D_800971C4[3].v.tc[0] = 0;
    D_800971C4[3].v.tc[1] = 0;
    D_800971C4[3].v.cn[3] = alpha;
    gDPPipeSync(D_80103894++);
    gDPSetPrimColor(D_80103894++, 0xFF, 0xFF, (c >> 11) << 3, ((c >> 6) & 0x1F) << 3, ((c >> 1) & 0x1F) << 3, alpha);
    gDPSetCombineMode(D_80103894++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    if (q->u.flags & 0x2000) {
        gDPSetRenderMode(D_80103894++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    }
    gSPTexture(D_80103894++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
    gSPVertex(D_80103894++, D_800971C4, 4, 0);
    gSP2Triangles(D_80103894++, 1, 0, 3, 0, 1, 3, 2, 0);
    gDPPipeSync(D_80103894++);
    gDPSetCombineMode(D_80103894++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    gDPSetPrimColor(D_80103894++, 0xFF, 0xFF, D_8012C170, D_800971CC, D_80102328, 0xFF);
    if (q->u.flags & 0x2000) {
        gDPSetRenderMode(D_80103894++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    }
    gSPTexture(D_80103894++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    D_800971C4 += 4;
}
