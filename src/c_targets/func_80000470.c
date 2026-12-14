/* kmc-flags: -g */
#include "offroad_track.h"
#include "offroad_racer.h"
extern TrackPath *gCurPath;
extern s32 gPathDirection;
extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;

/* Make the racer's path current and select its left/right edges (swapped unless gPathDirection is 1). */
void PathSelectCurrent(Racer *racer)
{
    TrackPath *path = racer->path;

    gCurPath = path;
    if (gPathDirection == 1) {
        gPathEdgeA = path->left;
        gPathEdgeB = path->right;
    } else {
        gPathEdgeA = path->right;
        gPathEdgeB = path->left;
    }
}
