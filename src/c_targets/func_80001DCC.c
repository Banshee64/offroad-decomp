/* kmc-flags: -g */
#include "offroad_track.h"

extern s32 gAiSteerLookahead[];
extern s32 gAiLookLastPoint;
extern s32 gAiLookCount;
extern s32 gAiLookStart;
extern float gAiLookTurnSum;
extern float gAiLookHeading;
extern float gAiLookHeadingBase;
extern float gAiSteerAngleErr;
extern float gAiLaneWeightA;
extern float gAiLaneWeightB;
extern RacerVec3 *gAiEdgeA;
extern RacerVec3 *gAiEdgeB;
extern RacerVec3 gAiSteerTarget;
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 *gPathEdgeA;
extern TrackPath *gCurPath;
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);
extern s32 MathAngleFromFloat(float *);

/* AI steering: averages the offset to the racing line over a speed-dependent
   number of path points ahead (gPathEdgeA/gPathEdgeB blended by racer->laneTarget),
   then eases racer->steer toward the signed square of the heading error.
   The two named locals (right, start) are what reproduce retail's register
   choice in the loop setup. */
void AiSteer(Racer *racer)
{
    s32 i;
    s32 k;
    RacerVec3 *right;
    s32 start;
    RacerVec3 *sum;
    float scale;
    float sq;

    gAiLookCount = racer->speed * 0.0340904f;
    if (gAiLookCount > 7) {
        gAiLookCount = 7;
    }
    gAiLookTurnSum = 0.0f;
    start = gAiSteerLookahead[gAiLookCount];
    gAiLookStart = start;
    gAiLookCount++;
    gAiLaneWeightA = 1.0f - racer->laneTarget;
    gAiLaneWeightB = racer->laneTarget;
    right = gPathEdgeB;
    sum = &gAiSteerTarget;
    sum->x = 0.0f;
    sum->z = 0.0f;
    gAiEdgeB = right;
    gAiEdgeA = gPathEdgeA;
    for (i = 0; i < gAiLookCount; i++) {
        k = racer->pathPoint + i + gAiLookStart;
        gAiSteerTarget.x += (gAiLaneWeightA * gAiEdgeA[k].x + gAiLaneWeightB * gAiEdgeB[k].x) - racer->pos.x;
        gAiSteerTarget.z += (gAiLaneWeightA * gAiEdgeA[k].z + gAiLaneWeightB * gAiEdgeB[k].z) - racer->pos.z;
        gAiLookLastPoint = k;
        gAiLookHeading = gCurPath->heading[k];
        if (i == 0) {
            gAiLookHeadingBase = gAiLookHeading;
        } else {
            gAiLookTurnSum += gAiLookHeading - gAiLookHeadingBase;
        }
    }
    scale = FloatRecipSafe(gAiLookCount);
    gAiSteerTarget.x *= scale;
    gAiSteerTarget.z *= scale;
    racer->turnAhead = gAiLookTurnSum * scale;
    gAiEdgeA = &gPathEdgeA[racer->pathPoint] + 1;
    gAiEdgeB = &gPathEdgeB[racer->pathPoint] + 1;
    gAiSteerTarget.x = gAiSteerTarget.x * 0.55f + ((gAiLaneWeightA * gAiEdgeA->x + gAiLaneWeightB * gAiEdgeB->x) - racer->pos.x) * 0.45f;
    gAiSteerTarget.z = gAiSteerTarget.z * 0.55f + ((gAiLaneWeightA * gAiEdgeA->z + gAiLaneWeightB * gAiEdgeB->z) - racer->pos.z) * 0.45f;
    gAiSteerAngleErr = AngleAtan2Lerp(gAiSteerTarget.x, gAiSteerTarget.z) - MathAngleFromFloat(&racer->angle[1]);
    scale = gAiSteerAngleErr * 8.679926e-9f;
    sq = (scale < 0.0f) ? scale * -scale : scale * scale;
    racer->steer += (sq - racer->steer) * 0.33f;
    if (racer->steer > 1.0f) {
        racer->steer = 1.0f;
    } else if (racer->steer < -1.0f) {
        racer->steer = -1.0f;
    }
}
