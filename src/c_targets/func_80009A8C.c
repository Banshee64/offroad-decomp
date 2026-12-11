/* kmc-flags: -g */
#include "offroad_track.h"

extern float gCollProposedPos;
extern float D_80096318;
extern float gCollRadius;
extern float gCollTmp0;
extern float sqrtf(float);
extern float FloatRecipSafe(float);

/* Pick the outer edge on the racer's side (outerLeft when roadPos < 0.5),
   store the unit direction of segment from->to in `dir`, its normal in
   `normal` (sign depending on the side) and the offset from node `from`
   to (gCollProposedPos, D_80096318) in `offset`. Returns 0 when that point lies
   more than gCollRadius along the normal (distance kept in gCollTmp0),
   else 2. */
s32 TrackEdgeTest(Racer *o, TrackXZ **pathOut, TrackXZ *offset, TrackXZ *dir, TrackXZ *normal)
{
    TrackXZ *path;
    float inv;

    if (o->roadPos < 0.5f) {
        path = o->path->outerLeft;
    } else {
        path = o->path->outerRight;
    }
    *pathOut = path;
    dir->x = path[o->pathPoint].x - path[o->prevPathPoint].x;
    dir->z = path[o->pathPoint].z - path[o->prevPathPoint].z;
    inv = FloatRecipSafe(sqrtf(dir->x * dir->x + dir->z * dir->z));
    dir->x *= inv;
    dir->z *= inv;
    if (path == o->path->outerLeft) {
        normal->x = dir->z;
        normal->z = -dir->x;
    } else {
        normal->x = -dir->z;
        normal->z = dir->x;
    }
    offset->x = gCollProposedPos - path[o->prevPathPoint].x;
    offset->z = D_80096318 - path[o->prevPathPoint].z;
    gCollTmp0 = normal->x * offset->x + normal->z * offset->z;
    if (gCollRadius < gCollTmp0) {
        return 0;
    }
    return 2;
}
