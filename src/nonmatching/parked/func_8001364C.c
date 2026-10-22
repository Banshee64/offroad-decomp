/* kmc-flags: -g */
/* NONMATCHING: penalty 6030 (m2c 9364). BSP walk; control flow, loads,
   stores and FP arithmetic line up. Left: retail loads the vertex/normal
   bases before the eye values, keeps -16 in a1 ahead of the branch, and
   allocates the loop temporaries to t0-t5/a0/a2/a3 in a different order.
   The `stride` local reproduces retail's `mult` by 7, and idx/nodes are
   reused by the draw loop as in retail (s0/s2).
   2026-10-22 (pass 29): kscore 103 -> 93 (masked 48 -> 27).
   - The vertex/normal tables are loaded before the offsets are added
     (v = D_8007F7C8; n = D_8007F7D4; v += ...; n += ...), as retail.
   - x = *eye++; x -= *v++; (the subtraction stays a separate insn).
   - The group slot is (u8 *)ctx + k * 20 + 0x80: retail adds 0x80 last.
   - One call after an if/else that sets slot/count/scale/table. Retail
     passes scale and the table through f4/a0 and moves them into f12/a3
     (expand_call always copies expensive args into pseudos at -O2, since
     flag_expensive_optimizations makes preserve_subexpressions_p true);
     here those pseudos tie to f12/a3 directly. Separate calls per arm,
     conditional-expression args and a for loop (loop.c then hoists
     &D_80103AC8 and 1, frame 48) are all worse.
   Left: that tie, the schedule of the dot-product loads, and -16 being
   loaded before the compare in retail.  */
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

extern void func_80013908(float, s32, Slot *, s32 *, Ctx *);
extern void func_80013E7C(Ctx *, Node *, s32 *, Node *);
extern float *D_8007F7C8;
extern s8 *D_8007F7D4;
extern s32 D_8007F814;
extern s32 D_8007F818;
extern Ctx *D_800903F8;
extern s32 D_800959E0[];
extern Node *D_80096420[];
extern s32 D_800FE110[];
extern float D_80101F20[3];
extern s32 D_801021C8[];
extern s32 D_80103AC8[];
extern s32 D_80105F70[];

/* Walk the BSP tree in `nodes` from the camera position D_80101F20, list
   the leaves back to front in D_80096420 and draw them. Special leaves
   (type -1..-4) draw their shared group once per frame instead. */
void func_8001364C(Ctx *ctx, s32 *nodes)
{
    s32 *sp;
    Node **out;
    Node *node;
    float *eye;
    float *v;
    s8 *n;
    s32 count;
    s32 depth;
    s32 idx;
    s32 other;
    s32 stride;
    s32 k;
    s32 *flag;
    float d;
    float x;
    float y;
    float scale;
    s32 cnt;
    s32 *tbl;
    Slot *slot;

    out = D_80096420;
    count = 0;
    idx = 0;
    depth = 0;
    sp = D_800959E0;
    eye = D_80101F20;
    node = (Node *)nodes;
    stride = 7;
    goto visit;
next:
    node = (Node *)(nodes + stride * idx);
visit:
    v = D_8007F7C8;
    n = D_8007F7D4;
    v += node->vertex;
    n += node->normal * 4;
    depth++;
    x = *eye++;
    x -= *v++;
    d = (*eye - *v) * (n[2] * 0.0078125f) + (eye[1] - v[1]) * (n[1] * 0.0078125f);
    eye--;
    if (!(x * (n[3] * 0.0078125f) + d >= 0.0f)) {
        *sp++ = -16;
        idx = node->children;
        other = (u32)idx >> 16;
        idx &= 0xFFFF;
    } else {
        *sp++ = idx;
        other = node->children;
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
        other = sp[0] * 7;
        idx = sp[1];
        depth--;
        if (other >= 0) {
            *out++ = (Node *)(nodes + other);
            count++;
        }
        goto pop;
    }
    idx = count - 1;
    if (idx >= 0) {
        nodes = (s32 *)D_80096420;
draw:
        node = (Node *)*nodes++;
        if ((u32)(node->type + 4) >= 4) {
            func_80013E7C(ctx, node, D_800FE110, node);
        } else {
            k = ~node->type;
            flag = &D_80103AC8[k];
            ctx = D_800903F8;
            if (*flag == 0) {
                *flag = 1;
                if (k < 2) {
                    slot = (Slot *)((u8 *)ctx + k * 20 + 0x80);
                    cnt = D_8007F814;
                    scale = ctx->scale0;
                    tbl = D_80105F70;
                } else {
                    slot = (Slot *)((u8 *)ctx + k * 20 + 0x80);
                    cnt = D_8007F818;
                    scale = ctx->scale1;
                    tbl = D_801021C8;
                }
                func_80013908(scale, cnt, slot, tbl, ctx);
            }
        }
        idx--;
        if (idx >= 0) {
            goto draw;
        }
    }
}
