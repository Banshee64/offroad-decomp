/* Parked draft (2026-10-22, pass 28): first semantic draft of the racer
 * collision response (7,556 bytes). kscore 1,242 of 1,888 lines raw, 122 with
 * registers masked. Known:
 * - self/pos in s3/s4, other s2, hit s1 (u32: the switch uses sltiu).
 * - Spin: `a = (dot +/- 1) * K` in each arm (jump2 merges the multiply);
 *   switch cases written 1, 3, 2/4.
 * - The |x| + 0.1 clamps and the bump .y go through a local; the shove
 *   blocks copy D_800880BC through a pointer (inline Bump) so .x is read via
 *   a register as in retail; 0.95/1.1 arms each multiply both components.
 * - The loop-body statement order is a climbed (scrambled) order.
 * Left: register allocation/spills (retail spills floats to int regs and
 *   sp+0x24/0x2C), loop invariants (we also hoist D_80088130+4/+8 and
 *   D_800871F8; retail stores the midpoint y/z absolutely), scheduling of
 *   the loop's table loads and of both impulse blocks.
 * 2026-10-22 (pass 29, fork): `extern const` on the per-kind tables (the
 *   form that matched sibling 8000DA7C) scores 1,286/132 here, 1,175/132
 *   after a re-climb; this file keeps the non-const draft (1,259/116 with
 *   the fixed scorer). loop.c still hoists &D_800871F8 (lifetime 70 of 248
 *   loop insns, so the move threshold cannot fail); retail's address
 *   pseudo must be set more than once or short-lived. Retail also reloads
 *   self->kind/other->kind six times above the D_80088130 stores.
 * 2026-10-22 (pass 33): 1,259/116 -> 1,209/117. Float locals with disjoint
 *   source lifetimes share a variable (dx/bump y, k/b, ez/dm, rs/push).
 *   Retail's five separate self/other->kind loads ahead of the D_80088130
 *   stores are still unexplained: sched may only lift an in-struct
 *   varying load above a scalar fixed-address store, and putting the
 *   D_800880F0..FC table stores first (or D_80088130 as scalars or
 *   float[4][3], or a const kind field) did not reproduce it.
 * 2026-10-25 (pass 37): 1,209/117 -> 1,184/93 masked.
 * - Fixed a real bug from the climbed order: the second impulse negated ez
 *   only when D_8008808C.x < 0; retail's neg.s sits in the non-annulled
 *   bc1f delay slot, so `ez = -ez;` is unconditional (now before the
 *   second func_800421A8 call).
 * - The 0x02000000 tests wrap the rest of each shove block
 *   (`if (!(flags & 0x02000000)) { ... } return 0x80;`): the branch then
 *   goes straight to the epilogue with v0 in its delay slot, as retail.
 * - Bump takes a local `Vec3f *v = &D_800880BC` (an inline gets a constant
 *   argument substituted, so d->x was absolute; retail reads .x through a
 *   register), and the .y store is an if/else (`D_800880BC.y = ...; else
 *   = 0.0f`): CSE then no longer carries the earlier &D_800880BC register
 *   into the join block. The spark block writes D_80088130[0] through
 *   `v = &D_80088130[0]` and passes v.
 * - Retail's repeated self/other->kind loads: sched cannot lift an
 *   in-struct load above the in-struct D_80088130[0] stores (tested), so
 *   the four loads were separate pseudos ahead of those stores in RTL; no
 *   store sits between them there, so CSE should have merged them. Still
 *   unexplained.
 * 2026-10-26 (pass 38): 1,184/93 -> 360 raw / 90 masked (semtest 1,500 seeds,
 *   p38/g/sem7.py, no differences).
 * - Per-kind tables are `extern const` (as sibling 8000DA7C) and the four
 *   radius lookups `D_800880F0 = fs = D_80087138[self->kind]; ...F4/F8/FC`
 *   come before the [0] stores: each scalar store makes CSE drop the kind
 *   load (retail's four separate lw 4(sN)), sched lifts the kind loads above
 *   the [0] stores and sinks the const table loads.
 * - First-impulse clamps store in both arms (`D_8008808C.x = dx = ...` per
 *   arm; jump2 cross-jumps the store); second impulse's x clamp keeps the
 *   store after the join. That last form makes &D_8008808C a block-local
 *   pseudo, so locals take s0/s1 and other/self land in s2/s3 as retail.
 * - Hoisted &D_800871F8, &D_80088130+4/+8 are left unallocated in retail
 *   (reload rematerializes them: the in-loop `la s5` and absolute midpoint
 *   [0].y/z) - matches here now. kr/rv from a semtest-gated web climb.
 * Left: pos/hit get s5/s4 (retail s4/s1), D_80087168 unallocated (retail
 *   s6), s7/s8 swap; first impulse's &D_8008808C.y base (retail -4($2)) and
 *   the spark block's a1 base for v->y/z (retail never folds them).
 * 2026-10-26 (pass 39): 360/90 -> 236 raw / 94 masked (sem8 3,000 seeds vs
 *   the pass-37 draft, no differences).
 * - Real bug fixed: pass 38's rename climb wrote the spark z sum of the
 *   first arm into dy (`dy = v->z + ...`), so `v->z = ez` stored a stale
 *   value. sem7 missed it (its func_8003C1D4 stub logged only the pointer);
 *   sem8 logs the Vec3f contents and catches it. The climb's deadness test
 *   also treated a sibling arm's def as killing the value (fixed in
 *   p39/g/wclimb2.py).
 * - Variables regrouped by retail register: post-loop `a` (f20) holds the
 *   sqrt, its func_80042A30 inverse, both spins and the first impulse's x;
 *   the spin dot product goes through r (f6); mass inverse mi (f24) and
 *   mass difference md (f22) are post-loop only; clamp temps cl; the
 *   normalise factor is dist (f12); the post vel-y difference is sm; the
 *   progress delta, the 0x100/0x80 return and the trunc index are three
 *   variables (retail v0/v1/a0); the spark pointer w is separate from the
 *   Bump pointer v.
 * - Radius lookups ordered m, fs, fo, ro, k, rs: priorities then put pos in
 *   s4, make s5 the GR spill register (retail's in-loop `la s5`) and
 *   f26/f28 the FP spill registers, as retail.
 * - Spark block written `if (self->progress <= other->progress)` (retail
 *   loads self first).
 * Left: loop FP temps (k f10/retail f6, dy f12/f10, nx f4/f8, ex f8/f2; fs
 *   in f24 where retail keeps fo there and spills fs), the sums (retail one
 *   f8 variable; splitting them out scores worse so far), the spark pointer
 *   (retail: an evicted s5 pseudo rematerialised into a1, so y/z stay
 *   reg+offset), the second impulse's s0/s1 pointer swap.
 * 2026-10-27 (pass 41): 236/94 -> 232 raw / 91 masked (sem8 3,000 seeds vs
 *   the pass-39 draft, no differences). The spark block stores in each arm:
 *   `model = ...; ex = w->x + D_800880C8.x * K; ey = ...; ez = ...;
 *   w->x = ex; w->y = ey; w->z = ez;` (jump2 cross-jumps the shared tail
 *   from the z sum on, as retail's arm 1 `j` into arm 2's add.s/stores).
 *   Left there: ex still ties to the vel.x value (f8; retail f6), and CSE
 *   folds w->y/w->z to absolute addresses. Retail keeps w+4/w+8 through a1
 *   and re-materialises `la a1` for the call, i.e. reload of an unallocated
 *   w whose constant CSE did not substitute (fold_rtx in find_best_addr only
 *   folds non-REG addresses, so w->x stays (reg w) in both). Setting w in an
 *   earlier extended block makes CSE drop the constant but w is then
 *   allocated (s0) and w->x is reloaded in the arms (237-242 raw).
 * 2026-10-27 (pass 45): 232/91 -> 71 raw / 20 masked (byte score 205 -> 77;
 *   sem8 5,000 seeds vs the pass-41 draft, no differences; six mutants in
 *   the touched code all caught).
 * - Overlap tests square the radius into its variable and sum into another:
 *   `dist = fs + ro; dist = dist * dist; r = x*x + y*y + z*z; if (r < dist)`.
 *   Retail keeps the radius in f8 (`mul.s f8,f8,f8`) and the sum in f6 in all
 *   six tests (masked 70 -> 30): the squared radius and the sum are
 *   variables, not temporaries.
 * - One float `r` carries the early radius, the D_800871F8/D_80087228
 *   multipliers and the sums (retail f6 for all); `dz` carries [2].z
 *   (`D_80088130[2].z = dz = dz + r * m[2][2]`, retail f18 for both) and
 *   `dx` carries [1].z (retail f14 for both).
 * - Nose/velocity differences use their own block-local variables (nx, nz,
 *   vx, vz: retail loads straight into their f8/f6/f2/f4), and the spark
 *   arms use per-arm locals (ax.. / bx..): the sums then tie to the
 *   product, not to vel.x (retail add.s f6,f8,f6), and jump2 still merges
 *   the tails.
 * - Radius lookups ordered m, rs, r, fo, fs, ro: fs is spilled to 44(sp)
 *   and [3].z to 36(sp) as retail, and the k index load is separate.
 * - Steering-only (no retail evidence, chosen by score): the loop-top
 *   distance reuses `mi` (retail keeps it in f12, ours f24; it moves the
 *   first impulse's mov.s f24,f0 to retail's slot, masked 28 -> 20), the
 *   post-loop normalise factor reuses `kr`, and the last test's radius
 *   reuses `md`. Treat these as placeholders.
 * Left: loop-top distance f12 and normalise factor f12 (ours f24/f6);
 *   loop table pointers s6/s7/s8 order (retail D_80087168 s6, D_800880C8
 *   s7, D_80087138 s8) and the four kind loads' order; the second
 *   impulse's &D_8008808C (retail s0, carried into the .x clamp join; ours
 *   a fresh v0) vs &D_80088080 (retail s1) - a per-arm .x store gets the
 *   shared pointer (masked 13) but shifts self/other/hit to s2/s1/s3
 *   (raw 847); spark w->y/z through a1.
 * 2026-10-28 (pass 46): same score (kscore 71/20, bytes 77). The spark arms
 *   now add in place (`w->x += D_800880C8.x * 0.2f;`), dropping the six
 *   per-arm locals ax..bz; 5,000-seed sem8 identical, spark-constant and
 *   component mutants caught. Evidence found but not adopted (raw cost):
 *   - Spark stores written straight to D_80088130[0] (no w) reproduce
 *     retail's a1-relative stores (CSE related-value addressing; a pointer
 *     variable folds .y/.z to absolute) and the lui/addiu a1 before the
 *     call, but the address pseudo outranks `model` (10 refs/76 insns vs
 *     3/12) and takes a0, so model lands in v0 (75/17).
 *   - The sixth test's squared radius is retail f8 like the other five,
 *     i.e. `dist`, not md (83/20: mi then moves f24 -> f22).
 *   - A fresh loop-top distance variable gets f8; retail f12 needs f8 and
 *     f10 blocked over its range (f10 is dy; f8 only if the variable also
 *     lives where dist does). Sharing it with the [1].y value gives the
 *     right pairing but swaps f10/f12 with dy (101).
 * 2026-10-29 (pass 47): 71/20 -> 24 raw / 4 masked (byte score 77 -> 27;
 *   sem8 3,000 seeds vs the pass-46 draft identical; clamp-sign, test-6
 *   component, loop-top distance and 0.2f mutants caught).
 * - The four |x| + 0.1 clamps are `D_8008808C.x = cl = v < 0.0f ? -v + 0.1f
 *   : v + 0.1f;`. expand_assignment forces the destination address into a
 *   pseudo before the branch; CSE rewrites it from the live base register
 *   and, as the store sits past the join label, keeps it as a register:
 *   retail's `addiu v0,v0,-4` in the first impulse's bc1f delay slot and
 *   the second impulse's s0 carried into the join (that also fixes the
 *   s0/s1 order of &D_8008808C/&D_80088080).
 * - First impulse stores `.y = 0.2f` before `.x`/`.z`: the .y address is
 *   the first one forced, so CSE bases .x (-4) on it as retail (v0 =
 *   &D_8008808C.y).
 * - The six overlap tests are now uniform (`ex/ey/dv`, `dist` squared
 *   radius, `r` sum; retail f8/f6 in all six); the [1] multiplier is `r`
 *   like the other three; the post-loop normalise uses its own `inv`
 *   (sum in f12 as retail, factor f12); kr is gone.
 * - The loop-top squared distance is `dist` (retail f12, ours elsewhere);
 *   reusing the dot product's `a` there scores 24/4 but has no retail
 *   evidence, so it is not used (scratch p47/m4 best_func_80007B5C.c).
 * Left: loop-top distance f12; loop table pointers s6/s7/s8 order and the
 *   first kind load's slot (2,880 nose/radius orders enumerated, none
 *   better); spark w->y/z via a1 (direct D_80088130[0] stores give 28/1,
 *   bytes 29: the address pseudo outranks `model` for a0). */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

