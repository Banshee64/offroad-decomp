/* kmc-flags: -g */
/* BSP walk + leaf draw. Matched 2026-10-29 (pass 47; parked draft history in
   src/nonmatching/parked/ModelDrawBsp.c). Evidence-backed forms, each one
   proven by retail's instructions:
   - `stride` holds 7 in a variable: retail hoists `li t5,7` and multiplies
     with `mult` (GCC 2.7 synthesises any CONST_INT multiplier into shifts,
     and a const local is folded back to 7).
   - Variable reuse, same type: `other` (v1 everywhere) carries the child
     half, the popped index, stride * idx, the node's normal index and the
     draw tail's type / ~type / *5 group offset; `node` (a3) also holds the
     flag table base; `v` (a2) also holds the wheel-slot address; `y` (f4)
     also holds the group scale; `cnt` (a1) holds -16 and the group count.
   - `n` (a0) also carries the group table argument (retail loads it into a0
     in each arm and copies it to a3 in the jal delay slot): the normal
     table pointer and the s32 table share one pointer variable, hence the
     casts. The normal index goes through `other` (retail lhu v1, then
     sll v0,v1,2 into a fresh register).
   - `seen` holds the loaded flag and then the 1 stored back (retail v0 for
     both, and the 1 is not hoisted out of the draw loop).
   - GfxDrawFace takes three arguments (see its source).
   The draw loop is a do-while (loop notes weight its references, which
   orders node before n in global-alloc). */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    s16 type;
    u8 unk2[0xC - 0x2];
    u16 normal;
    u8 unkE[0x12 - 0xE];
    u16 vertex;
    u8 unk14[0x18 - 0x14];
    u32 children;
} Node; /* 0x1C bytes, 7 words */

typedef struct {
    u8 unk0[0x14];
} Slot;

typedef struct {
    u8 unk0[0x6C];
    float scale0;
    u8 unk70[0x78 - 0x70];
    float scale1;
    u8 unk7C[0x80 - 0x7C];
    Slot slots[4];
} Ctx;

extern void ObjDrawWheel(float, s32, void *, s32 *, Ctx *);
extern void GfxDrawFace(Ctx *, Node *, s32 *);
extern float *gBspVerts;
extern s8 *D_8007F7D4;
extern s32 D_8007F814;
extern s32 D_8007F818;
extern Ctx *gDrawObj;
extern s32 gBspStack[];
extern Node *gBspLeafList[];
extern s32 gXformVerts[];
extern float gEyeObjSpace[3];
extern s32 gRearWheelMtx[];
extern s32 gWheelDrawn[];
extern s32 gFrontWheelMtx[];

/* Walk the BSP tree in `nodes` from the camera position gEyeObjSpace, list
   the leaves back to front in gBspLeafList and draw them. Special leaves
   (type -1..-4) draw their shared group once per frame instead. */
void ModelDrawBsp(Ctx *ctx, s32 *nodes)
{
    s32 *sp;
    Node **out;
    s32 *node;
    float *eye;
    float *v;
    s8 *n;
    s32 count;
    s32 depth;
    s32 idx;
    s32 other;
    s32 stride;
    float d;
    float x;
    float y;
    float e;

    s32 cnt;
    s32 seen;

    out = gBspLeafList;
    count = 0;
    idx = 0;
    depth = 0;
    sp = gBspStack;
    eye = gEyeObjSpace;
    node = nodes;
    stride = 7;
    goto visit;
next:
    other = stride * idx;
    node = nodes + other;
visit:
    v = gBspVerts;
    n = D_8007F7D4;
    v += ((Node *)node)->vertex;
    x = *eye++;
    x -= *v++;
    y = *eye;
    y -= *v;
    other = ((Node *)node)->normal;
    n += other * 4;
    d = y * (n[2] * 0.0078125f);
    cnt = -16;
    e = eye[1] - v[1];
    d += e * (n[1] * 0.0078125f);
    eye--;
    depth++;
    if (!(x * (n[3] * 0.0078125f) + d >= 0.0f)) {
        *sp++ = cnt;
        idx = ((Node *)node)->children;
        other = (u32)idx >> 16;
        idx &= 0xFFFF;
    } else {
        *sp++ = idx;
        other = ((Node *)node)->children;
        idx = (u32)other >> 16;
        other &= 0xFFFF;
    }
    *sp++ = other;
pop:
    if (idx != 0) {
        goto next;
    }
    sp -= 2;
    if (depth != 0) {
        other = sp[0];
        other *= 7;
        idx = sp[1];
        depth--;
        if (other >= 0) {
            node = nodes + other;
            *out++ = (Node *)node;
            count++;
        }
        goto pop;
    }
    count--;
    if (count >= 0) {
        idx = count;
        nodes = (s32 *)gBspLeafList;
        do {
            node = (s32 *)*nodes++;
            other = ((Node *)node)->type;
            if ((u32)(other + 4) >= 4) {
                GfxDrawFace(ctx, (Node *)node, gXformVerts);
            } else {
                other = ~other;
                ctx = gDrawObj;
                node = gWheelDrawn;
                seen = node[other];
                if (seen == 0) {
                    node[other] = seen = 1;
                    if (other < 2) {
                        other *= 5;
                        v = (float *)ctx + other;
                        v += 0x20;
                        cnt = D_8007F814;
                        y = ctx->scale0;
                        n = (s8 *)gFrontWheelMtx;
                    } else {
                        other *= 5;
                        v = (float *)ctx + other;
                        v += 0x20;
                        cnt = D_8007F818;
                        y = ctx->scale1;
                        n = (s8 *)gRearWheelMtx;
                    }
                    ObjDrawWheel(y, cnt, v, (s32 *)n, ctx);
                }
            }
            idx--;
        } while (idx >= 0);
    }
}
