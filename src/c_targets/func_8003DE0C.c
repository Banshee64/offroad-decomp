/* kmc-flags: -g */
/* Ground height at (ax, az) through the cell grid: try the cached triangle
 * first, then the cell's own triangles (loop1) and the shared ones (loop2).
 * Returns 1.1754942e-38f (FLT_MIN) on a miss.
 *
 * Matching notes (pass 44, evidence from retail's registers):
 * - The triangle-cache parameter `t` is reused as the scratch integer (hit
 *   word, cell offset/quotient/index, gCollHitFaceOffset copies, -1), all in v1.
 * - `pointOut` carries &gCollPointScratch into all three calls (set more than once, so the
 *   la is scheduled early in the cached block as in retail).
 * - loop2's skip count: `count` keeps the count for the test while skip is
 *   turned into a byte offset in place (retail's s2 = (skip - 1) * 36).
 * - loop2 sums into its own `dist` (block-local, f0) while loop1 uses dz.
 * - loop1/loop2 are goto loops: a do-while loop1 is a loop.c loop and
 *   nearly every word changes. */
#include "offroad_collision.h"

extern float CollContactHeight(float, float, TrackItem *, s32, s32 *);
extern void TrackSectionStep(TrackSection *, s32, s32);
extern s32 gCollFaceCache; /* address of the hit word */
extern s32 gCollHitCellIndex;
extern s32 gCollNormalOut;
extern TrackItem **gCollLastItem;
extern float gCollProbeZ;
extern s32 gCollPointScratch;
extern float gCollProbeX;
extern u32 gTrackSections; /* address of the cell table */
extern s32 gCollFaceOut; /* address of the hit word */
extern s32 gCollSectionOut; /* address of the cell index */
extern s32 gCollHitFaceOffset;
extern u32 gStepSection; /* address of the current grid */
extern s32 gCollFaceCacheCount;

#define T ((TrackItem *)p)

float CollGroundHeightSkip(float ax, float az, s32 cell, s32 normalOut, s32 t, s32 out)
{
    s32 saved;
    TrackItem *cachedItem;
    s32 *p;
    s32 n;
    s32 skip;
    s32 total;
    s32 off;
    float x;
    float z;
    float dx;
    float dz;
    float r;
    float res;
    float dist;
    s32 h;
    s32 count;
    s32 *pointOut;

    x = ax;
    z = az;
    saved = gStepSection;
    gCollSectionOut = cell;
    gCollNormalOut = normalOut;
    gCollLastItem = (TrackItem **)t;
    cachedItem = *(TrackItem **)t;
    gCollFaceOut = out;
    if ((s32)cachedItem < 0) {
        ax -= cachedItem->pos.x;
        ax *= ax;
        az -= cachedItem->pos.z;
        az *= az;
        h = (s32)cachedItem->model;
        r = ((SceneModel *)h)->radius;
        r *= r;
        h = out;
        gCollFaceCache = h;
        t = *(s32 *)h;
        ax += az;
        if (!(r < ax)) {
            if (t >= 0) {
                gCollFaceCacheCount = 1;
            } else {
                gCollFaceCacheCount = 0;
            }
            n = gCollSectionOut;
            n = *(s32 *)n;
            n <<= 4;
            n += gTrackSections;
            n = (s32)((TrackSection *)n)->data;
            n += 0x44;
            t = (s32)cachedItem - n;
            if (t >= 0) {
                t = (u32)t / sizeof(TrackItem);
                t = ((s32 *)n)[-1] - t;
                t--;
                gCollHitCellIndex = t;
                pointOut = &gCollPointScratch;
                res = CollContactHeight(x, z, cachedItem, normalOut, pointOut);
                t = gCollHitFaceOffset;
                *(s32 *)gCollFaceOut = t;
                if (res != 1.1754942e-38f) {
                    goto hit;
                }
            }
        }
    }
    gCollFaceCacheCount = 0;
    gCollProbeX = x;
    gCollProbeZ = z;
    n = gCollSectionOut;
    n = *(s32 *)n;
    n <<= 4;
    TrackSectionStep((TrackSection *)(n + gTrackSections), x, z);
    n = gStepSection;
    p = (s32 *)((TrackSection *)n)->data;
    t = ((TrackSection *)n)->id;
    n = gCollSectionOut;
    *(s32 *)n = t;
    p += 10;
    n = *p++;
    n += *p++;
    n += *p++;
    skip = *p++;
    skip += *p++;
    skip += *p++;
    total = *p++;
    x = gCollProbeX;
    z = gCollProbeZ;
    n--;
loop1:
    total--;
    if (!(T->flags & 0x04000000)) {
        dx = x - T->pos.x;
        ax = z - T->pos.z;
        dx *= dx;
        ax *= ax;
        r = T->model->radius;
        r *= r;
        dz = ax + dx;
        az = z;
        ax = x;
        if (!(r < dz)) {
            pointOut = &gCollPointScratch;
            res = CollContactHeight(ax, az, T, gCollNormalOut, pointOut);
            t = gCollHitFaceOffset;
            *(s32 *)gCollFaceOut = t;
            if (res != 1.1754942e-38f) {
                goto found;
            }
        }
    }
    n--;
    p += 9;
    if (n >= 0) {
        goto loop1;
    }
    off = total;
    total -= skip;
    count = skip;
    skip--;
    skip *= sizeof(TrackItem);
    p = (s32 *)((u8 *)p + skip);
    if (count < off) {
        r = T->model->radius;
        n = total - 1;
loop2:
        total--;
        if (!(T->flags & 0x04000000)) {
            dx = x - T->pos.x;
            ax = z - T->pos.z;
            dx *= dx;
            ax *= ax;
            r *= r;
            dist = ax + dx;
            az = z;
            ax = x;
            if (!(r < dist)) {
                pointOut = &gCollPointScratch;
                res = CollContactHeight(ax, az, T, gCollNormalOut, pointOut);
                t = gCollHitFaceOffset;
                *(s32 *)gCollFaceOut = t;
                if (res != 1.1754942e-38f) {
                    goto found;
                }
            }
        }
        p += 9;
        r = T->model->radius;
        n--;
        if (n >= 0) {
            goto loop2;
        }
    }
    t = -1;
    h = gCollFaceOut;
    *(s32 *)h = t;
    gCollHitCellIndex = 0;
    gStepSection = saved;
    return 1.1754942e-38f;
found:
    *gCollLastItem = T;
    n = gCollSectionOut;
    total <<= 8;
    goto done;
hit:
    total = gCollHitCellIndex;
    n = gCollSectionOut;
    total <<= 8;
done:
    total |= *(s32 *)n;
    gStepSection = saved;
    gCollHitCellIndex = total;
    return res;
}
