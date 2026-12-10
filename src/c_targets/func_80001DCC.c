/* kmc-flags: -g */
#include "offroad_scene.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk0[0x44];
    s32 *dist;
} Course;

extern s32 gAiSteerLookahead[];
extern s32 gAiLookLastPoint;
extern s32 gAiLookCount;
extern s32 gAiLookStart;
extern float gAiLookDistSum;
extern float gAiLookDist;
extern float gAiLookDistBase;
extern float gAiSteerAngleErr;
extern float gAiLaneWeightA;
extern float gAiLaneWeightB;
extern Vec3f *gAiEdgeA;
extern Vec3f *gAiEdgeB;
extern Vec3f gAiSteerTarget;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern Course *gCurPath;
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);
extern s32 MathAngleFromFloat(float *);

/* AI steering: averages the offset to the racing line over a speed-dependent
   number of path points ahead (gPathEdgeA/gPathEdgeB blended by r->laneTarget),
   then eases r->steer toward the signed square of the heading error.
   The two named locals (right, start) are what reproduce retail's register
   choice in the loop setup. */
void AiSteer(Racer *r)
{
    s32 i;
    s32 k;
    Vec3f *right;
    s32 start;
    Vec3f *sum;
    float scale;
    float sq;

    gAiLookCount = r->speed * 0.0340904f;
    if (gAiLookCount > 7) {
        gAiLookCount = 7;
    }
    gAiLookDistSum = 0.0f;
    start = gAiSteerLookahead[gAiLookCount];
    gAiLookStart = start;
    gAiLookCount++;
    gAiLaneWeightA = 1.0f - r->laneTarget;
    gAiLaneWeightB = r->laneTarget;
    right = gPathEdgeB;
    sum = &gAiSteerTarget;
    sum->x = 0.0f;
    sum->z = 0.0f;
    gAiEdgeB = right;
    gAiEdgeA = gPathEdgeA;
    for (i = 0; i < gAiLookCount; i++) {
        k = r->pathPoint + i + gAiLookStart;
        gAiSteerTarget.x += (gAiLaneWeightA * gAiEdgeA[k].x + gAiLaneWeightB * gAiEdgeB[k].x) - r->pos.x;
        gAiSteerTarget.z += (gAiLaneWeightA * gAiEdgeA[k].z + gAiLaneWeightB * gAiEdgeB[k].z) - r->pos.z;
        gAiLookLastPoint = k;
        gAiLookDist = gCurPath->dist[k];
        if (i == 0) {
            gAiLookDistBase = gAiLookDist;
        } else {
            gAiLookDistSum += gAiLookDist - gAiLookDistBase;
        }
    }
    scale = FloatRecipSafe(gAiLookCount);
    gAiSteerTarget.x *= scale;
    gAiSteerTarget.z *= scale;
    r->turnAhead = gAiLookDistSum * scale;
    gAiEdgeA = &gPathEdgeA[r->pathPoint] + 1;
    gAiEdgeB = &gPathEdgeB[r->pathPoint] + 1;
    gAiSteerTarget.x = gAiSteerTarget.x * 0.55f + ((gAiLaneWeightA * gAiEdgeA->x + gAiLaneWeightB * gAiEdgeB->x) - r->pos.x) * 0.45f;
    gAiSteerTarget.z = gAiSteerTarget.z * 0.55f + ((gAiLaneWeightA * gAiEdgeA->z + gAiLaneWeightB * gAiEdgeB->z) - r->pos.z) * 0.45f;
    gAiSteerAngleErr = AngleAtan2Lerp(gAiSteerTarget.x, gAiSteerTarget.z) - MathAngleFromFloat(&r->angle[1]);
    scale = gAiSteerAngleErr * 8.679926e-9f;
    sq = (scale < 0.0f) ? scale * -scale : scale * scale;
    r->steer += (sq - r->steer) * 0.33f;
    if (r->steer > 1.0f) {
        r->steer = 1.0f;
    } else if (r->steer < -1.0f) {
        r->steer = -1.0f;
    }
}
