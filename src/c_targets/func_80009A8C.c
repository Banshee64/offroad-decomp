/* kmc-flags: -g */
#include "offroad_track.h"

extern RacerVec3 gCollProposedPos;
extern float gCollRadius;
extern float gCollTmp0;
extern float sqrtf(float);
extern float FloatRecipSafe(float);

/* Pick the outer edge on the racer's side (outerLeft when roadPos < 0.5),
   store the unit direction of segment from->to in `dir`, its normal in
   `normal` (sign depending on the side) and the offset from node `from`
   to gCollProposedPos (x, z) in `offset`. Returns 0 when that point lies
   more than gCollRadius along the normal (distance kept in gCollTmp0),
   else 2. */
s32 TrackEdgeTest(Racer *racer, TrackXZ **pathOut, TrackXZ *offset, TrackXZ *dir, TrackXZ *normal)
{
    TrackXZ *path;
    float inv;

    if (racer->roadPos < 0.5f) {
        path = racer->path->outerLeft;
    } else {
        path = racer->path->outerRight;
    }
    *pathOut = path;
    dir->x = path[racer->pathPoint].x - path[racer->prevPathPoint].x;
    dir->z = path[racer->pathPoint].z - path[racer->prevPathPoint].z;
    inv = FloatRecipSafe(sqrtf(dir->x * dir->x + dir->z * dir->z));
    dir->x *= inv;
    dir->z *= inv;
    if (path == racer->path->outerLeft) {
        normal->x = dir->z;
        normal->z = -dir->x;
    } else {
        normal->x = -dir->z;
        normal->z = dir->x;
    }
    offset->x = gCollProposedPos.x - path[racer->prevPathPoint].x;
    offset->z = gCollProposedPos.z - path[racer->prevPathPoint].z;
    gCollTmp0 = normal->x * offset->x + normal->z * offset->z;
    if (gCollRadius < gCollTmp0) {
        return 0;
    }
    return 2;
}
