/* Parked non-matching draft (2026-10-16): asm_diff 15651, size 2,336 of 2,324.
 * Structure follows retail: two list-registration copies in phase 1 (found
 * blocks after the append, do-while id searches), goto inner loops with the
 * next element loaded at the bottom, out-of-line hit blocks. Left: loop.c
 * strength-reduces &wheel->nx / &wheel->px (call args) into s8 and a stack
 * slot (frame 0x70 vs 0x60); retail recomputes them from s5 at each call.
 * 2026-10-22 (pass 34): 492/175 -> 370/102 masked.
 * - The call arguments go through `nrm = &wheel->nx; pnt = &wheel->px;`
 *   set before each of the five calls. Pointers set more than once are
 *   not givs (loop.c record_giv needs a single set), so they are not
 *   strength-reduced into s8 and a stack slot; retail recomputes both
 *   from the wheel pointer at each call and has the 0x60 frame.
 * - Phase 1: each arm's not-found block is `*q = t; q[8] = c; q += 16;
 *   nA++; mm = 1; vid = v->id; ids = D_8006EBC8[nA]; goto store;`, the
 *   found blocks fall into shared `inc: mm++; store: *q = mm; *ids =
 *   vid;` labels (retail's cross-jumped tails); foundB starts with q += 16.
 * - setA stores wheel->tri first; setB computes surface before unk50.
 * Left: p/tri s1/s2 swap (tri's alloc priority 6*81/200 beats p's
 *   5*55/138); retail copies x/z into $f12/$f0 before the bc1t in the
 *   three block loops (as in 8003DE0C); base-load order in phase 1.
 * 2026-10-23 (pass 35): 370/102 -> 364/98 masked. nB is set to -1 before
 *   nA (retail initialises s7 first), and the A-arm append stores the
 *   cell (q[8]) before the triangle. Left as before; also seen: retail's
 *   phase-1 search counter and id pointer share s0, and in loopB the
 *   `D_8015E6F4 - k` index starts from a copy of k made in the bc1t delay
 *   slot.
 * 2026-10-25 (pass 37): 364/98 -> 362/94 masked. In loopB and loopA the
 *   table index goes through a copy `n = k;` taken before the radius test
 *   (`D_8006EBCC[D_8015E6F4 - n]`): n is used later in the function, so CSE
 *   keeps n canonical and the copy survives, giving retail's `addu a0,s0`
 *   in the bc1t delay slot and a plain (non-likely) bc1t. Retail does the
 *   same with the hitA search counter (a copy of the D_800903F0 load) and
 *   with nA/k loaded into a temp then copied; the loopS/F/R x/z argument
 *   copies before bc1t are likely the same mechanism, but no source
 *   variable both lives past x/z and fits there.
 * 2026-10-26 (pass 38): 362 -> 343. loopS/F/R square and sum in place
 *   (`dx = x - tri->x; dx *= dx; dz = tri->z; dz = z - dz; dz *= dz; dx += dz;`),
 *   then `dz = x; h = z;` before the test and the call takes (dz, h):
 *   retail's `mov.s f0,f22` delay-slot copy into f0 (h, used later, stays
 *   canonical). The x copy (f12) still moves into the call block: x is
 *   used after the loops (the miss-path height), so it outlives dz and CSE
 *   folds the copy. In 8003DA6C/8003DE0C the copy targets are the
 *   parameters, which are set again in the loops.
 * 2026-10-27 (pass 42): kscore 343 -> 227 raw, 84 -> 42 masked. Semtested
 *   identical to the pass-38 draft (5,000 seeds, content-hashing stubs; the
 *   harness detects mutations in every section).
 *   - CSE keeps a register copy only if the copy's destination is used
 *     textually later than its source (cse.c make_regs_eqv). The miss path
 *     computes `dx = px - x; dx *= nx; dz = pz - z; dz *= nz; dz += dx;
 *     dz *= h;` so dz is used after x/z: retail's `dz = x` (mov.s f12,f20)
 *     before bc1t survives. A separate `dist = dz + dx` before `dz = x; h =
 *     z;` gives the compare/call block exactly (r *= r, sum in f0).
 *   - loopA/loopB: `r = radius; r *= r; ... dz += dx; if (!(r < dz))`.
 *   - One s32 `key` holds every loaded count/value that retail copies into
 *     a saved register (cell, D_8015E6F4, D_800903F0, D_800903F0 + 1,
 *     the clamped offset, D_8012C4FC): key is used last (setA/setB), so it
 *     stays canonical and the a1 -> s6/s0 copies appear. `count` from the
 *     cell block is key too; the block total is loaded into k.
 *   - p is an s32 cursor over the lists; it first holds D_8015E5CC
 *     (`p = (s32 *)D_8015E5CC; key = p[1];`, retail lw s1 / lw a1,4(s1)).
 *   - Phase 1 appends: `tbl = D_8006EBC8/CC; ... ids = tbl[n];` so the two
 *     arms end identically and jump2 cross-jumps the tails (retail j into
 *     the B arm). Hit blocks: `m` is the hitA search counter and the index
 *     copy in loopA/loopB; k counts the id searches; `n` holds the new
 *     count; `info >>= 16` in place; `last = wheel->tri` in the !nB arm.
 *   Left (registers): p/tri swap (tri priority 6*71/195 vs p 5*59/144;
 *   with obj and tri as one variable the priorities are 20538 vs 20486,
 *   i.e. retail looks like one pointer for both, which would be cross-type
 *   reuse); the m copy before bc1t (retail bc1t + `addu a0,s0`, ours
 *   bc1tl); retail computes the cell address and the start triangle in
 *   the destination variable's register (s4/s2), which only the
 *   variable itself can produce; loopF/loopR load the radius first.
 * 2026-10-27 (pass 44): kscore 227 -> 67 raw, 42 -> 20 masked; semtest
 *   3,000 seeds identical to the pass-42 draft. Evidence-backed one-variable
 *   forms (user ruling: accepted when retail's registers prove them):
 *   - Phase 1: k (s0) is also the id-table cursor: `k = (s32)D_8006EBC8;
 *     k += nA * 4; k = *(s32 *)k;` (retail loads the table, the address and
 *     the ids pointer all into s0). One s32 `t` holds the triangle/object
 *     and the count (a1); one `c` holds the cell and the id (a3).
 *   - obj and tri are one pointer (tri; obj uses cast to Obj *), and p holds
 *     the cell before the func_8004904C call (retail lw s1,16(s3)).
 *   - m (a0) carries the shape pointer, the table index, its address
 *     (`m = (s32)D_8006EBCC + m * 4`) and the ids pointer at hitB/addA.
 *   - n (t0) holds wheel->tri in the !nB arm (`n -= sizeof(Tri)` for
 *     D_80097150) and the D_800963BC value; key holds the clamped offset,
 *     the quotient and the forward count (a1).
 *   - Block-scoped `float dist;` in loopS/loopF/loopR: block-local pseudos
 *     go through local-alloc first, so dist takes f0 and r f2 as in retail.
 *   - D_8012C128 volatile: retail loads it twice in one block before loopR.
 *   - `dx = obj->x; dx = x - dx;` (same-type reuse) loads into dx's f4.
 *   Left: the phase-1 do-while counter (vc) takes v1 (retail a2, so every
 *   phase-1 global is one register off: retail's vc must conflict with the
 *   table temp in v1 yet rank below q and t); loopF/loopR schedule the
 *   radius load after the dz chain (retail first); `info` in t0 (merging
 *   it into n flips the p/tri priority: tri 6*95/270 vs p 5*63/151);
 *   start-triangle address built in v0, not s2.
 * 2026-10-28 (pass 45): kscore 67/20 -> 20/15 (best file; semtest 3,000
 *   seeds identical to the pass-44 draft). Evidence-backed forms:
 *   - Phase 1 is exact: q and t are the same variables as phase 2's m (a0)
 *     and key (a1). The merged pseudos outrank the search counter vc, which
 *     then takes a2 after conflicting with the table temp in v1 (foundB:
 *     `vc = key - 1` before the table address).
 *   - hitA append: `*(s32 *)((s32)p + 32) = nA` (a non-in-struct store, so
 *     it stays after the scalar global loads as in retail); the table index
 *     shift happens before key is reloaded.
 *   - `tri = (Tri *)n + 1` before `if (n != 0)` (retail's addiu s2,t0,36
 *     sits in the beq delay slot, filled from before the branch);
 *   (The pass-45 permuter form that moved `n = p[16]` into the hitB loop
 *   is not used; see pass 46.)
 * 2026-10-28 (pass 46): kscore 24/12 -> 15/12 (semtest 3,000 seeds
 *   identical to the pass-45 draft; mutants caught: *35 start triangle
 *   crashes, `n | D_8007F954` 68/1000). p/tri and key/n allocation fixed
 *   with retail-backed forms only (global.c priority =
 *   floor_log2(refs) * refs / live_length):
 *   - Start triangle: `tri = tri * sizeof(Tri); tri = tri + blk + 24;`.
 *     Retail multiplies into s2 (`sll s2,v0,2`), i.e. the product is
 *     assigned to tri itself. Combine then folds one tri set, so tri has
 *     97 refs (6*97/281 = 20711) and p (5*63/150 = 21000) keeps s1 with no
 *     extra p reference.
 *   - info merged into n (retail t0) and setB's `key = n & D_8007F954;
 *     wheel->surface = key;` (retail `and a1,t0,v0`: the surface goes into
 *     key's register in setB only; setA uses a temp, `and v0`). The extra
 *     key refs keep key (7*142/158) above n (5*60/48), so key gets a1 and
 *     n t0 as in retail.
 *   - Forward block `n -= sizeof(Tri)` after the division, B-arm `key = 1`
 *     right after `nB++` (retail order), A-arm `key = 1` after `c = v->id`.
 *   Left (15): the A-arm `key = 1` (retail: right after nA++; that order
 *   lengthens key to 162 insns and n wins a1 -- retail's key must have ~3
 *   more weighted refs or n a longer life); retail's exact start triangle
 *   (`tri = tri + blk; tri += 24;`, which gives tri 103 refs and needs p at
 *   64 refs -- e.g. a duplicated hitA store tail, which jump2 merges, does
 *   lift p to 65 but also n to 62/45); retail's key copy before the loopS
 *   test (`addu v0,a1,zero; beq v0`); loopF/loopR radius loads first
 *   (sched1 FP-multiplier blocking, all orders identical). Structured
 *   (do/for) loops for loopB/S/A/F/R make loop.c create givs retail lacks. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float radius;
} Shape;

typedef struct {
    u32 flags;
    Shape *shape;
    s32 unk8;
    u32 info;
    s32 unk10;
    float x;
    float y;
    float z;
    s32 unk20;
} Tri; /* static triangle, 0x24 bytes */

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    s32 unk18;
    u32 info;
    u8 unk20[0x30 - 0x20];
    float x;
    float y;
    float z;
    u8 unk3C[0x54 - 0x3C];
    Shape *shape;
} Obj;

