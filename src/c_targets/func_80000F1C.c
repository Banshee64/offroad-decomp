/* kmc-flags: -g */
#include "offroad_track.h"

extern s32 gPathBranchCounter;
extern s32 gNumPaths;
extern TrackPath *gCurPath;
extern TrackPath **gPaths;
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
    TrackPath *path;
    s32 unused[2]; /* retail frame is 8 bytes larger */

    best = 1e11f;
    n = gNumPaths;
    i = 0;
    r->path = 0;
    if (n > 0) {
        do {
            path = gPaths[i];
            for (j = 1; j < path->count - 2; j++) {
                dx = r->pos.x - (path->left[j].x + path->right[j].x) * 0.5f;
                dz = r->pos.z - (path->left[j].z + path->right[j].z) * 0.5f;
                d = dx * dx + dz * dz;
                if (d < best) {
                    best = d;
                    r->pathPoint = j;
                    r->path = path;
                }
            }
            i++;
        } while (i < n);
    }
    if (gPathDirection == 1) {
        TrackPath *p = r->path;

        r->prevPathPoint = r->pathPoint - 1;
        if (r->pathPoint >= p->count - 10) {
            r->pathBranch = gPathBranchCounter++ % p->nextCount;
        }
    } else {
        r->prevPathPoint = r->pathPoint + 1;
        if (r->pathPoint < 11) {
            r->pathBranch = gPathBranchCounter++ % r->path->prevCount;
        }
    }
    i = -1;
    while (i != r->pathPoint) {
        i = r->pathPoint;
        PathSelectCurrent(r);
        r->pathDist = gCurPath->dist[r->prevPathPoint] + gCurPath->baseDist;
        PathUpdateProgress(r);
    }
    dx = ((r->path->left[r->pathPoint].x + r->path->right[r->pathPoint].x) - (r->path->left[r->prevPathPoint].x + r->path->right[r->pathPoint].x)) * 0.5f;
    dz = ((r->path->left[r->pathPoint].z + r->path->right[r->pathPoint].z) - (r->path->left[r->prevPathPoint].z + r->path->right[r->pathPoint].z)) * 0.5f;
    r->angle[1] = AngleAtan2Lerp(dx, dz);
}
