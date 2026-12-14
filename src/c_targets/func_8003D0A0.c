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
 * - gCollFaceOut is volatile: retail loads it twice before loopR.
 * - The labelled loops and gotos are retail's block layout; `goto next`
 *   leaves the inner do-while and the wheel's step at once (a `continue`
 *   there would bind to the do-while). The s32 temporaries that hold
 *   pointers stay integers because they are the shared registers above. */
#include "offroad_collision.h"

extern TrackSection *gStepSection;
extern CollWheelSet *gWheelTriSetPtr;
extern CollWheelSet *gWheelObjSetPtr;
extern s32 **gWheelTriWheelLists;
extern s32 **gWheelObjWheelLists;
extern s32 gWheelTriSetLast;
extern s32 gWheelObjSetLast;
extern TrackSection *gTrackSections;
extern s32 gCollFaceCacheCount;
extern s32 *gCollFaceCache;
extern TrackItem *gCollLastItem;
extern volatile s32 gCollFaceOut;
extern s32 gCollHitFaceOffset;
extern u32 gLow16Mask;
extern void TrackSectionStep(TrackSection *, s32, s32);
extern float CollObjContactHeight(float, float, SceneObject *, float *, float *);
extern float CollContactHeight(float, float, TrackItem *, float *, float *);
extern float FloatRecipSafe(float);

/* Find the ground under each of the four wheels: register the triangles
   and objects the wheels stood on last frame in the shared lists, then for
   each wheel test the objects and triangles of its cell (starting near the
   last triangle) and record the hit, or keep the old plane and count a
   miss. */