#define NULL 0

typedef struct {
    float x;
    float y;
    float z;
} Vec3f;

typedef struct {
    u8 unk0[0x60];
    float grip;
    float mass;
} Tyre;

typedef struct {
    u8 unk0[0x54];
    float *radius;
} RacerModel;

typedef struct {
    u8 unk0[0x1C];
    s32 kind;
} Skid;

typedef struct {
    u8 unk0[0x8];
    s32 owner;
    u8 unkC[0x30 - 0xC];
    float x;
    float y;
    float z;
} Spark;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
} Player;

typedef struct {
    u32 flags;
    s32 kind;
    s32 frame;
    u8 unkC[0x10 - 0xC];
    RacerModel *model;
    u8 unk14[0x4C - 0x14];
    Skid *skid;
    u8 unk50[0x54 - 0x50];
    s32 progress;
    u8 unk58[0x6C - 0x58];
    Tyre *tyre;
    Vec3f pos;
    Vec3f vel;
    Vec3f bump;
    u8 unk94[0x98 - 0x94];
    float yaw;
    u8 unk9C[0xA4 - 0x9C];
    float spin;
    u8 unkA8[0xF0 - 0xA8];
    float speed;
    u8 unkF4[0xF8 - 0xF4];
    s32 heading;
    u8 unkFC[0x2C0 - 0xFC];
    s32 boosted;
    u8 unk2C4[0x2E8 - 0x2C4];
    float noseX;
    float noseY;
    float noseZ;
} Racer; /* 0x2F4 bytes */

