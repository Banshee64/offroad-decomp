/* kmc-flags: -g */
/* Ground height at (ax, az) through the cell grid: try the cached triangle
 * first, then the cell's own triangles (loop1) and the shared ones (loop2).
 * Returns 1.1754942e-38f (FLT_MIN) on a miss.
 *
 * Matching notes (pass 44, evidence from retail's registers):
 * - The triangle-cache parameter `t` is reused as the scratch integer (hit
 *   word, cell offset/quotient/index, gCollHitFaceOffset copies, -1), all in v1.
 * - `e` carries &D_80101B0C into all three calls (set more than once, so the
 *   la is scheduled early in the cached block as in retail).
 * - loop2's skip count: `count` keeps the count for the test while skip is
 *   turned into a byte offset in place (retail's s2 = (skip - 1) * 36).
 * - loop2 sums into its own `dist` (block-local, f0) while loop1 uses dz. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    s32 radius; /* address of the radius float */
    u8 unk8[0x14 - 0x8];
    float x;
    float y;
    float z;
    u8 unk20[0x24 - 0x20];
} Tri;

typedef struct {
    s32 unk0;
    s32 cell;
    s32 unk8;
    s32 *block;
} Grid;

typedef struct {
    u8 unk0[0xC];
    s32 block;
} Cell;

extern float CollContactHeight(float, float, Tri *, s32, s32 *);
extern void TrackSectionStep(Cell *, s32, s32);
extern s32 gCollFaceCache; /* address of the hit word */
extern s32 gCollHitCellIndex;
extern s32 gCollNormalOut;
extern Tri **D_80097150;
extern float gCollProbeZ;
extern s32 D_80101B0C;
extern float gCollProbeX;
extern u32 gTrackSections; /* address of the cell table */
extern s32 gCollFaceOut; /* address of the hit word */
extern s32 gCollSectionOut; /* address of the cell index */
extern s32 gCollHitFaceOffset;
extern u32 gStepSection; /* address of the current grid */
extern s32 gCollFaceCacheCount;

#define T ((Tri *)p)

float CollGroundHeightSkip(float ax, float az, s32 cell, s32 d, s32 t, s32 out)
{
    s32 saved;
    Tri *c;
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
    s32 *e;

    x = ax;
    z = az;
    saved = gStepSection;
    gCollSectionOut = cell;
    gCollNormalOut = d;
    D_80097150 = (Tri **)t;
    c = *(Tri **)t;
    gCollFaceOut = out;
    if ((s32)c < 0) {
        ax -= c->x;
        ax *= ax;
        az -= c->z;
        az *= az;
        h = c->radius;
        r = *(float *)h;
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
            n = ((Cell *)n)->block;
            n += 0x44;
            t = (s32)c - n;
            if (t >= 0) {
                t = (u32)t / sizeof(Tri);
                t = ((s32 *)n)[-1] - t;
                t--;
                gCollHitCellIndex = t;
                e = &D_80101B0C;
                res = CollContactHeight(x, z, c, d, e);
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
    TrackSectionStep((Cell *)(n + gTrackSections), x, z);
    n = gStepSection;
    p = ((Grid *)n)->block;
    t = ((Grid *)n)->cell;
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
        dx = x - T->x;
        ax = z - T->z;
        dx *= dx;
        ax *= ax;
        r = *(float *)T->radius;
        r *= r;
        dz = ax + dx;
        az = z;
        ax = x;
        if (!(r < dz)) {
            e = &D_80101B0C;
            res = CollContactHeight(ax, az, T, gCollNormalOut, e);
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
    skip *= sizeof(Tri);
    p = (s32 *)((u8 *)p + skip);
    if (count < off) {
        r = *(float *)T->radius;
        n = total - 1;
loop2:
        total--;
        if (!(T->flags & 0x04000000)) {
            dx = x - T->x;
            ax = z - T->z;
            dx *= dx;
            ax *= ax;
            r *= r;
            dist = ax + dx;
            az = z;
            ax = x;
            if (!(r < dist)) {
                e = &D_80101B0C;
                res = CollContactHeight(ax, az, T, gCollNormalOut, e);
                t = gCollHitFaceOffset;
                *(s32 *)gCollFaceOut = t;
                if (res != 1.1754942e-38f) {
                    goto found;
                }
            }
        }
        p += 9;
        r = *(float *)T->radius;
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
    *D_80097150 = T;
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
