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
   loaded before the compare in retail.
   2026-10-27 (pass 40): kscore 93 -> 82 (masked 27 -> 12). Retail reuses
   walk variables in the draw tail: the second dot-product term is a
   variable y (f4: `y = *eye - *v; d = y * (n[2] * K); y = (eye[1] - v[1])
   * (n[1] * K); d += y;`) and y then carries the group scale into the
   call, so it cannot tie to f12 (live across the walk's *v load in f12)
   and retail's `mov.s $f12,$f4` copy appears; -16 is held in cnt before
   the test (`cnt = -16; ... *sp++ = cnt;`, retail a1); each arm scales k
   in place (`k *= 5; slot = ctx + k * 4; slot += 0x80`, retail v1/a2).
   Left: y/d in f2/f4 swapped, the table pseudo ties to a3 (retail a0 then
   `addu a3,a0`), &D_80103AC8 in v0 (retail a3), the -16/depth++ order
   around the compare and the vertex/normal base load order.
   The pass-40 variable reuse is semtested: 3,000 seeds with
   content-hashing stubs (BSP trees, stack, out list, ctx and slot bytes)
   give the same digests as the pass-39 draft.
   2026-10-27 (pass 41): masked 12 -> 9 (raw 82 -> 84, register names
   only). Retail decrements count in place and copies it into the draw
   counter (`count--; if (count >= 0) { idx = count;`, retail addiu t2,-1;
   bltz t2; addu s0,t2), and loads the flag table base before scaling k
   (`flag = D_80103AC8; flag += k;`, retail lui a3 before sll a0). Left:
   the walk's caller-saved order (local-alloc gives v a0 and n a1, retail
   n a0 and v a2, which pushes sp/eye/count/depth/out/stride one t-reg
   up), the tbl pseudo tying to a3 (retail a0 then addu a3,a0), the scale
   in f2 (retail f4), the -16/depth++ order around the compare, and the
   eye++/node->vertex load order (180 statement orders of the visit block
   give no masked gain). Semtested (same 3,000 digests).
   2026-10-27 (pass 43): `stride` cannot be replaced by a literal. GCC
   2.7 expand_mult synthesises every CONST_INT multiplier into shifts and
   adds ("it seems better to use synth_mult always", expmed.c), fold
   would also merge `idx * 7` with the pointer scale into `idx * 28`, and
   a `const s32` local is folded back to 7 by decl_constant_value. Retail's
   hoisted `li t5,7` + `mult t5,s0` and the separate `sll 2` therefore come
   from a non-const variable holding 7 in the original source (accepted
   as evidence-backed, 2026-10-27).
   2026-10-27 (pass 44): kscore 84 -> 39 (masked 9 -> 4). Semtested (same
   3,000 digests as the pass-41 draft; the harness rejects a slot offset
   +1 word and an off-by-one out entry).
   - The vertex pointer `v` also carries the wheel-slot address in the
     draw tail (`v = (float *)ctx + k; v += 0x20;`). func_80013908's third
     parameter is a void * whose first two words are the wheel's x/y
     floats (see its source), so a float * is its natural type; this makes
     v a global pseudo, so local-alloc no longer hands it a0 and the walk's
     registers line up (n a0, v a2, sp t0, eye t1, count t2, depth t3, out
     t4, stride t5 as retail).
   - The leaf written to the out list goes through `node` (retail computes
     it in a3, node's register, before the store).
   - `y = *eye; y -= *v;` mirrors the x term; -16 is set between the two
     products and depth++ after the second, as retail's schedule shows.
   Left: `other` in v0 (retail v1: node's a1 preference reaches it through
   the else-arm children load, and it has no v1 preference), the d/y
   f2/f4 swap (local-alloc's {eye[2], diff} quantity outranks d's), the
   flag table base (retail keeps it in its own register, a3) and the tbl
   argument (retail a0 copied to a3).
   2026-10-28 (pass 46): kscore 39/4 -> 9/3 (bs 41 -> 10). Semtested:
   same 3,000 digests as the pass-44 draft; the harness rejects `~other`
   -> `-other`, `*= 7` -> `*= 6`, `>= 4` -> `>= 3`, n[1] -> n[2] in the
   second term, v[1] -> v[0], and a shifted flag table.
   - `other` is retail's v1 everywhere, and the draw tail's type/k value
     is v1 too, loaded straight into it: one s32 `other` carries the
     child half, the popped index, `stride * idx`, and the draw tail's
     type, ~type and *5 group offset (same-type reuse). The type load
     precedes the branch, so `other` is live into the func_80013E7C arm
     and conflicts with node; global.c then no longer merges node's a1
     preference into it (expand_preferences skips conflicting pairs) and
     it falls to v1. The pop block loads into other and scales in place
     (`other = sp[0]; other *= 7;`, retail lw v1 / sll / subu v1).
   - Second dot-product term: `e = eye[1] - v[1];` then `d += e * (n[1] *
     K);`. Retail has a -g hazard nop between that sub.s and mul.s (two
     source lines) and keeps the difference and product in f4 while d
     stays in f2; with the product in y, local-alloc's {eye[1], diff}
     quantity (pri 0.8) beat d's {cvt, n2k, d} (0.706) for f2 and the
     whole FP block swapped. The FP block now matches.
   - node is an s32 * word pointer into `nodes` (it is computed as
     nodes + 7 * idx words, retail mult by 7 then sll 2), fields read
     through the Node layout. After its last use in the draw tail it
     holds the flag table base, retail's a3 (`node = D_80103AC8; if
     (node[other] == 0) node[other] = 1;`, flag address a1, k*4 a0).
   Left (9/3): the table argument is loaded into a0 and copied to a3 in
   the jal slot in retail (here tbl ties to a3; per-arm calls with the
   table as a constant or variable load it straight into a3), and n's
   shift temp (retail v0, here v1 in place). 1,440 statement orders of
   the dot product do not move the FP allocation. */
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

extern void func_80013908(float, s32, void *, s32 *, Ctx *);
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
    s32 *tbl;

    out = D_80096420;
    count = 0;
    idx = 0;
    depth = 0;
    sp = D_800959E0;
    eye = D_80101F20;
    node = nodes;
    stride = 7;
    goto visit;
next:
    other = stride * idx;
    node = nodes + other;
visit:
    v = D_8007F7C8;
    n = D_8007F7D4;
    v += ((Node *)node)->vertex;
    n += ((Node *)node)->normal * 4;
    x = *eye++;
    x -= *v++;
    y = *eye;
    y -= *v;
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
        nodes = (s32 *)D_80096420;
draw:
        node = (s32 *)*nodes++;
        other = ((Node *)node)->type;
        if ((u32)(other + 4) >= 4) {
            func_80013E7C(ctx, (Node *)node, D_800FE110, (Node *)node);
        } else {
            other = ~other;
            ctx = D_800903F8;
            node = D_80103AC8;
            if (node[other] == 0) {
                node[other] = 1;
                if (other < 2) {
                    other *= 5;
                    v = (float *)ctx + other;
                    v += 0x20;
                    cnt = D_8007F814;
                    y = ctx->scale0;
                    tbl = D_80105F70;
                } else {
                    other *= 5;
                    v = (float *)ctx + other;
                    v += 0x20;
                    cnt = D_8007F818;
                    y = ctx->scale1;
                    tbl = D_801021C8;
                }
                func_80013908(y, cnt, v, tbl, ctx);
            }
        }
        idx--;
        if (idx >= 0) {
            goto draw;
        }
    }
}
