/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 unk4[0x3C - 0x4];
    s32 prev;
    s32 index;
    u8 unk44[0x50 - 0x44];
    s32 base;
    s32 progress;
    u8 unk58[0x68 - 0x58];
    s32 unk68;
    u8 unk6C[0x70 - 0x6C];
    float x;
    float unk74;
    float z;
    Vec3f vel;
    u8 unk88[0x98 - 0x88];
    float heading;
} Racer;

typedef struct {
    u8 unk0[0x3C];
    s32 *table;
    s32 base;
} Course;

extern s32 gPathPrevPoint;
extern s32 gPathCurPoint;
extern float gPathSegProgress;
extern Vec3f gPathScratchDir;
extern Vec3f gPathScratchOfs;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 gStartLineDist;
extern s32 gFinishLinePos;
extern Course *gCurPath;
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
   progress = base + distance along the segment, capped at its table length.
   gPathScratchDir/gPathScratchOfs are scratch vectors; only x and z are used. */
void PathUpdateProgress(Racer *r)
{
    float len;
    s32 i;
    s32 j;
    s32 cur;
    s32 prev;

    i = r->index;
    j = r->prev;
    gPathScratchDir.x = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPathScratchDir.z = gPathEdgeA[i].x - gPathEdgeB[i].x;
    gPathCurPoint = i;
    gPathPrevPoint = j;
    if (!(r->flags & 0x30)) {
        gPathScratchOfs.x = AngleSinCosLerp(MathAngleFromFloat(&r->heading), &gPathScratchOfs.z);
        if (VecDotXZ(&gPathScratchDir, &gPathScratchOfs) > 0.0f) {
            r->flags |= 0x100;
        } else {
            r->flags &= ~0x100;
        }
    }
    if (VecDotXZ(&gPathScratchDir, &r->vel) > 0.0f) {
        gPathScratchDir.x = gPathEdgeA[gPathPrevPoint].z - gPathEdgeB[gPathPrevPoint].z;
        gPathScratchDir.z = gPathEdgeB[gPathPrevPoint].x - gPathEdgeA[gPathPrevPoint].x;
        gPathScratchOfs.x = r->x - gPathEdgeB[gPathPrevPoint].x;
        gPathScratchOfs.z = r->z - gPathEdgeB[gPathPrevPoint].z;
        r->flags |= 0x800;
    } else {
        gPathScratchOfs.x = r->x - gPathEdgeA[gPathCurPoint].x;
        gPathScratchOfs.z = r->z - gPathEdgeA[gPathCurPoint].z;
        r->flags &= ~0x800;
    }
    if ((gPathSegProgress = VecDotXZ(&gPathScratchDir, &gPathScratchOfs)) < 0.0f) {
        PathStepPoint(r);
        RacerCheckOvertake(r);
        prev = r->prev;
        cur = r->index;
        gPathCurPoint = cur;
        gPathPrevPoint = prev;
        r->base = gCurPath->table[prev] + gCurPath->base;
        if (r->unk68 < 0) {
            if (r->base == gStartLineDist) {
                RacerCountLap(r);
            }
        } else if (r->base == gFinishLinePos && RacerCountLap(r) != 0) {
            RacerFinish(r);
        }
    }
    gPathScratchOfs.x = gPathEdgeB[gPathPrevPoint].x + gPathEdgeA[gPathPrevPoint].x;
    gPathScratchOfs.z = gPathEdgeB[gPathPrevPoint].z + gPathEdgeA[gPathPrevPoint].z;
    gPathScratchDir.x = ((gPathEdgeB[gPathCurPoint].x + gPathEdgeA[gPathCurPoint].x) - gPathScratchOfs.x) * 0.5f;
    gPathScratchDir.z = ((gPathEdgeB[gPathCurPoint].z + gPathEdgeA[gPathCurPoint].z) - gPathScratchOfs.z) * 0.5f;
    gPathScratchOfs.x = r->x - gPathScratchOfs.x * 0.5f;
    gPathScratchOfs.z = r->z - gPathScratchOfs.z * 0.5f;
    gPathScratchDir.x = AngleSinCosLerp(AngleAtan2Lerp(gPathScratchDir.x, gPathScratchDir.z), &gPathScratchDir.z);
    gPathSegProgress = gPathScratchDir.x * gPathScratchOfs.x + gPathScratchDir.z * gPathScratchOfs.z;
    len = gCurPath->table[gPathCurPoint] - gCurPath->table[gPathPrevPoint];
    if (len < gPathSegProgress) {
        gPathSegProgress = len;
    }
    r->progress = r->base + gPathSegProgress;
}
