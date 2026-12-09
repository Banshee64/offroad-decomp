/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk0[0x20];
    float steer;
    u8 unk24[0x40 - 0x24];
    s32 index;
    u8 unk44[0x58 - 0x44];
    float lane;
    u8 unk5C[0x60 - 0x5C];
    s32 unk60;
    u8 unk64[0x70 - 0x64];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x98 - 0x7C];
    float heading;
    u8 unk9C[0xF0 - 0x9C];
    float speed;
} Racer;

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
   number of path points ahead (gPathEdgeA/gPathEdgeB blended by r->lane),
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
    gAiLaneWeightA = 1.0f - r->lane;
    gAiLaneWeightB = r->lane;
    right = gPathEdgeB;
    sum = &gAiSteerTarget;
    sum->x = 0.0f;
    sum->z = 0.0f;
    gAiEdgeB = right;
    gAiEdgeA = gPathEdgeA;
    for (i = 0; i < gAiLookCount; i++) {
        k = r->index + i + gAiLookStart;
        gAiSteerTarget.x += (gAiLaneWeightA * gAiEdgeA[k].x + gAiLaneWeightB * gAiEdgeB[k].x) - r->x;
        gAiSteerTarget.z += (gAiLaneWeightA * gAiEdgeA[k].z + gAiLaneWeightB * gAiEdgeB[k].z) - r->z;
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
    r->unk60 = gAiLookDistSum * scale;
    gAiEdgeA = &gPathEdgeA[r->index] + 1;
    gAiEdgeB = &gPathEdgeB[r->index] + 1;
    gAiSteerTarget.x = gAiSteerTarget.x * 0.55f + ((gAiLaneWeightA * gAiEdgeA->x + gAiLaneWeightB * gAiEdgeB->x) - r->x) * 0.45f;
    gAiSteerTarget.z = gAiSteerTarget.z * 0.55f + ((gAiLaneWeightA * gAiEdgeA->z + gAiLaneWeightB * gAiEdgeB->z) - r->z) * 0.45f;
    gAiSteerAngleErr = AngleAtan2Lerp(gAiSteerTarget.x, gAiSteerTarget.z) - MathAngleFromFloat(&r->heading);
    scale = gAiSteerAngleErr * 8.679926e-9f;
    sq = (scale < 0.0f) ? scale * -scale : scale * scale;
    r->steer += (sq - r->steer) * 0.33f;
    if (r->steer > 1.0f) {
        r->steer = 1.0f;
    } else if (r->steer < -1.0f) {
        r->steer = -1.0f;
    }
}
