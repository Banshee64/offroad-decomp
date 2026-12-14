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
void PathSnapNearest(Racer *racer)
{
    float best;
    float dx;
    float dz;
    float distSq;
    s32 i;
    s32 j;
    s32 n;
    TrackPath *path;
    s32 unused[2]; /* retail frame is 8 bytes larger */

    best = 1e11f;
    n = gNumPaths;
    i = 0;
    racer->path = 0;
    if (n > 0) {
        do {
            path = gPaths[i];
            for (j = 1; j < path->count - 2; j++) {
                dx = racer->pos.x - (path->left[j].x + path->right[j].x) * 0.5f;
                dz = racer->pos.z - (path->left[j].z + path->right[j].z) * 0.5f;
                distSq = dx * dx + dz * dz;
                if (distSq < best) {
                    best = distSq;
                    racer->pathPoint = j;
                    racer->path = path;
                }
            }
            i++;
        } while (i < n);
    }
    if (gPathDirection == 1) {
        TrackPath *racerPath = racer->path;

        racer->prevPathPoint = racer->pathPoint - 1;
        if (racer->pathPoint >= racerPath->count - 10) {
            racer->pathBranch = gPathBranchCounter++ % racerPath->nextCount;
        }
    } else {
        racer->prevPathPoint = racer->pathPoint + 1;
        if (racer->pathPoint < 11) {
            racer->pathBranch = gPathBranchCounter++ % racer->path->prevCount;
        }
    }
    i = -1;
    while (i != racer->pathPoint) {
        i = racer->pathPoint;
        PathSelectCurrent(racer);
        racer->pathDist = gCurPath->dist[racer->prevPathPoint] + gCurPath->baseDist;
        PathUpdateProgress(racer);
    }
    dx = ((racer->path->left[racer->pathPoint].x + racer->path->right[racer->pathPoint].x) - (racer->path->left[racer->prevPathPoint].x + racer->path->right[racer->pathPoint].x)) * 0.5f;
    dz = ((racer->path->left[racer->pathPoint].z + racer->path->right[racer->pathPoint].z) - (racer->path->left[racer->prevPathPoint].z + racer->path->right[racer->pathPoint].z)) * 0.5f;
    racer->angle[1] = AngleAtan2Lerp(dx, dz);
}