void WheelFindGround(RacerWheel *wheel)
{
    RacerWheel *v;
    s32 j;
    s32 c;
    s32 vc;
    TrackSection *saved;
    CollWheelSet *list;
    s32 *p;
    TrackItem *tri;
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
        key = (s32)v->groundTri;
        c = v->cell;
        if (key != 0) {
            m = (s32)gWheelTriSetPtr->item;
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
            c = v->groundKey;
            k += nA * 4;
            k = *(s32 *)k;
            goto store;
        foundA:
            k = nA - k;
            c = v->groundKey;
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
            key = (s32)v->groundObj;
            m = (s32)gWheelObjSetPtr->item;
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
            c = v->groundKey;
            k += nB * 4;
            k = *(s32 *)k;
            goto store;
        foundB:
            c = v->groundKey;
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
    gWheelTriSetLast = nA;
    gWheelObjSetLast = nB;
    for (i = 3; i >= 0; wheel++, i--) {
        p = (s32 *)wheel->cell;
        TrackSectionStep(&gTrackSections[(s32)p], (s32)wheel->worldPos.x, (s32)wheel->worldPos.z);
        x = wheel->worldPos.x;
        z = wheel->worldPos.z;
        p = (s32 *)gStepSection;
        key = p[1];
        nA = key;
        nB = nA != wheel->cell;
        wheel->cell = nA;
        list = gWheelObjSetPtr;
        p = (s32 *)list->item;
        key = gWheelObjSetLast;
        k = key;
        tri = (TrackItem *)*p;
        if (key >= 0) {
        loopB:
            m = (s32)((SceneObject *)tri)->model;
            r = ((SceneModel *)m)->radius;
            r *= r;
            if (nA == p[8]) {
                gCollFaceCacheCount = p[16];
                dx = ((SceneObject *)tri)->pos.x;
                dx = x - dx;
                dx *= dx;
                dz = ((SceneObject *)tri)->pos.z;
                dz = z - dz;
                dz *= dz;
                dz += dx;
                m = k;
                if (!(r < dz)) {
                    m = gWheelObjSetLast - m;
                    m = (s32)gWheelObjWheelLists + m * 4;
                    n = *(s32 *)m;
                    gCollFaceCache = (s32 *)n;
                    nrm = &wheel->normal.x;
                    pnt = &wheel->groundPoint.x;
                    h = CollObjContactHeight(x, z, (SceneObject *)tri, nrm, pnt);
                    m = (s32)gCollFaceCache;
                    if (h != 1.1754942e-38f) {
                        goto hitB;
                    }
                }
            }
            k--;
            p++;
            tri = (TrackItem *)*p;
            if (k >= 0) {
                goto loopB;
            }
        }
        blk = (s32 *)&gTrackSections[nA];
        blk = (s32 *)((TrackSection *)blk)->data;
        gCollFaceCacheCount = 0;
        blk += 10;
        tri = (TrackItem *)*blk;
        blk++;
        key = *blk;
        tri = (TrackItem *)((s32)tri * sizeof(TrackItem));
        tri = (TrackItem *)((s32)tri + (s32)blk);
        tri = (TrackItem *)((s32)tri + 24);
        blk++;
        m = (s32)tri->model;
        count = key--;
        k = key;
        if (count != 0) {
            float dist;

            r = ((SceneModel *)m)->radius;
        loopS:
            dx = tri->pos.x;
            dx = x - dx;
            dx *= dx;
            dz = tri->pos.z;
            dz = z - dz;
            dz *= dz;
            r *= r;
            dist = dz + dx;
            dz = x;
            h = z;
            if (!(r < dist)) {
                nrm = &wheel->normal.x;
                pnt = &wheel->groundPoint.x;
                h = CollContactHeight(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            tri++;
            m = (s32)tri->model;
            k--;
            r = ((SceneModel *)m)->radius;
            if (k >= 0) {
                goto loopS;
            }
        }
        gCollLastItem = tri;
        list = gWheelTriSetPtr;
        key = gWheelTriSetLast;
        p = (s32 *)list->item;
        tri = (TrackItem *)*p;
        k = key;
        if (key >= 0) {
            cell = p[8];
        loopA:
            if (nA == cell) {
                key = p[16];
                gCollFaceCacheCount = key;
                dz = tri->pos.z;
                dz = z - dz;
                dx = tri->pos.x;
                dx = x - dx;
                dx *= dx;
                m = (s32)tri->model;
                r = ((SceneModel *)m)->radius;
                dz *= dz;
                dz += dx;
                r *= r;
                m = k;
                if (!(r < dz)) {
                    m = gWheelTriSetLast - m;
                    m = (s32)gWheelTriWheelLists + m * 4;
                    n = *(s32 *)m;
                    gCollFaceCache = (s32 *)n;
                    nrm = &wheel->normal.x;
                    pnt = &wheel->groundPoint.x;
                    h = CollContactHeight(x, z, tri, nrm, pnt);
                    m = (s32)gCollFaceCache;
                    if (h != 1.1754942e-38f) {
                        goto addA;
                    }
                }
            }
            p++;
            tri = (TrackItem *)*p;
            k--;
            if (k >= 0) {
                cell = p[8];
                goto loopA;
            }
        }
        k = *blk;
        gCollFaceCacheCount = 0;
        if (!nB) {
            n = (s32)wheel->groundTri;
            gCollFaceOut = 0;
            tri = (TrackItem *)n + 1;
            if (n != 0) {
                key = n;
                n -= sizeof(TrackItem);
                key -= (s32)gCollLastItem;
                key = (key < 0) ? 0 : key;
                gCollLastItem = (TrackItem *)n;
                key = (u32)key / sizeof(TrackItem);
                gCollFaceOut = key;
                key = k - key;
                key--;
                goto forward;
            }
        } else {
            gCollFaceOut = 0;
        }
        tri = gCollLastItem;
        key = k;
    forward:
        key--;
        k = key;
        if (k >= 0) {
            float dist;

            m = (s32)tri->model;
            r = ((SceneModel *)m)->radius;
        loopF:
            dx = tri->pos.x;
            dx = x - dx;
            dx *= dx;
            dz = tri->pos.z;
            dz = z - dz;
            dz *= dz;
            r *= r;
            dist = dz + dx;
            dz = x;
            h = z;
            if (!(r < dist)) {
                nrm = &wheel->normal.x;
                pnt = &wheel->groundPoint.x;
                h = CollContactHeight(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            k--;
            tri++;
            if (k >= 0) {
                m = (s32)tri->model;
                r = ((SceneModel *)m)->radius;
                goto loopF;
            }
        }
        key = gCollFaceOut;
        k = key - 1;
        tri = gCollLastItem;
        if (gCollFaceOut > 0) {
            float dist;

            m = (s32)tri->model;
            r = ((SceneModel *)m)->radius;
        loopR:
            dx = tri->pos.x;
            dx = x - dx;
            dx *= dx;
            dz = tri->pos.z;
            dz = z - dz;
            dz *= dz;
            r *= r;
            dist = dz + dx;
            dz = x;
            h = z;
            if (!(r < dist)) {
                nrm = &wheel->normal.x;
                pnt = &wheel->groundPoint.x;
                h = CollContactHeight(dz, h, tri, nrm, pnt);
                if (h != 1.1754942e-38f) {
                    goto hitA;
                }
            }
            k--;
            tri--;
            if (k >= 0) {
                m = (s32)tri->model;
                r = ((SceneModel *)m)->radius;
                goto loopR;
            }
        }
        wheel->flags |= 1;
        wheel->missCount++;
        if (nB) {
            wheel->groundTri = 0;
            wheel->groundObj = 0;
        }
        h = FloatRecipSafe(wheel->normal.y);
        dx = wheel->groundPoint.x;
        dx -= x;
        dx *= wheel->normal.x;
        dz = wheel->groundPoint.z;
        dz -= z;
        dz *= wheel->normal.z;
        dz += dx;
        dz *= h;
        dz += wheel->groundPoint.y;
        wheel->groundHeight = dz;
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
        wheel->groundObj = (SceneObject *)tri;
        wheel->groundKey = key;
        wheel->groundHeight = h;
        wheel->missCount = 0;
        wheel->groundTri = 0;
        n = ((SceneObject *)tri)->kind;
        key = n & gLow16Mask;
        wheel->surface = key;
        n >>= 16;
        wheel->terrainFlags = n;
        wheel->surfaceFlags = ((SceneObject *)tri)->flags;
        goto found;
    hitA:
        p = (s32 *)gWheelTriSetPtr->item;
        key = gWheelTriSetLast;
        for (m = key; m >= 0; m--, p++) {
            if ((s32)tri == *p) {
                goto knownA;
            }
        }
        key = gWheelTriSetLast;
        key++;
        gWheelTriSetLast = key;
        *p = (s32)tri;
        m = (s32)gWheelTriWheelLists + key * 4;
        key = gCollHitFaceOffset;
        *(s32 *)((s32)p + 32) = nA;
        m = *(s32 *)m;
        n = 1;
        goto storeA;
    knownA:
        m = gWheelTriSetLast - m;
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
        wheel->groundTri = tri;
        wheel->groundKey = key;
        wheel->groundHeight = h;
        wheel->missCount = 0;
        wheel->groundObj = 0;
        n = tri->kind;
        wheel->surface = n & gLow16Mask;
        n >>= 16;
        wheel->terrainFlags = n;
        wheel->surfaceFlags = tri->flags;
    found:
        wheel->flags &= ~1;
    }
    gStepSection = saved;
}
