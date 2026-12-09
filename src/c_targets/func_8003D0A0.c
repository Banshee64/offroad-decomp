/* kmc-flags: -g */
/* Wheel ground search. Matched in pass 56 (2026-12-08) after passes 34-55
 * (history in notes/cmatch/m2c-g-sweep-20261012.md).
 * Forms with retail evidence:
 * - loopF/loopR load the radius before the label and again at the bottom
 *   (`if (k >= 0) { load; goto loop; }`, as in matched 8003DA6C). jump2
 *   merges the two copies after scheduling, which keeps the loads first.
 * - loopA loads its list cell the same way. Retail's instructions do not
 *   show this one directly (the copies merge); it is the same loop habit,
 *   and the counted references give p retail's s1 and tri s2.
 * - `count = key--; k = key;` before loopS: retail copies the count
 *   (`move v0,a1`), tests the copy and sets k from key - 1.
 * - Start triangle in three steps, each into tri (retail s2).
 * - One variable for several values where retail uses one register: key
 *   (a1), m (a0), n (t0), k (s0), c (a3), p (s1), tri (s2, also the object).
 * - `dz = x; h = z;` before the radius tests are retail's f12/f0 argument
 *   copies; nrm/pnt are set at each call, so loop.c does not reduce them.
 * - Block-scoped `dist` goes through local-alloc first and takes f0.
 * - gCollFaceOut is volatile: retail loads it twice before loopR. */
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

extern Probe *gStepSection;
extern TriList *gWheelTriSetPtr;
extern TriList *gWheelObjSetPtr;
extern s32 **gWheelTriWheelLists;
extern s32 **gWheelObjWheelLists;
extern s32 D_800903F0;
extern s32 D_8015E6F4;
extern Cell *gTrackSections;
extern s32 gCollFaceCacheCount;
extern s32 *gCollFaceCache;
extern Tri *D_80097150;
extern volatile s32 gCollFaceOut;
extern s32 gCollHitFaceOffset;
extern u32 gLow16Mask;
extern void TrackSectionStep(Cell *, s32, s32);
extern float CollObjContactHeight(float, float, Obj *, float *, float *);
extern float CollContactHeight(float, float, Tri *, float *, float *);
extern float FloatRecipSafe(float);

/* Find the ground under each of the four wheels: register the triangles
   and objects the wheels stood on last frame in the shared lists, then for
   each wheel test the objects and triangles of its cell (starting near the
   last triangle) and record the hit, or keep the old plane and count a
   miss. */