typedef struct {
    void *tri[8];
    s32 cell[8];
    s32 count[8];
} TriList;

typedef struct {
    u32 flags;
    u8 unk4[0x8];
    s32 *block;
} Cell; /* 16 bytes */

typedef struct {
    u32 flags;
    u8 unk4[0x1C - 0x4];
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
    float px;
    float py;
    float pz;
    float height;
    u8 unk44[0x48 - 0x44];
    s32 surface;
    s32 type;
    s32 unk50;
    Obj *obj;
    Tri *tri;
    s32 cell;
    s32 id;
    s32 miss;
} Wheel; /* 0x68 bytes */

typedef struct {
    s32 unk0;
    s32 cell;
} Probe;

extern Probe *D_8015E5CC;
extern TriList *D_8006EBC0;
extern TriList *D_8006EBC4;
extern s32 **D_8006EBC8;
extern s32 **D_8006EBCC;
extern s32 D_800903F0;
extern s32 D_8015E6F4;
extern Cell *D_80103AFC;
extern s32 D_8015E5D4;
extern s32 *D_800963BC;
extern Tri *D_80097150;
extern volatile s32 D_8012C128;
extern s32 D_8012C4FC;
extern u32 D_8007F954;
extern void func_8004904C(Cell *, s32, s32);
extern float func_8003EE58(float, float, Obj *, float *, float *);
extern float func_8003EDAC(float, float, Tri *, float *, float *);
extern float func_80042A30(float);

