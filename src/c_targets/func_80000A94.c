/* kmc-flags: -g */
#include "offroad_track.h"

typedef RacerVec3 Vec3f;

extern s32 gPathPrevPoint;
extern s32 gPathCurPoint;
extern float gPathSegProgress;
extern Vec3f gPathScratchDir;
extern Vec3f gPathScratchOfs;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 gStartLineDist;
extern s32 gFinishLinePos;
extern TrackPath *gCurPath;
extern float VecDotXZ(Vec3f *, Vec3f *);
extern void RacerCheckOvertake(Racer *);
extern void PathStepPoint(Racer *);
extern s32 MathAngleFromFloat(float *);
extern s32 RacerCountLap(Racer *);
extern void RacerFinish(Racer *);
extern float AngleSinCosLerp(s32, float *);
extern s32 AngleAtan2Lerp(float, float);

/* Track the racer against path points gPathCurPoint (current) and gPathPrevPoint
   (previous), using the edge arrays gPathEdgeB/gPathEdgeA. Updates the
   facing and direction flags (0x100, 0x800), advances to the next point when
   the racer passes the current one (firing the lap checks), and sets
   progress = base + distance along the segment, capped at the segment length.
   gPathScratchDir/gPathScratchOfs are scratch vectors; only x and z are used. */
void PathUpdateProgress(Racer *racer)
{
    float len;
    s32 i;
    s32 j;
    s32 cur;
    s32 prev;

    i = racer->pathPoint;
    j = racer->prevPathPoint;
    gPathScratchDir.x = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPathScratchDir.z = gPathEdgeA[i].x - gPathEdgeB[i].x;
    gPathCurPoint = i;
    gPathPrevPoint = j;
    if (!(racer->flags & 0x30)) {
        gPathScratchOfs.x = AngleSinCosLerp(MathAngleFromFloat(&racer->angle[1]), &gPathScratchOfs.z);
        if (VecDotXZ(&gPathScratchDir, &gPathScratchOfs) > 0.0f) {
            racer->flags |= 0x100;
        } else {
            racer->flags &= ~0x100;
        }
    }
    if (VecDotXZ(&gPathScratchDir, &racer->vel) > 0.0f) {
        gPathScratchDir.x = gPathEdgeA[gPathPrevPoint].z - gPathEdgeB[gPathPrevPoint].z;
        gPathScratchDir.z = gPathEdgeB[gPathPrevPoint].x - gPathEdgeA[gPathPrevPoint].x;
        gPathScratchOfs.x = racer->pos.x - gPathEdgeB[gPathPrevPoint].x;
        gPathScratchOfs.z = racer->pos.z - gPathEdgeB[gPathPrevPoint].z;
        racer->flags |= 0x800;
    } else {
        gPathScratchOfs.x = racer->pos.x - gPathEdgeA[gPathCurPoint].x;
        gPathScratchOfs.z = racer->pos.z - gPathEdgeA[gPathCurPoint].z;
        racer->flags &= ~0x800;
    }
    if ((gPathSegProgress = VecDotXZ(&gPathScratchDir, &gPathScratchOfs)) < 0.0f) {
        PathStepPoint(racer);
        RacerCheckOvertake(racer);
        prev = racer->prevPathPoint;
        cur = racer->pathPoint;
        gPathCurPoint = cur;
        gPathPrevPoint = prev;
        racer->pathDist = gCurPath->dist[prev] + gCurPath->baseDist;
        if (racer->lap < 0) {
            if (racer->pathDist == gStartLineDist) {
                RacerCountLap(racer);
            }
        } else if (racer->pathDist == gFinishLinePos && RacerCountLap(racer) != 0) {
            RacerFinish(racer);
        }
    }
    gPathScratchOfs.x = gPathEdgeB[gPathPrevPoint].x + gPathEdgeA[gPathPrevPoint].x;
    gPathScratchOfs.z = gPathEdgeB[gPathPrevPoint].z + gPathEdgeA[gPathPrevPoint].z;
    gPathScratchDir.x = ((gPathEdgeB[gPathCurPoint].x + gPathEdgeA[gPathCurPoint].x) - gPathScratchOfs.x) * 0.5f;
    gPathScratchDir.z = ((gPathEdgeB[gPathCurPoint].z + gPathEdgeA[gPathCurPoint].z) - gPathScratchOfs.z) * 0.5f;
    gPathScratchOfs.x = racer->pos.x - gPathScratchOfs.x * 0.5f;
    gPathScratchOfs.z = racer->pos.z - gPathScratchOfs.z * 0.5f;
    gPathScratchDir.x = AngleSinCosLerp(AngleAtan2Lerp(gPathScratchDir.x, gPathScratchDir.z), &gPathScratchDir.z);
    gPathSegProgress = gPathScratchDir.x * gPathScratchOfs.x + gPathScratchDir.z * gPathScratchOfs.z;
    len = gCurPath->dist[gPathCurPoint] - gCurPath->dist[gPathPrevPoint];
    if (len < gPathSegProgress) {
        gPathSegProgress = len;
    }
    racer->progress = racer->pathDist + gPathSegProgress;
}
