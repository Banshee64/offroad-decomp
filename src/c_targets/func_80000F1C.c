/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 unk0;
    s32 count;
    Vec3f *left;
    Vec3f *right;
    s32 unk10;
    u8 unk14[0x20 - 0x14];
    s32 unk20;
} Path;

typedef struct {
    u8 unk0[0x38];
    Path *path;
    s32 prev;
    s32 index;
    s32 unk44;
    u8 unk48[0x50 - 0x48];
    s32 unk50;
    u8 unk54[0x70 - 0x54];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x98 - 0x7C];
    float heading;
} Racer;

typedef struct {
    u8 unk0[0x3C];
    s32 *table;
    s32 base;
} Course;

extern s32 gPathBranchCounter;
extern s32 gNumPaths;
extern Course *gCurPath;
extern Path **gPaths;
extern s32 gPathDirection;
extern void PathSelectCurrent(Racer *);
extern void PathUpdateProgress(Racer *);
extern s32 AngleAtan2Lerp(float, float);

/* Find the path point nearest the racer (midpoint of the left/right edge
   points), set the neighbour index for the travel direction, step the racer
   along the path until the index settles, then set its heading from the
   path. The heading's second term pairs left[prev] with right[index], as in
   retail. */
void PathSnapNearest(Racer *r)
{
    float best;
    float dx;
    float dz;
    float d;
    s32 i;
    s32 j;
    s32 n;
    Path *path;
    s32 unused[2]; /* retail frame is 8 bytes larger */

    best = 1e11f;
    n = gNumPaths;
    i = 0;
    r->path = 0;
    if (n > 0) {
        do {
            path = gPaths[i];
            for (j = 1; j < path->count - 2; j++) {
                dx = r->x - (path->left[j].x + path->right[j].x) * 0.5f;
                dz = r->z - (path->left[j].z + path->right[j].z) * 0.5f;
                d = dx * dx + dz * dz;
                if (d < best) {
                    best = d;
                    r->index = j;
                    r->path = path;
                }
            }
            i++;
        } while (i < n);
    }
    if (gPathDirection == 1) {
        Path *p = r->path;

        r->prev = r->index - 1;
        if (r->index >= p->count - 10) {
            r->unk44 = gPathBranchCounter++ % p->unk20;
        }
    } else {
        r->prev = r->index + 1;
        if (r->index < 11) {
            r->unk44 = gPathBranchCounter++ % r->path->unk10;
        }
    }
    i = -1;
    while (i != r->index) {
        i = r->index;
        PathSelectCurrent(r);
        r->unk50 = gCurPath->table[r->prev] + gCurPath->base;
        PathUpdateProgress(r);
    }
    dx = ((r->path->left[r->index].x + r->path->right[r->index].x) - (r->path->left[r->prev].x + r->path->right[r->index].x)) * 0.5f;
    dz = ((r->path->left[r->index].z + r->path->right[r->index].z) - (r->path->left[r->prev].z + r->path->right[r->index].z)) * 0.5f;
    r->heading = AngleAtan2Lerp(dx, dz);
}