/* Find the ground under each of the four wheels: register the triangles
   and objects the wheels stood on last frame in the shared lists, then for
   each wheel test the objects and triangles of its cell (starting near the
   last triangle) and record the hit, or keep the old plane and count a
   miss. */
void func_8003D0A0(Wheel *wheel)
{
    Wheel *v;
    s32 j;
    s32 c;
    s32 vc;
    Probe *saved;
    TriList *list;
    s32 *p;
    Tri *tri;
    s32 *blk;
    s32 nA;
    s32 nB;
    s32 i;
    s32 k;
    s32 n;
    s32 m;
    float x;
    float z;
    float h;
    float r;
    float dx;
    float dz;
    s32 key;
    float *nrm;
    float *pnt;

    saved = D_8015E5CC;
    nB = -1;
    nA = -1;
    for (j = 3, v = wheel; j >= 0; j--, v++) {
        key = (s32)v->tri;
        c = v->cell;
        if (key != 0) {
            m = (s32)D_8006EBC0->tri;
            for (k = nA; k >= 0; k--, m += 4) {
                if (*(s32 *)m == key) {
                    goto foundA;
                }
            }
            *(s32 *)m = key;
            k = (s32)D_8006EBC8;
            nA++;
            ((s32 *)m)[8] = c;
            m += 64;
            c = v->id;
            key = 1;
            k += nA * 4;
            k = *(s32 *)k;
            goto store;
        foundA:
            k = nA - k;
            c = v->id;
            m += 64;
            key = *(s32 *)m;
            k = (s32)D_8006EBC8 + k * 4;
            k = *(s32 *)k;
            vc = key - 1;
            do {
                if (*(s32 *)k == c) {
                    goto next;
                }
                vc--;
                k += 4;
            } while (vc >= 0);
            goto inc;
        } else {
            key = (s32)v->obj;
            m = (s32)D_8006EBC4->tri;
            if (key == 0) {
                continue;
            }
            for (k = nB; k >= 0; k--, m += 4) {
                if (*(s32 *)m == key) {
                    goto foundB;
                }
            }
            *(s32 *)m = key;
            k = (s32)D_8006EBCC;
            nB++;
            ((s32 *)m)[8] = c;
            key = 1;
            m += 64;
            c = v->id;
            k += nB * 4;
            k = *(s32 *)k;
            goto store;
        foundB:
            c = v->id;
            m += 64;
            key = *(s32 *)m;
            k = nB - k;
            vc = key - 1;
            k = (s32)D_8006EBCC + k * 4;
            k = *(s32 *)k;
            do {
                if (*(s32 *)k == c) {
                    goto next;
                }
                vc--;
                k += 4;
            } while (vc >= 0);
        inc:
            key++;
        store:
            *(s32 *)m = key;
            *(s32 *)k = c;
        }
    next:;
    }
    D_800903F0 = nA;
    D_8015E6F4 = nB;
    for (i = 3; i >= 0; wheel++, i--) {
        p = (s32 *)wheel->cell;
        func_8004904C(&D_80103AFC[(s32)p], (s32)wheel->x, (s32)wheel->z);
        x = wheel->x;
        z = wheel->z;
        p = (s32 *)D_8015E5CC;
        key = p[1];
        nA = key;
        nB = nA != wheel->cell;
        wheel->cell = nA;
        list = D_8006EBC4;
        p = (s32 *)list->tri;
        key = D_8015E6F4;
        k = key;
        tri = (Tri *)*p;
        if (key >= 0) {
        loopB:
            m = (s32)((Obj *)tri)->shape;
            r = ((Shape *)m)->radius;
            r *= r;
            if (nA == p[8]) {
                D_8015E5D4 = p[16];
                dx = ((Obj *)tri)->x;
                dx = x - dx;
                dx *= dx;
                dz = ((Obj *)tri)->z;
                dz = z - dz;
                dz *= dz;
                dz += dx;
                m = k;
                if (!(r < dz)) {
                    m = D_8015E6F4 - m;
                    m = (s32)D_8006EBCC + m * 4;
                    n = *(s32 *)m;
                    D_800963BC = (s32 *)n;
                    nrm = &wheel->nx;
                    pnt = &wheel->px;
                    h = func_8003EE58(x, z, (Obj *)tri, nrm, pnt);
                    m = (s32)D_800963BC;
                    if (h != 1.1754942e-38f) {
                        goto hitB;
                    }
                }
            }
            k--;
            p++;
            tri = (Tri *)*p;
            if (k >= 0) {
                goto loopB;
            }
        }
        blk = (s32 *)&D_80103AFC[nA];
        blk = ((Cell *)blk)->block;
        D_8015E5D4 = 0;
        blk += 10;
        tri = (Tri *)*blk;
        blk++;
        key = *blk;
        tri = (Tri *)((s32)tri * sizeof(Tri));
        tri = (Tri *)((s32)tri + (s32)blk + 24);
        blk++;
        m = (s32)tri->shape;
        k = key - 1;
        if (key != 0) {
            float dist;

            r = ((Shape *)m)->radius;
        loopS:
            dx = tri->x;
            dx = x - dx;
            dx *= dx;
            dz = tri->z;
            dz = z - dz;
            dz *= dz;
            r *= r;
            dist = dz + dx;
            dz = x;
            h = z;
            if (!(r < dist)) {
                nrm = &wheel->nx;
                pnt = &wheel->px;
                h = func_8003EDAC(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            tri++;
            m = (s32)tri->shape;
            k--;
            r = ((Shape *)m)->radius;
            if (k >= 0) {
                goto loopS;
            }
        }
        D_80097150 = tri;
        list = D_8006EBC0;
        key = D_800903F0;
        p = (s32 *)list->tri;
        tri = (Tri *)*p;
        k = key;
        if (key >= 0) {
        loopA:
            if (nA == p[8]) {
                key = p[16];
                D_8015E5D4 = key;
                dz = tri->z;
                dz = z - dz;
                dx = tri->x;
                dx = x - dx;
                dx *= dx;
                m = (s32)tri->shape;
                r = ((Shape *)m)->radius;
                dz *= dz;
                dz += dx;
                r *= r;
                m = k;
                if (!(r < dz)) {
                    m = D_800903F0 - m;
                    m = (s32)D_8006EBC8 + m * 4;
                    n = *(s32 *)m;
                    D_800963BC = (s32 *)n;
                    nrm = &wheel->nx;
                    pnt = &wheel->px;
                    h = func_8003EDAC(x, z, tri, nrm, pnt);
                    m = (s32)D_800963BC;
                    if (h != 1.1754942e-38f) {
                        goto addA;
                    }
                }
            }
            p++;
            tri = (Tri *)*p;
            k--;
            if (k >= 0) {
                goto loopA;
            }
        }
        k = *blk;
        D_8015E5D4 = 0;
        if (!nB) {
            n = (s32)wheel->tri;
            D_8012C128 = 0;
            tri = (Tri *)n + 1;
            if (n != 0) {
                key = n;
                n -= sizeof(Tri);
                key -= (s32)D_80097150;
                key = (key < 0) ? 0 : key;
                D_80097150 = (Tri *)n;
                key = (u32)key / sizeof(Tri);
                D_8012C128 = key;
                key = k - key;
                key--;
                goto forward;
            }
        } else {
            D_8012C128 = 0;
        }
        tri = D_80097150;
        key = k;
    forward:
        key--;
        k = key;
        if (k >= 0) {
            float dist;

        loopF:
            m = (s32)tri->shape;
            r = ((Shape *)m)->radius;
            dx = tri->x;
            dx = x - dx;
            dx *= dx;
            dz = tri->z;
            dz = z - dz;
            dz *= dz;
            r *= r;
            dist = dz + dx;
            dz = x;
            h = z;
            if (!(r < dist)) {
                nrm = &wheel->nx;
                pnt = &wheel->px;
                h = func_8003EDAC(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            k--;
            tri++;
            if (k >= 0) {
                goto loopF;
            }
        }
        key = D_8012C128;
        k = key - 1;
        tri = D_80097150;
        if (D_8012C128 > 0) {
            float dist;

        loopR:
            m = (s32)tri->shape;
            r = ((Shape *)m)->radius;
            dx = tri->x;
            dx = x - dx;
            dx *= dx;
            dz = tri->z;
            dz = z - dz;
            dz *= dz;
            r *= r;
            dist = dz + dx;
            dz = x;
            h = z;
            if (!(r < dist)) {
                nrm = &wheel->nx;
                pnt = &wheel->px;
                h = func_8003EDAC(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            k--;
            tri--;
            if (k >= 0) {
                goto loopR;
            }
        }
        wheel->flags |= 1;
        wheel->miss++;
        if (nB) {
            wheel->tri = 0;
            wheel->obj = 0;
        }
        h = func_80042A30(wheel->ny);
        dx = wheel->px;
        dx -= x;
        dx *= wheel->nx;
        dz = wheel->pz;
        dz -= z;
        dz *= wheel->nz;
        dz += dx;
        dz *= h;
        dz += wheel->py;
        wheel->height = dz;
        continue;
    hitB:
        k = p[16];
        key = D_8012C4FC;
        k--;
        do {
            if (key == *(s32 *)m) {
                goto setB;
            }
            k--;
            m += 4;
        } while (k >= 0);
        n = p[16];
        n++;
        p[16] = n;
        *(s32 *)m = key;
    setB:
        wheel->obj = (Obj *)tri;
        wheel->id = key;
        wheel->height = h;
        wheel->miss = 0;
        wheel->tri = 0;
        n = ((Obj *)tri)->info;
        key = n & D_8007F954;
        wheel->surface = key;
        n >>= 16;
        wheel->unk50 = n;
        wheel->type = ((Obj *)tri)->flags;
        goto found;
    hitA:
        p = (s32 *)D_8006EBC0->tri;
        key = D_800903F0;
        for (m = key; m >= 0; m--, p++) {
            if ((s32)tri == *p) {
                goto knownA;
            }
        }
        key = D_800903F0;
        key++;
        D_800903F0 = key;
        *p = (s32)tri;
        m = (s32)D_8006EBC8 + key * 4;
        key = D_8012C4FC;
        *(s32 *)((s32)p + 32) = nA;
        m = *(s32 *)m;
        n = 1;
        goto storeA;
    knownA:
        m = D_800903F0 - m;
        m = (s32)D_8006EBC8 + m * 4;
        m = *(s32 *)m;
    addA:
        k = p[16];
        key = D_8012C4FC;
        k--;
        do {
            if (key == *(s32 *)m) {
                goto setA;
            }
            k--;
            m += 4;
        } while (k >= 0);
        n = p[16];
        n++;
    storeA:
        p[16] = n;
        *(s32 *)m = key;
    setA:
        wheel->tri = tri;
        wheel->id = key;
        wheel->height = h;
        wheel->miss = 0;
        wheel->obj = 0;
        n = tri->info;
        wheel->surface = n & D_8007F954;
        n >>= 16;
        wheel->unk50 = n;
        wheel->type = tri->flags;
    found:
        wheel->flags &= ~1;
    }
    D_8015E5CC = saved;
}