extern Racer D_80103BF0[];
extern s32 D_80101B1C;
extern float D_80095F9C;
extern float (*D_80103AF0)[4];
extern float (*D_8007F8C8)[3][4];
extern const float D_800871F8[];
extern const float D_80087228[];
extern const float D_80087138[];
extern const float D_80087168[];
extern Vec3f D_80088080;
extern Vec3f D_8008808C;
extern Vec3f D_800880BC;
extern Vec3f D_800880C8;
extern float D_800880E0;
extern float D_800880F0, D_800880F4, D_800880F8, D_800880FC;
extern Vec3f D_80088130[4];
extern float D_8006D17C;
extern s32 D_80086A00[];
extern s32 D_80086A08[];
extern Player *D_80105F18[];
extern u32 D_8007F974;
extern s32 D_8006DA10;
extern RacerModel *D_8012C2D4;
extern float D_80105EA8;
extern float D_80103948;
extern float D_8010010C;
extern float sqrtf(float);
extern float func_80042A30(float);
extern Skid *func_800408D0(RacerModel *);
extern void func_8004094C(Racer *, s32);
extern s32 func_800098E0(Racer *, Racer *);
extern void func_80018160(s32, RacerModel *, s32);
extern void func_80017F10(s32, Racer *, s32);
extern void func_80046BCC(Racer *, float);
extern Spark *func_8003C1D4(RacerModel *, Vec3f *);
extern float func_800421A8(s32, float *);
extern s32 func_8002837C(float *);

