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
 *   (`dx = x - tri->x; dx *= dx; dz = z - tri->z; dz *= dz; dx += dz;`),
 *   then `dz = x; h = z;` before the test and the call takes (dz, h):
 *   retail's `mov.s f0,f22` delay-slot copy into f0 (h, used later, stays
 *   canonical). The x copy (f12) still moves into the call block: x is
 *   used after the loops (the miss-path height), so it outlives dz and CSE
 *   folds the copy. In 8003DA6C/8003DE0C the copy targets are the
 *   parameters, which are set again in the loops. */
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
extern s32 D_8012C128;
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
    Wheel *w;
    Wheel *v;
    void **q;
    void *t;
    void *o;
    s32 j;
    s32 kk;
    s32 mm;
    s32 c;
    s32 vid;
    s32 vc;
    Probe *saved;
    TriList *list;
    void **p;
    s32 *ids;
    s32 *cnt;
    Tri *tri;
    Obj *obj;
    s32 *blk;
    Cell *cp;
    s32 nA;
    s32 nB;
    s32 i;
    s32 k;
    s32 n;
    s32 m;
    s32 id;
    s32 cell;
    s32 changed;
    s32 count;
    float x;
    float z;
    float h;
    float r;
    float dx;
    float dz;
    Shape *shp;
    s32 d;
    s32 key;
    s32 info;
    float *nrm;
    float *pnt;

    saved = D_8015E5CC;
    nB = -1;
    nA = -1;
    for (j = 3, v = wheel; j >= 0; j--, v++) {
        t = v->tri;
        c = v->cell;
        if (t != 0) {
            q = D_8006EBC0->tri;
            for (k = nA; k >= 0; k--, q++) {
                if (*q == t) {
                    goto foundA;
                }
            }
            q[8] = (void *)c;
            *q = t;
            q += 16;
            nA++;
            mm = 1;
            vid = v->id;
            ids = D_8006EBC8[nA];
            goto store;
        foundA:
            k = nA - k;
            vid = v->id;
            q += 16;
            mm = *(s32 *)q;
            ids = D_8006EBC8[k];
            vc = mm - 1;
            do {
                if (*ids == vid) {
                    goto next;
                }
                vc--;
                ids++;
            } while (vc >= 0);
            goto inc;
        } else {
            o = v->obj;
            q = D_8006EBC4->tri;
            if (o == 0) {
                continue;
            }
            for (k = nB; k >= 0; k--, q++) {
                if (*q == o) {
                    goto foundB;
                }
            }
            *q = o;
            q[8] = (void *)c;
            q += 16;
            nB++;
            mm = 1;
            vid = v->id;
            ids = D_8006EBCC[nB];
            goto store;
        foundB:
            q += 16;
            vid = v->id;
            mm = *(s32 *)q;
            k = nB - k;
            ids = D_8006EBCC[k];
            vc = mm - 1;
            do {
                if (*ids == vid) {
                    goto next;
                }
                vc--;
                ids++;
            } while (vc >= 0);
        inc:
            mm++;
        store:
            *(s32 *)q = mm;
            *ids = vid;
        }
    next:;
    }
    D_800903F0 = nA;
    D_8015E6F4 = nB;
    for (i = 3; i >= 0; i--, wheel++) {
        func_8004904C(&D_80103AFC[wheel->cell], (s32)wheel->x, (s32)wheel->z);
        x = wheel->x;
        z = wheel->z;
        nA = D_8015E5CC->cell;
        nB = (nA ^ wheel->cell) != 0;
        wheel->cell = nA;
        list = D_8006EBC4;
        p = list->tri;
        k = D_8015E6F4;
        obj = *p;
        if (k >= 0) {
        loopB:
            r = obj->shape->radius * obj->shape->radius;
            if (nA == ((s32 *)p)[8]) {
                D_8015E5D4 = ((s32 *)p)[16];
                n = k;
                if (!(r < (x - obj->x) * (x - obj->x) + (z - obj->z) * (z - obj->z))) {
                    D_800963BC = D_8006EBCC[D_8015E6F4 - n];
                    nrm = &wheel->nx;
                    pnt = &wheel->px;
                    h = func_8003EE58(x, z, obj, nrm, pnt);
                    ids = D_800963BC;
                    if (h != 1.1754942e-38f) {
                        goto hitB;
                    }
                }
            }
            k--;
            p++;
            obj = *p;
            if (k >= 0) {
                goto loopB;
            }
        }
        blk = D_80103AFC[nA].block;
        D_8015E5D4 = 0;
        blk += 10;
        n = *blk;
        blk++;
        count = *blk;
        tri = (Tri *)(blk + 6) + n;
        blk++;
        shp = tri->shape;
        if (count != 0) {
            k = count - 1;
            r = shp->radius;
        loopS:
            dx = x - tri->x;
            dx *= dx;
            dz = z - tri->z;
            dz *= dz;
            dx += dz;
            dz = x;
            h = z;
            if (!(r * r < dx)) {
                nrm = &wheel->nx;
                pnt = &wheel->px;
                h = func_8003EDAC(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            tri++;
            shp = tri->shape;
            k--;
            r = shp->radius;
            if (k >= 0) {
                goto loopS;
            }
        }
        D_80097150 = tri;
        list = D_8006EBC0;
        p = list->tri;
        k = D_800903F0;
        tri = *p;
        if (k >= 0) {
        loopA:
            if (nA == ((s32 *)p)[8]) {
                D_8015E5D4 = ((s32 *)p)[16];
                dx = x - tri->x;
                dz = z - tri->z;
                n = k;
                if (!(tri->shape->radius * tri->shape->radius < dx * dx + dz * dz)) {
                    D_800963BC = D_8006EBC8[D_800903F0 - n];
                    nrm = &wheel->nx;
                    pnt = &wheel->px;
                    h = func_8003EDAC(x, z, tri, nrm, pnt);
                    ids = D_800963BC;
                    if (h != 1.1754942e-38f) {
                        goto addA;
                    }
                }
            }
            p++;
            tri = *p;
            k--;
            if (k >= 0) {
                goto loopA;
            }
        }
        n = *blk;
        D_8015E5D4 = 0;
        if (!nB) {
            tri = wheel->tri;
            D_8012C128 = 0;
            if (tri != 0) {
                d = (s32)tri - (s32)D_80097150;
                d = (d < 0) ? 0 : d;
                D_80097150 = tri - 1;
                D_8012C128 = (u32)d / sizeof(Tri);
                count = n - D_8012C128 - 1;
                tri++;
                goto forward;
            }
        } else {
            D_8012C128 = 0;
        }
        tri = D_80097150;
        count = n;
    forward:
        k = count - 1;
        if (k >= 0) {
        loopF:
            r = tri->shape->radius;
            dx = x - tri->x;
            dx *= dx;
            dz = z - tri->z;
            dz *= dz;
            dx += dz;
            dz = x;
            h = z;
            if (!(r * r < dx)) {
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
        k = D_8012C128 - 1;
        tri = D_80097150;
        if (D_8012C128 > 0) {
        loopR:
            r = tri->shape->radius;
            dx = x - tri->x;
            dx *= dx;
            dz = z - tri->z;
            dz *= dz;
            dx += dz;
            dz = x;
            h = z;
            if (!(r * r < dx)) {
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
        wheel->height = ((wheel->px - x) * wheel->nx + (wheel->pz - z) * wheel->nz) * h + wheel->py;
        continue;
    hitB:
        count = ((s32 *)p)[16] - 1;
        key = D_8012C4FC;
        do {
            if (key == *ids) {
                goto setB;
            }
            count--;
            ids++;
        } while (count >= 0);
        ((s32 *)p)[16]++;
        *ids = key;
    setB:
        wheel->obj = obj;
        wheel->id = key;
        wheel->height = h;
        wheel->miss = 0;
        wheel->tri = 0;
        info = obj->info;
        wheel->surface = info & D_8007F954;
        wheel->unk50 = info >> 16;
        wheel->type = obj->flags;
        goto found;
    hitA:
        p = D_8006EBC0->tri;
        for (k = D_800903F0; k >= 0; k--, p++) {
            if (tri == *p) {
                goto knownA;
            }
        }
        D_800903F0++;
        *p = tri;
        key = D_8012C4FC;
        ((s32 *)p)[8] = nA;
        ids = D_8006EBC8[D_800903F0];
        n = 1;
        goto storeA;
    knownA:
        ids = D_8006EBC8[D_800903F0 - k];
    addA:
        count = ((s32 *)p)[16] - 1;
        key = D_8012C4FC;
        do {
            if (key == *ids) {
                goto setA;
            }
            count--;
            ids++;
        } while (count >= 0);
        n = ((s32 *)p)[16] + 1;
    storeA:
        ((s32 *)p)[16] = n;
        *ids = key;
    setA:
        wheel->tri = tri;
        wheel->id = key;
        wheel->height = h;
        wheel->miss = 0;
        wheel->obj = 0;
        info = tri->info;
        wheel->surface = info & D_8007F954;
        wheel->unk50 = info >> 16;
        wheel->type = tri->flags;
    found:
        wheel->flags &= ~1;
    }
    D_8015E5CC = saved;
}
