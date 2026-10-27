/* kmc-flags: -g */
/* NONMATCHING: penalty 1910. Retail keeps the two identical slot < count and
   slot < count + 2 arms (and both "- 0.02f" arms) as separate code; KMC
   cross-jumps them here.
   2026-10-22 (pass 29): kscore 100 -> 82 (masked 19 -> 14). Mechanism:
   jump2 runs after sched2; for each `j M` it first tries the code falling
   into M (minimum 1 insn), then other jumps to M (minimum 2). Retail's
   two "- 0.02f" arms each share the last arm's sub.s through the label
   path (reorg then copies it into the j delay slot), so they never merge
   with each other. That needs the last arm as `target = table + bias;
   target -= 0.04f;` with target in f0 and the constant in f2, as retail.
   Left: global alloc gives target f2 (it conflicts with f0, where
   local-alloc put a block-local constant) and bias f4; integer registers
   at the top (r in a2, t1/t0).
   2026-10-22 (pass 32): kscore 82 -> 70, masked 14 -> 0. The setup reads
   slot before bias (lead last), and the count maximum is a conditional
   expression, `count = (i = C090.count) < C068.count ? C068.count : i;`
   (retail's count copy and load order). Left: registers only. In each
   "- 0.02f" arm retail gives the table load f0 and the constant f2, so
   target ties to f0; here sched1 puts the constant after the load, its
   shorter life wins f0 in local-alloc and target goes to f2 (bias f4).
   Integer: r copy a3 (retail a2), BFC4*8/lead t0/t1 swapped.
   2026-10-27 (pass 42): kscore 70 -> 46 raw (masked 0 -> 6). Every FP
   register now matches retail. One float (bias) is reused: as the margin
   the three far arms subtract once (`bias = 0.02f/0.04f; ... target -=
   bias;`, retail's single sub.s that reorg copies into the arms' j slots),
   then for lead->progress and r->progress at the join (`bias =
   lead->progress; target *= bias; bias = r->progress;`). Reuse makes the
   pseudo die more than once, so local-alloc leaves it to global-alloc,
   which gives target f0 first and the reused value f2. The margin store
   must come after the add that reads bias (an anti-dependence), so
   sched1 keeps retail's order. With plain constants in the arms, the
   const pseudo is block-local and shorter-lived than the load, takes f0,
   and pushes target to f2.
   Left: jump2 now cross-jumps the identical slot<count / slot<count+2
   D[0] arms (retail keeps all four; 16 first-arm shapes/polarities tried,
   masked >= 6), and the integer allocation (r a3/a2, t0/t1, a2/a3) is
   unchanged. Semtest: 3,000 seeds identical to the pass-32 draft (the
   harness catches 0.02 -> 0.021 and < -> <=).
   The pass-41 draft (raw 70, masked 0: control flow exact, float
   registers wrong) is in the public repo history (commit 95694a2); combine the two if a later pass
   finds the first-arm shape. */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x48];
    union {
        u8 slot;
        s32 flags;
    } u48;
    u8 pad4C[0x18];
    s32 unk64;
    u8 pad68[0x80];
    float progress;
    u8 padEC[0x2F4 - 0xEC];
} Racer; /* 0x2F4 bytes */

typedef struct {
    s32 count;
    float bias;
} CourseTune;

extern s16 D_8006BFC4;
extern float D_8006BFE8[][4];
extern CourseTune D_8006C068[];
extern CourseTune D_8006C090[];
extern CourseTune D_8006C0D8[];
extern s32 D_800D5310;
extern s32 D_801001C4;
extern s32 D_80103378;
extern Racer D_80103BF0[];
extern s32 D_8012C594;

s32 func_80003EC4(Racer *r)
{
    float bias;
    s32 slot;
    Racer *lead;
    s32 count;
    float target;
    s32 result;
    s32 i;

    slot = r->u48.slot & 0xF;
    bias = D_8006C068[D_8006BFC4].bias;
    lead = &D_80103BF0[D_800D5310];
    if (D_801001C4 != 0) {
        count = D_8006C0D8[D_80103378].count;
        bias += D_8006C0D8[D_80103378].bias;
        if (D_8006C090[D_8012C594].bias < 0.015f) {
            bias -= 0.015f - D_8006C090[D_8012C594].bias;
        }
    } else {
        count = (i = D_8006C090[D_8012C594].count) < D_8006C068[D_8006BFC4].count ? D_8006C068[D_8006BFC4].count : i;
        bias += D_8006C090[D_8012C594].bias;
    }
    if (slot < count) {
        if (r->u48.flags & 0x10000000) {
            target = D_8006BFE8[slot][0];
        } else {
            target = D_8006BFE8[slot][1];
        }
        target += bias;
    } else if (slot < count + 2) {
        if (r->u48.flags & 0x10000000) {
            target = D_8006BFE8[slot][0] + bias;
        } else {
            target = D_8006BFE8[slot][1] + bias;
        }
    } else {
        if (r->u48.flags & 0x20000000) {
            target = D_8006BFE8[slot][1];
            bias = 0.02f;
        } else if (slot + 1 < r->unk64) {
            target = D_8006BFE8[slot][0];
            bias = 0.02f;
        } else {
            target = D_8006BFE8[slot][0] + bias;
            bias = 0.04f;
        }
        target -= bias;
    }
    bias = lead->progress; target *= bias;
    bias = r->progress;
    result = 2;
    if (bias < target) {
        result = 1;
    }
    r->u48.flags &= 0xCFFFFFFF;
    if (result == 2 && r->progress < 136.88889f) {
        result = 1;
    }
    return result;
}
