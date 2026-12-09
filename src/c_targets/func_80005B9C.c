/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[0x3C];
    s32 *distances;
} Path;

typedef struct {
    s32 angle[3];
    float mtx[4][3];
    Vec3f eye;
} Camera; /* 0x48 bytes */

/* View of gCameraFollower (D_80096AA0, a racer-shaped 0x2F4-byte record)
   starting at its +0x3C prevPathPoint field; member names follow the racer. */
typedef struct {
    s32 prevPathPoint;
    s32 pathPoint;
    u8 unk8[0x14 - 0x8];
    s32 pathDist;
    s32 progress;
    float laneTarget;
    float roadPos;
    u8 unk24[0x2F4 - 0x24];
} Record80096ADC;

extern s32 gCameraView;
extern Record80096ADC D_80096ADC[];
extern Path *gCurPath;
extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern float gCameraRoadClearance[];
extern Camera *gCamera;
extern float FloatRecipSafe(float);

/* Interpolate a height between the view's current path nodes
   (prevPathPoint/pathPoint) using the gPathEdgeA and gPathEdgeB node pairs,
   then ease the view's gCameraRoadClearance entry 33% towards gCamera's
   eye height minus it. */
void CameraUpdateRoadClear(void)
{
    s32 from = D_80096ADC[gCameraView].prevPathPoint;
    s32 to = D_80096ADC[gCameraView].pathPoint;
    s32 *dist = gCurPath->distances;
    float inv = FloatRecipSafe((float)(dist[to] - dist[from]));
    float hFrom;
    float hTo;
    float h;

    hFrom = D_80096ADC[gCameraView].roadPos * (gPathEdgeB[from].y - gPathEdgeA[from].y) + gPathEdgeA[from].y;
    hTo = D_80096ADC[gCameraView].roadPos * (gPathEdgeB[to].y - gPathEdgeA[to].y) + gPathEdgeA[to].y;
    h = (float)(D_80096ADC[gCameraView].progress - D_80096ADC[gCameraView].pathDist) * inv * (hTo - hFrom) + hFrom;
    gCameraRoadClearance[gCameraView] = gCameraRoadClearance[gCameraView] * 0.67f + (gCamera->eye.y - h) * 0.33f;
}
