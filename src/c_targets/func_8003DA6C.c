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
 * - `e` carries &D_80101B0C into both calls; being set twice keeps the
 *   la early in the cached block, as in retail.
 * - The radius load is written in both loop predecessors; jump2 merges the
 *   two tails, so the back edge jumps to the shared load (retail's
 *   `lw a0,4(s0); j` back edge) and r stays live through the loop body.
 * - Address-holding globals and fields are s32, as elsewhere for
 *   gTrackSections. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    s32 radius; /* address of the radius float */
    u8 unk8[0x14 - 0x8];
    float x;
    float y;
    float z;
    u8 unk20[0x24 - 0x20];
} Cell;

typedef struct {
    u8 unk0[0x28];
    s32 count0;
    s32 count1;
    s32 count2;
    u8 unk34[0x40 - 0x34];
    s32 total;
    Cell cells[1];
} Grid;

typedef struct {
    s32 unk0;
    s32 id;
    u8 unk8[0xC - 0x8];
    s32 grid; /* address of the Grid */
} Area;

extern Area *gStepSection;
extern Area *gTrackSections;
extern s32 gCollSectionOut; /* address of the area index */
extern s32 gCollNormalOut;
extern s32 D_80097150; /* address of the cell word */
extern s32 gCollFaceOut; /* address of the hit word */
extern s32 gCollFaceCache; /* address of the hit word */
extern s32 gCollFaceCacheCount;
extern s32 gCollHitCellIndex;
extern s32 gCollHitFaceOffset;
extern float gCollProbeX;
extern float gCollProbeZ;
extern s32 D_80101B0C;
extern float CollContactHeight(float, float, Cell *, s32, s32 *);
extern s32 TrackSectionStep(Area *, s32, s32);

/* Ground height at (x, z): try the cached cell first, then every cell of the
   area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss. */
float CollGroundHeight(float x, float z, s32 area, s32 key, s32 cell, s32 hit)
{
    Area *saved = gStepSection;
    float r;
    s32 *e;
    s32 i;
    float az;
    Cell *cur;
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
    D_80097150 = cell;
    cur = *(Cell **)cell;
    gCollFaceOut = hit;
    if ((s32)cur < 0) {
        x -= cur->x;
        x *= x;
        z -= cur->z;
        z *= z;
        q = cur->radius;
        r = *(float *)q;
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
            i = ((Area *)i)->grid;
            i = (s32)((Grid *)i)->cells;
            cell = (s32)cur - i;
            cell = (u32)cell / sizeof(Cell);
            cell = ((s32 *)i)[-1] - cell;
            cell--;
            gCollHitCellIndex = cell;
            e = &D_80101B0C;
            key = gCollNormalOut;
            r = CollContactHeight(ax, az, cur, key, e);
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
    p = (s32 *)gStepSection->grid;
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
    q = ((Cell *)p)->radius;
    ax = gCollProbeX;
    az = gCollProbeZ;
    r = *(float *)q;
next:
    dx = ax - ((Cell *)p)->x;
    dx *= dx;
    x = az - ((Cell *)p)->z;
    x *= x;
    r *= r;
    n--;
    dz = x + dx;
    z = az;
    x = ax;
    if (!(r < dz)) {
        e = &D_80101B0C;
        key = gCollNormalOut;
        r = CollContactHeight(x, z, (Cell *)p, key, e);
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
        q = ((Cell *)p)->radius;
        r = *(float *)q;
        goto next;
    }
    cell = -1;
    q = gCollFaceOut;
    *(s32 *)q = cell;
    gCollHitCellIndex = 0;
    gStepSection = saved;
    return 1.1754942e-38f;
found:
    q = D_80097150;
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
