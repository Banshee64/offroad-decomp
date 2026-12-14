/* kmc-flags: -g */
/* Ground height at (x, z): try the cached cell first, then every cell of
 * the area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss.
 *
 * Matching notes (pass 44, evidence from retail's registers):
 * - The cell-cache parameter is reused as the function's scratch integer
 *   (hit word, cell offset/quotient/index, gCollHitFaceOffset copies, -1): retail
 *   loads it into v1 at entry and keeps all of those values in v1.
 * - `key` is reused for the reloaded gCollNormalOut argument (retail loads it
 *   straight into a3, early, which needs a multiply-set variable).
 * - `pointOut` carries &gCollPointScratch into both calls; being set twice keeps the
 *   la early in the cached block, as in retail.
 * - The radius load is written in both loop predecessors; jump2 merges the
 *   two tails, so the back edge jumps to the shared load (retail's
 *   `lw a0,4(s0); j` back edge) and r stays live through the loop body.
 * - Address-holding globals and fields are s32, as elsewhere for
 *   gTrackSections.
 * - `next` is a goto loop for the same reason as loop1 in 8003DE0C
 *   (a for (;;) form is a loop.c loop; nearly every word changes). */
#include "offroad_collision.h"

extern TrackSection *gStepSection;
extern TrackSection *gTrackSections;
extern s32 gCollSectionOut; /* address of the area index */
extern s32 gCollNormalOut;
extern s32 gCollLastItem; /* address of the cell word */
extern s32 gCollFaceOut; /* address of the hit word */
extern s32 gCollFaceCache; /* address of the hit word */
extern s32 gCollFaceCacheCount;
extern s32 gCollHitCellIndex;
extern s32 gCollHitFaceOffset;
extern float gCollProbeX;
extern float gCollProbeZ;
extern s32 gCollPointScratch;
extern float CollContactHeight(float, float, TrackItem *, s32, s32 *);
extern s32 TrackSectionStep(TrackSection *, s32, s32);

/* Ground height at (x, z): try the cached cell first, then every cell of the
   area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss. */
float CollGroundHeight(float x, float z, s32 area, s32 key, s32 cell, s32 hit)
{
    TrackSection *saved = gStepSection;
    float r;
    s32 *pointOut;
    s32 i;
    float az;
    TrackItem *cur;
    s32 n;
    s32 *p;
    s32 q;
    float dz;
    float dx;
    float ax;

    ax = x;
    az = z;
    gCollSectionOut = area;
    gCollNormalOut = key;
    gCollLastItem = cell;
    cur = *(TrackItem **)cell;
    gCollFaceOut = hit;
    if ((s32)cur < 0) {
        x -= cur->pos.x;
        x *= x;
        z -= cur->pos.z;
        z *= z;
        q = (s32)cur->model;
        r = ((SceneModel *)q)->radius;
        r *= r;
        gCollFaceCache = hit;
        cell = *(s32 *)gCollFaceCache;
        x += z;
        if (!(r < x)) {
            if (cell >= 0) {
                gCollFaceCacheCount = 1;
            } else {
                gCollFaceCacheCount = 0;
            }
            i = gCollSectionOut;
            i = *(s32 *)i;
            i = (s32)&gTrackSections[i];
            i = (s32)((TrackSection *)i)->data;
            i = (s32)((TrackSectionData *)i)->items;
            cell = (s32)cur - i;
            cell = (u32)cell / sizeof(TrackItem);
            cell = ((s32 *)i)[-1] - cell;
            cell--;
            gCollHitCellIndex = cell;
            pointOut = &gCollPointScratch;
            key = gCollNormalOut;
            r = CollContactHeight(ax, az, cur, key, pointOut);
            cell = gCollHitFaceOffset;
            *(s32 *)gCollFaceOut = cell;
            if (r != 1.1754942e-38f) {
                goto cached;
            }
        }
    }
    gCollFaceCacheCount = 0;
    gCollProbeX = ax;
    gCollProbeZ = az;
    TrackSectionStep(&gTrackSections[*(s32 *)gCollSectionOut], ax, az);
    p = (s32 *)gStepSection->data;
    p += 10;
    cell = gStepSection->id;
    *(s32 *)gCollSectionOut = cell;
    i = *p;
    p++;
    i += *p;
    p++;
    i += *p;
    p += 4;
    n = *p;
    p++;
    i--;
    q = (s32)((TrackItem *)p)->model;
    ax = gCollProbeX;
    az = gCollProbeZ;
    r = ((SceneModel *)q)->radius;
next:
    dx = ax - ((TrackItem *)p)->pos.x;
    dx *= dx;
    x = az - ((TrackItem *)p)->pos.z;
    x *= x;
    r *= r;
    n--;
    dz = x + dx;
    z = az;
    x = ax;
    if (!(r < dz)) {
        pointOut = &gCollPointScratch;
        key = gCollNormalOut;
        r = CollContactHeight(x, z, (TrackItem *)p, key, pointOut);
        cell = gCollHitFaceOffset;
        q = gCollFaceOut;
        *(s32 *)q = cell;
        if (r != 1.1754942e-38f) {
            goto found;
        }
    }
    i--;
    p += 9;
    if (i >= 0) {
        q = (s32)((TrackItem *)p)->model;
        r = ((SceneModel *)q)->radius;
        goto next;
    }
    cell = -1;
    q = gCollFaceOut;
    *(s32 *)q = cell;
    gCollHitCellIndex = 0;
    gStepSection = saved;
    return 1.1754942e-38f;
found:
    q = gCollLastItem;
    *(s32 *)q = (s32)p;
    i = gCollSectionOut;
    n <<= 8;
    goto done;
cached:
    n = gCollHitCellIndex;
    i = gCollSectionOut;
    n <<= 8;
done:
    n |= *(s32 *)i;
    gStepSection = saved;
    gCollHitCellIndex = n;
    return r;
}
