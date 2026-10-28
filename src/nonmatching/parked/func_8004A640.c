/* Parked non-matching draft (2026-10-17): asm_diff 1440 (m2c 4918). Goto
 * blocks written in retail's order; it/q reuse the block pointers, n sums in
 * place, the 0x100 mask is a variable (retail keeps it in t0). Left: d ties
 * to q's register (retail v0), the prev path's block reload is cross-jumped
 * into the top label (retail's tail differs by the o param copy), and the
 * FP registers of the reflection block.
 * 2026-10-22 (pass 33): kscore 50 -> 37. The offset test uses its own
 * single-set variable (`off = it - q`): sched1 then gives it birthing
 * priority, so it is computed after the n sums as in retail (d no longer
 * conflicts with v0/v1). In the reflection, `k = c * vx` is computed first
 * and k is reassigned for the second row. Left: retail's move s1,a1 is
 * last in the entry block (so the prev path keeps its own block load), and
 * retail copies sin into f10 (mov.s) while the first two products read f0.
 * 2026-10-27 (pass 43): kscore 37 -> 35 (masked 12 -> 12) from the legal
 * permuter (declaration order, n-- before the offset test, vz computed
 * before vx, dt * vz). Semtest sem/h_a640.c (3,000 seeds) identical.
 * Entry: sched2 picks the block load (priority 3) over the param copy
 * (priority 1) for the last slot, so jump2 cross-jumps the prev path.
 * Sin copy: CSE only keeps a copy whose target outlives the CSE block, so
 * retail's f10 copy implies a float variable live outside this block.
 * 2026-10-27 (pass 44): kscore 35/12 -> 29/6. The prev path repeats the
 * block header (n = n0 + n1 + n2; q = items) and jumps to the n-- after it.
 * At sched2 the entry block then runs straight into the header, so the o
 * param copy fills the gap after the block load (retail's move s1,a1);
 * jump2 later cross-jumps the prev path's duplicate header into the entry
 * one and creates the label at retail's 8004a670, leaving prev its own
 * block load. The duplicated `vz = ...` line is gone (same score).
 * Semtest 3,000 seeds identical; mutants in the prev header and in vx are
 * caught. Left (masked 6): the sine copy. local-alloc only refuses to tie
 * `t = s` when t is global or s stays live, and CSE only keeps the copy
 * when t outlives the CSE block, so retail's mov.s f10,f0 needs a float
 * referenced in another basic block (tested: t used in the stop path gives
 * the mov.s but turns the zero stores into mtc1/swc1; reusing s for k makes
 * s global and loses f0). The ctx->vx/vz store order follows from it.
 * 2026-10-27 (pass 45): kscore 29/6 -> 26/6. found2 loads q->x into k
 * (`k = q->x; ... func_800426E8(k - it->x, ...)`, same-type reuse): retail
 * loads q->x into f14, the register that later holds k = c * vx, which only
 * a shared variable explains. Semtest (p43/i6 h_a640.c, setarch -R): 3,000
 * seeds identical; a k - it->z mutant differs in 1,028. The sine copy and
 * q->z's f6 are still open (the copy needs a float that is global, i.e.
 * referenced in another block; none found naturally). 
 */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x14 - 0x4];
    float x;
    float y;
    float z;
    u8 unk20[0x24 - 0x20];
} Item; /* 36 bytes */

typedef struct {
    u8 unk0[0x28];
    s32 n0;
    s32 n1;
    s32 n2;
    u8 unk34[0x44 - 0x34];
    Item items[1];
} Block;

typedef struct {
    s32 flags;
    u8 unk4[0x8];
    Block *block;
} Cell; /* 16 bytes */

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
} Obj;

typedef struct {
    u8 unk0[0x18];
    float vx;
    float vy;
    float vz;
    u8 unk24[0x38 - 0x24];
    s32 cell;
} Ctx;

extern Cell *D_80103AFC;
extern s32 D_800969AC;
extern s32 func_800426E8(float, float);
extern float func_800421A8(s32, float *);

/* Bounce off the guard rail: find the cell holding `it`, then the next two
   flag-0x100 items after it (crossing into following cells), and reflect
   ctx's velocity off the segment between them (0.95 restitution), moving
   obj by one frame of the new velocity. Without a segment the velocity is
   zeroed. */
void func_8004A640(Item *it, Obj *o, Ctx *ctx)
{
    s32 d;
    s32 off;
    Cell *cell;
    s32 n;
    s32 f;
    float c;
    Item *q;
    float s;
    u32 mask;
    float k;
    float vz;
    float a;
    float vx;

    cell = &D_80103AFC[ctx->cell];
    q = (Item *)cell->block;
    n = ((Block *)q)->n0;
    n += ((Block *)q)->n1;
    n += ((Block *)q)->n2;
    q = ((Block *)q)->items;
top:
    n--;
    off = (s32)it - (s32)q;
    if (0 > off) {
        goto prev;
    }
    d = n - off;
    n = d + 1;
    mask = 0x100;
    if (d <= 0) {
        goto next1;
    }
    goto dec1;
loop1:
    if (it->flags & mask) {
        goto found1;
    }
    it++;
dec1:
    n--;
test1:
    if (n >= 0) {
        goto loop1;
    }
next1:
    f = cell->flags;
    cell++;
    it = (Item *)cell->block;
    if (f < 0) {
        goto stop;
    }
    n = ((Block *)it)->n0;
    n += ((Block *)it)->n1;
    n += ((Block *)it)->n2;
    it = ((Block *)it)->items;
    goto dec1;
found1:
    q = it + 1;
    n--;
    q = it + 1;
    if (n < 0) {
        goto next2;
    }
test2:
    if (n < 0) {
        goto next2;
    }
loop2:
    n--;
    if (q->flags & mask) {
        goto found2;
    }
    q++;
    if (n >= 0) {
        goto loop2;
    }
next2:
    f = cell->flags;
    cell++;
    q = (Item *)cell->block;
    if (f < 0) {
        goto stop;
    }
    n = ((Block *)q)->n0;
    n += ((Block *)q)->n1;
    n += ((Block *)q)->n2;
    n--;
    q = ((Block *)q)->items;
    goto test2;
prev:
    if (cell->flags & 1) {
        goto stop;
    }
    cell--;
    q = (Item *)cell->block;
    n = ((Block *)q)->n0;
    n += ((Block *)q)->n1;
    n += ((Block *)q)->n2;
    q = ((Block *)q)->items;
    goto top;
stop:
    ctx->vx = 0.0f;
    ctx->vz = 0.0f;
    return;
found2:
    k = q->x;
    s = func_800421A8(func_800426E8(k - it->x, q->z - it->z), &c);
    k = c * ctx->vx;
    a = (-s * ctx->vz + k) * -0.95f;
    k = s * ctx->vx + c * ctx->vz;
    vz = k * c - a * s;
    vx = a * c + k * s;
    ctx->vz = vz;
    c = vx;
    c *= D_800969AC;
    c = o->x + c;
    ctx->vx = vx;
    o->x = c;
    o->z += D_800969AC * vz;
}