static __inline__ void Bump(Racer *r, Vec3f *d)
{
    r->bump.x = d->x;
    r->bump.y = d->y;
    r->bump.z = d->z;
    r->vel.x += d->x;
    r->vel.y += d->y;
    r->vel.z += d->z;
}

/* Collide racer `self` (about to move to `pos`) with the other racers. */
s32 func_80007B5C(Racer *self, Vec3f *pos)
{
    float rv;
    Racer *other;
    Vec3f *v;
    Vec3f *w;
    float md;
    float cl;
    float sm;
    float mi;
    float (*m)[4];
    s32 i;
    u32 hit;
    s32 d;
    s32 n;
    s32 j;
    u32 f;
    u32 g;
    float dx;
    float dy;
    float dz;
    float dist;
    float r;
    float fs;
    float rs;
    float fo;
    float ro;
    float mid;
    float a;
    float nx, nz, vx, vz;
    float ex;
    float ey;
    float speed;
    float dv;
    float inv;
    float s;
    float c;
    Skid *skid;
    Spark *spark;
    RacerModel *model;

    if (self->flags & 0x80) {
        self->flags &= ~0x80;
        return 0;
    }
    hit = 0;
    for (i = 0; i < D_80101B1C; i++) {
        other = &D_80103BF0[i];
        if (other == self) {
            continue;
        }
        other->flags &= ~0x04000000;
        d = other->progress - self->progress;
        if (d < 0) {
            d = -d;
        }
        if (d > 0x600) {
            continue;
        }
        D_80088080.x = dx = other->pos.x - pos->x;
        D_80088080.z = dz = other->pos.z - pos->z;
        dist = dx * dx + dz * dz;
        if (dist > 331776.0f) {
            continue;
        }
        D_80088080.y = dy = other->pos.y - pos->y;
        r = D_80095F9C + *other->model->radius;
        dist = dist + dy * dy;
        if (dist > r * r) {
            continue;
        }
        D_80088130[0].x = nx = other->noseX - self->noseX;
        D_80088130[0].z = nz = other->noseZ - self->noseZ;
        D_800880C8.x = vx = other->vel.x - self->vel.x;
        D_800880C8.z = vz = other->vel.z - self->vel.z;
        a = nx * vx + nz * vz;
        if (a > 0.0f) {
            continue;
        }
        m = D_8007F8C8[other->frame];
        D_800880F4 = rs = D_80087168[self->kind];
        r = D_800871F8[self->kind];
        D_800880F8 = fo = D_80087138[other->kind];
        D_800880F0 = fs = D_80087138[self->kind];
        D_800880FC = ro = D_80087168[other->kind];
        D_80088130[0].x = r * D_80103AF0[0][2];
        D_80088130[0].y = r * D_80103AF0[1][2];
        D_80088130[0].z = r * D_80103AF0[2][2];
        r = D_80087228[other->kind];
        D_80088130[3].x = dx + r * m[0][2];
        D_80088130[3].y = dy + r * m[1][2];
        D_80088130[3].z = dz + r * m[2][2];
        ex = D_80088130[3].x - D_80088130[0].x;
        ey = D_80088130[3].y - D_80088130[0].y;
        dv = D_80088130[3].z - D_80088130[0].z;
        dist = fs + ro;
        dist = dist * dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 2;
            break;
        }
        r = D_800871F8[other->kind];
        D_80088130[2].x = dx + r * m[0][2];
        D_80088130[2].y = a = dy + r * m[1][2];
        D_80088130[2].z = dz = dz + r * m[2][2];
        ex = D_80088130[2].x - D_80088130[0].x;
        ey = D_80088130[2].y - D_80088130[0].y;
        dv = D_80088130[2].z - D_80088130[0].z;
        dist = fs + fo;
        dist = dist * dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 1;
            break;
        }
        r = D_80087228[self->kind];
        D_80088130[1].x = r * D_80103AF0[0][2];
        D_80088130[1].y = r * D_80103AF0[1][2];
        D_80088130[1].z = dx = r * D_80103AF0[2][2];
        ex = D_80088130[2].x - D_80088130[1].x;
        ey = D_80088130[2].y - D_80088130[1].y;
        dv = D_80088130[2].z - D_80088130[1].z;
        dist = rs + fo;
        dist = dist * dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 3;
            break;
        }
        ex = D_80088130[3].x - D_80088130[1].x;
        ey = D_80088130[3].y - D_80088130[1].y;
        dv = D_80088130[3].z - D_80088130[1].z;
        dist = rs + ro;
        dist = dist * dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 4;
            break;
        }
        D_800880F0 = mid = (fs + rs) * 0.5f;
        D_80088130[0].x = (D_80088130[1].x + D_80088130[0].x) * 0.5f;
        D_80088130[0].y = (D_80088130[1].y + D_80088130[0].y) * 0.5f;
        D_80088130[0].z = (D_80088130[1].z + D_80088130[0].z) * 0.5f;
        ex = D_80088130[3].x - D_80088130[0].x;
        ey = D_80088130[3].y - D_80088130[0].y;
        dv = D_80088130[3].z - D_80088130[0].z;
        dist = mid + fo;
        dist = dist * dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 3;
            break;
        }
        ex = D_80088130[2].x - D_80088130[0].x;
        ey = D_80088130[2].y - D_80088130[0].y;
        dv = D_80088130[2].z - D_80088130[0].z;
        dist = mid + ro;
        dist = dist * dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 2;
            break;
        }
    }
    if (hit != 0) {
        other->flags |= 0x80;
        rv = self->speed - other->speed;
        r = -D_80088080.y;
        if ((rv < 0.0f ? -rv : rv) < 7.822222f) {
            r = 0.0f;
        }
        f = other->flags;
        if (f & 0x100000) {
            r -= 144.0f;
        }
        g = self->flags;
        if (g & 0x100000) {
            r += 144.0f;
        }
        if (f & 0x200000) {
            r += 112.0f;
        }
        if (g & 0x200000) {
            r -= 112.0f;
        }
        if (r >= 128.0f) {
            if (other->boosted == 0) {
                if (!(f & 0x04000000)) {
                    D_800880BC.x = other->vel.x * 0.85f - other->vel.x;
                    D_800880BC.z = other->vel.z * 0.85f - other->vel.z;
                    if (other->vel.y > 0.0f) {
                        D_800880BC.y = other->vel.y * 0.85f - other->vel.y;
                    } else {
                        D_800880BC.y = 0.0f;
                    }
                    v = &D_800880BC;
                    Bump(other, v);
                }
                other->vel.y -= self->speed * 0.05f + self->tyre->mass * func_80042A30(other->tyre->mass) * D_8006D17C;
                other->flags |= 0x04000000;
            }
            if (!(self->flags & 0x02000000)) {
                if ((self->flags & 0x100008) != 0x100000) {
                    self->vel.x *= 0.95f;
                    self->vel.z *= 0.95f;
                } else {
                    self->vel.x *= 1.1f;
                    self->vel.z *= 1.1f;
                }
                skid = self->skid = func_800408D0(other->model);
                if (skid != NULL) {
                    if (self->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    func_8004094C(self, self->skid->kind);
                    if (other->flags & 2) {
                        func_80018160(D_80086A00[func_800098E0(other, self)], other->model, 0xFF);
                    } else if (self->flags & 2) {
                        func_80018160(D_80086A00[func_800098E0(other, self)], self->model, 0xFF);
                    }
                }
            }
            return 0x80;
        }
        if (r <= -128.0f) {
            if (self->boosted == 0) {
                if (!(g & 0x04000000)) {
                    D_800880BC.x = self->vel.x * 0.85f - self->vel.x;
                    D_800880BC.z = self->vel.z * 0.85f - self->vel.z;
                    if (self->vel.y > 0.0f) {
                        D_800880BC.y = self->vel.y * 0.85f - self->vel.y;
                    } else {
                        D_800880BC.y = 0.0f;
                    }
                    v = &D_800880BC;
                    Bump(self, v);
                }
                self->vel.y -= other->speed * 0.05f + other->tyre->mass * func_80042A30(self->tyre->mass) * D_8006D17C;
                self->flags |= 0x04000000;
            }
            if (!(other->flags & 0x02000000)) {
                if ((other->flags & 0x100008) != 0x100000) {
                    other->vel.x *= 0.95f;
                    other->vel.z *= 0.95f;
                } else {
                    other->vel.x *= 1.1f;
                    other->vel.z *= 1.1f;
                }
                skid = other->skid = func_800408D0(self->model);
                if (skid != NULL) {
                    if (other->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    func_8004094C(other, other->skid->kind);
                    if (other->flags & 2) {
                        func_80018160(D_80086A00[func_800098E0(self, other)], other->model, 0xFF);
                    } else if (self->flags & 2) {
                        func_80018160(D_80086A00[func_800098E0(self, other)], self->model, 0xFF);
                    }
                }
            }
            return 0x100;
        }
        if (g & 0x06000000) {
            j = 0x100;
            if (g & 0x02000000) {
                j = 0x80;
            }
            return j;
        }
        D_800880C8.y = sm = other->vel.y - self->vel.y;
        a = sqrtf(D_800880C8.x * D_800880C8.x + sm * sm + D_800880C8.z * D_800880C8.z);
        D_800880E0 = a * 0.0036525426f;
        if (D_800880E0 > 1.0f) {
            D_800880E0 = 1.0f;
        }
        n = D_800880E0 * 9.0f;
        if (other->flags & 2) {
            func_80017F10(D_80086A08[n], other, 0xFF);
        } else {
            func_80017F10(D_80086A08[n], self, 0xFF);
        }
        func_80046BCC(self, D_800880E0);
        func_80046BCC(other, D_800880E0);
        if ((self->flags | other->flags) & 2) {
            w = &D_80088130[0];
            w->x = self->vel.x;
            w->y = self->vel.y;
            w->z = self->vel.z;
            if (self->progress <= other->progress) {
                model = other->model;
                w->x += D_800880C8.x * 0.2f;
                w->y += D_800880C8.y * 0.2f;
                w->z += D_800880C8.z * 0.2f;
            } else {
                model = D_8012C2D4;
                w->x += D_800880C8.x * 0.8f;
                w->y += D_800880C8.y * 0.8f;
                w->z += D_800880C8.z * 0.8f;
            }
            spark = func_8003C1D4(model, w);
            if (spark != NULL) {
                spark->x = pos->x + D_80088080.x * 0.5f;
                spark->y = pos->y + D_80088080.y * 0.5f;
                spark->z = pos->z + D_80088080.z * 0.5f;
                if ((spark->owner != (s32)D_80105F18[0] && (D_80105F18[0]->flags & D_8007F974)) || D_8006DA10 == 2) {
                    spark->x += D_80103AF0[0][2] * 256.0f;
                    spark->y += D_80103AF0[1][2] * 256.0f;
                    spark->z += D_80103AF0[2][2] * 256.0f;
                }
            }
        }
        D_80088080.x = other->pos.x - self->pos.x;
        D_80088080.y = other->pos.y - self->pos.y;
        D_80088080.z = other->pos.z - self->pos.z;
        inv = D_80088080.x * D_80088080.x + D_80088080.y * D_80088080.y + D_80088080.z * D_80088080.z;
        inv = func_80042A30(sqrtf(inv));
        D_80088080.x *= inv;
        D_80088080.y *= inv;
        D_80088080.z *= inv;
        a = func_80042A30(a);
        D_800880C8.x *= a;
        D_800880C8.y *= a;
        D_800880C8.z *= a;
        D_800880F0 = self->speed + other->speed;
        if (!(other->flags & 0x20)) {
            D_80088130[0].x = func_800421A8(self->heading, &D_80088130[0].z);
            D_80088130[2].x = func_800421A8(func_8002837C(&other->yaw), &D_80088130[2].z);
            r = D_80088130[0].x * D_80088130[2].x + D_80088130[0].z * D_80088130[2].z;
            if (r < 0.0f) {
                a = (r + 1.0f) * 0.3926991f;
            } else {
                a = (1.0f - r) * 0.3926991f;
            }
            if (D_80088130[2].z * D_80088130[0].x - D_80088130[2].x * D_80088130[0].z < 0.0f) {
                a = -a;
            }
            a *= self->tyre->grip * self->speed * func_80042A30(other->tyre->grip * D_800880F0);
            if (other->boosted != 0) {
                a *= 0.5f;
            }
            if (self->boosted != 0) {
                a *= 1.5f;
            }
            switch (hit) {
            case 1:
                other->spin += a;
                break;
            case 3:
                other->spin += a;
                break;
            case 2:
            case 4:
                other->spin -= a;
                break;
            }
            if (other->spin > 0.18f) {
                other->spin = 0.18f;
            } else if (other->spin < -0.18f) {
                other->spin = -0.18f;
            }
            other->yaw += D_80105EA8 * other->spin * 6.8356525e8f;
        }
        if (!(self->flags & 0x20)) {
            D_80088130[0].x = func_800421A8(other->heading, &D_80088130[0].z);
            D_80088130[2].x = func_800421A8(func_8002837C(&self->yaw), &D_80088130[2].z);
            r = D_80088130[0].x * D_80088130[2].x + D_80088130[0].z * D_80088130[2].z;
            if (r < 0.0f) {
                a = (r + 1.0f) * 0.3926991f;
            } else {
                a = (1.0f - r) * 0.3926991f;
            }
            if (D_80088130[2].z * D_80088130[0].x - D_80088130[2].x * D_80088130[0].z < 0.0f) {
                a = -a;
            }
            a *= other->tyre->grip * other->speed * func_80042A30(self->tyre->grip * D_800880F0);
            if (self->boosted != 0) {
                a *= 0.5f;
            }
            if (other->boosted != 0) {
                a *= 1.5f;
            }
            switch (hit) {
            case 1:
                self->spin += a;
                break;
            case 3:
                self->spin += a;
                break;
            case 2:
            case 4:
                self->spin -= a;
                break;
            }
            if (self->spin > 0.18f) {
                self->spin = 0.18f;
            } else if (self->spin < -0.18f) {
                self->spin = -0.18f;
            }
            self->yaw += D_80105EA8 * self->spin * 6.8356525e8f;
        }
        D_80088130[1].x = self->vel.x;
        D_80088130[1].y = self->vel.y;
        D_80088130[1].z = self->vel.z;
        mi = func_80042A30(self->tyre->mass + other->tyre->mass);
        md = self->tyre->mass - other->tyre->mass;
        D_8008808C.y = 0.2f;
        D_8008808C.x = D_80088080.x * 0.6f * D_800880C8.x;
        D_8008808C.z = D_80088080.z * 0.6f * D_800880C8.z;
        D_80088130[0].x = (D_80103948 * D_8008808C.x - D_8010010C * D_8008808C.z) * 1.75f;
        D_80088130[0].z = D_8010010C * D_8008808C.x + D_80103948 * D_8008808C.z;
        D_8008808C.x = a = D_80103948 * D_80088130[0].x + D_8010010C * D_80088130[0].z;
        D_8008808C.z = D_80103948 * D_80088130[0].z - D_8010010C * D_80088130[0].x;
        D_8008808C.x = cl = a < 0.0f ? -a + 0.1f : a + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.x = 1.0f;
        }
        D_8008808C.z = cl = D_8008808C.z < 0.0f ? -D_8008808C.z + 0.1f : D_8008808C.z + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.z = 1.0f;
        }
        D_800880BC.x = (self->vel.x * md + 2.0f * other->tyre->mass * other->vel.x) * mi * D_8008808C.x;
        D_800880BC.y = (self->vel.y * md + 2.0f * other->tyre->mass * other->vel.y) * mi * D_8008808C.y;
        D_800880BC.z = (self->vel.z * md + 2.0f * other->tyre->mass * other->vel.z) * mi * D_8008808C.z;
        D_800880BC.x += self->vel.x * (1.0f - D_8008808C.x);
        D_800880BC.y += self->vel.y * (1.0f - D_8008808C.y);
        D_800880BC.z += self->vel.z * (1.0f - D_8008808C.z);
        D_800880BC.x -= D_80088080.x * 7.822222f;
        D_800880BC.z -= D_80088080.z * 7.822222f;
        D_800880BC.x -= self->vel.x;
        D_800880BC.y -= self->vel.y;
        D_800880BC.z -= self->vel.z;
        self->vel.x += D_800880BC.x;
        self->vel.y += D_800880BC.y;
        self->vel.z += D_800880BC.z;
        self->bump.x = D_800880BC.x;
        self->bump.y = D_800880BC.y;
        self->bump.z = D_800880BC.z;
        md = -md;
        c = func_800421A8(func_8002837C(&other->yaw), &s);
        D_8008808C.x = D_80088080.x * 0.6f * D_800880C8.x;
        D_8008808C.z = D_80088080.z * 0.6f * D_800880C8.z;
        D_80088130[0].x = (s * D_8008808C.x - c * D_8008808C.z) * 1.75f;
        D_80088130[0].z = c * D_8008808C.x + s * D_8008808C.z;
        D_8008808C.x = s * D_80088130[0].x + c * D_80088130[0].z;
        D_8008808C.z = s * D_80088130[0].z - c * D_80088130[0].x;
        D_8008808C.x = cl = D_8008808C.x < 0.0f ? -D_8008808C.x + 0.1f : D_8008808C.x + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.x = 1.0f;
        }
        D_8008808C.z = cl = D_8008808C.z < 0.0f ? -D_8008808C.z + 0.1f : D_8008808C.z + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.z = 1.0f;
        }
        D_800880BC.x = (other->vel.x * md + 2.0f * self->tyre->mass * D_80088130[1].x) * mi * D_8008808C.x;
        D_800880BC.y = (other->vel.y * md + 2.0f * self->tyre->mass * D_80088130[1].y) * mi * D_8008808C.y;
        D_800880BC.z = (other->vel.z * md + 2.0f * self->tyre->mass * D_80088130[1].z) * mi * D_8008808C.z;
        D_800880BC.x += other->vel.x * (1.0f - D_8008808C.x);
        D_800880BC.y += other->vel.y * (1.0f - D_8008808C.y);
        D_800880BC.z += other->vel.z * (1.0f - D_8008808C.z);
        D_800880BC.x += D_80088080.x * 7.822222f;
        D_800880BC.z += D_80088080.z * 7.822222f;
        D_800880BC.x -= other->vel.x;
        D_800880BC.y -= other->vel.y;
        D_800880BC.z -= other->vel.z;
        other->vel.x += D_800880BC.x;
        other->vel.y += D_800880BC.y;
        other->vel.z += D_800880BC.z;
        other->bump.x = D_800880BC.x;
        other->bump.y = D_800880BC.y;
        other->bump.z = D_800880BC.z;
        self->pos.x = self->pos.x * 0.6f + pos->x * 0.4f;
        self->pos.y = self->pos.y * 0.6f + pos->y * 0.4f;
        self->pos.z = self->pos.z * 0.6f + pos->z * 0.4f;
        return 1;
    }
    return 0;
}