void WheelFindGround(Wheel *wheel)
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
    s32 cell;
    s32 count;
    float x;
    float z;
    float h;
    float r;
    float dx;
    float dz;
    s32 key;
    float *nrm;
    float *pnt;

    saved = gStepSection;
    nB = -1;
    nA = -1;
    for (j = 3, v = wheel; j >= 0; j--, v++) {
        key = (s32)v->tri;
        c = v->cell;
        if (key != 0) {
            m = (s32)gWheelTriSetPtr->tri;
            for (k = nA; k >= 0; k--, m += 4) {
                if (*(s32 *)m == key) {
                    goto foundA;
                }
            }
            *(s32 *)m = key;
            k = (s32)gWheelTriWheelLists;
            nA++;
            key = 1;
            ((s32 *)m)[8] = c;
            m += 64;
            c = v->id;
            k += nA * 4;
            k = *(s32 *)k;
            goto store;
        foundA:
            k = nA - k;
            c = v->id;
            m += 64;
            key = *(s32 *)m;
            k = (s32)gWheelTriWheelLists + k * 4;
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
            m = (s32)gWheelObjSetPtr->tri;
            if (key == 0) {
                continue;
            }
            for (k = nB; k >= 0; k--, m += 4) {
                if (*(s32 *)m == key) {
                    goto foundB;
                }
            }
            *(s32 *)m = key;
            k = (s32)gWheelObjWheelLists;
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
            k = (s32)gWheelObjWheelLists + k * 4;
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
        TrackSectionStep(&gTrackSections[(s32)p], (s32)wheel->x, (s32)wheel->z);
        x = wheel->x;
        z = wheel->z;
        p = (s32 *)gStepSection;
        key = p[1];
        nA = key;
        nB = nA != wheel->cell;
        wheel->cell = nA;
        list = gWheelObjSetPtr;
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
                gCollFaceCacheCount = p[16];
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
                    m = (s32)gWheelObjWheelLists + m * 4;
                    n = *(s32 *)m;
                    gCollFaceCache = (s32 *)n;
                    nrm = &wheel->nx;
                    pnt = &wheel->px;
                    h = CollObjContactHeight(x, z, (Obj *)tri, nrm, pnt);
                    m = (s32)gCollFaceCache;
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
        blk = (s32 *)&gTrackSections[nA];
        blk = ((Cell *)blk)->block;
        gCollFaceCacheCount = 0;
        blk += 10;
        tri = (Tri *)*blk;
        blk++;
        key = *blk;
        tri = (Tri *)((s32)tri * sizeof(Tri));
        tri = (Tri *)((s32)tri + (s32)blk);
        tri = (Tri *)((s32)tri + 24);
        blk++;
        m = (s32)tri->shape;
        count = key--;
        k = key;
        if (count != 0) {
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
                h = CollContactHeight(dz, h, tri, nrm, pnt);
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
        list = gWheelTriSetPtr;
        key = D_800903F0;
        p = (s32 *)list->tri;
        tri = (Tri *)*p;
        k = key;
        if (key >= 0) {
            cell = p[8];
        loopA:
            if (nA == cell) {
                key = p[16];
                gCollFaceCacheCount = key;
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
                    m = (s32)gWheelTriWheelLists + m * 4;
                    n = *(s32 *)m;
                    gCollFaceCache = (s32 *)n;
                    nrm = &wheel->nx;
                    pnt = &wheel->px;
                    h = CollContactHeight(x, z, tri, nrm, pnt);
                    m = (s32)gCollFaceCache;
                    if (h != 1.1754942e-38f) {
                        goto addA;
                    }
                }
            }
            p++;
            tri = (Tri *)*p;
            k--;
            if (k >= 0) {
                cell = p[8];
                goto loopA;
            }
        }
        k = *blk;
        gCollFaceCacheCount = 0;
        if (!nB) {
            n = (s32)wheel->tri;
            gCollFaceOut = 0;
            tri = (Tri *)n + 1;
            if (n != 0) {
                key = n;
                n -= sizeof(Tri);
                key -= (s32)D_80097150;
                key = (key < 0) ? 0 : key;
                D_80097150 = (Tri *)n;
                key = (u32)key / sizeof(Tri);
                gCollFaceOut = key;
                key = k - key;
                key--;
                goto forward;
            }
        } else {
            gCollFaceOut = 0;
        }
        tri = D_80097150;
        key = k;
    forward:
        key--;
        k = key;
        if (k >= 0) {
            float dist;

            m = (s32)tri->shape;
            r = ((Shape *)m)->radius;
        loopF:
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
                h = CollContactHeight(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            k--;
            tri++;
            if (k >= 0) {
                m = (s32)tri->shape;
                r = ((Shape *)m)->radius;
                goto loopF;
            }
        }
        key = gCollFaceOut;
        k = key - 1;
        tri = D_80097150;
        if (gCollFaceOut > 0) {
            float dist;

            m = (s32)tri->shape;
            r = ((Shape *)m)->radius;
        loopR:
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
                h = CollContactHeight(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            k--;
            tri--;
            if (k >= 0) {
                m = (s32)tri->shape;
                r = ((Shape *)m)->radius;
                goto loopR;
            }
        }
        wheel->flags |= 1;
        wheel->miss++;
        if (nB) {
            wheel->tri = 0;
            wheel->obj = 0;
        }
        h = FloatRecipSafe(wheel->ny);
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
        key = gCollHitFaceOffset;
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
        key = n & gLow16Mask;
        wheel->surface = key;
        n >>= 16;
        wheel->unk50 = n;
        wheel->type = ((Obj *)tri)->flags;
        goto found;
    hitA:
        p = (s32 *)gWheelTriSetPtr->tri;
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
        m = (s32)gWheelTriWheelLists + key * 4;
        key = gCollHitFaceOffset;
        *(s32 *)((s32)p + 32) = nA;
        m = *(s32 *)m;
        n = 1;
        goto storeA;
    knownA:
        m = D_800903F0 - m;
        m = (s32)gWheelTriWheelLists + m * 4;
        m = *(s32 *)m;
    addA:
        k = p[16];
        key = gCollHitFaceOffset;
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
        wheel->surface = n & gLow16Mask;
        n >>= 16;
        wheel->unk50 = n;
        wheel->type = tri->flags;
    found:
        wheel->flags &= ~1;
    }
    gStepSection = saved;
}
