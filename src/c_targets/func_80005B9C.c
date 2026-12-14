/* kmc-flags: -g */
#include "offroad_camera.h"
#include "offroad_track.h"

extern s32 gCameraView;
extern Racer gCameraFollower[];
extern struct RacerPath *gCurPath;
extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;
extern float gCameraRoadClearance[];
extern Camera *gCamera;
extern float FloatRecipSafe(float);

/* Interpolate a height between the view's current path nodes
   (prevPathPoint/pathPoint) using the gPathEdgeA and gPathEdgeB node pairs,
   then ease the view's gCameraRoadClearance entry 33% towards gCamera's
   eye height minus it. */
void CameraUpdateRoadClear(void)
{
    s32 from = gCameraFollower[gCameraView].prevPathPoint;
    s32 to = gCameraFollower[gCameraView].pathPoint;
    s32 *dist = gCurPath->dist;
    float inv = FloatRecipSafe((float)(dist[to] - dist[from]));
    float hFrom;
    float hTo;
    float height;

    hFrom = gCameraFollower[gCameraView].roadPos * (gPathEdgeB[from].y - gPathEdgeA[from].y) + gPathEdgeA[from].y;
    hTo = gCameraFollower[gCameraView].roadPos * (gPathEdgeB[to].y - gPathEdgeA[to].y) + gPathEdgeA[to].y;
    height = (float)(gCameraFollower[gCameraView].progress - gCameraFollower[gCameraView].pathDist) * inv * (hTo - hFrom) + hFrom;
    gCameraRoadClearance[gCameraView] = gCameraRoadClearance[gCameraView] * 0.67f + (gCamera->eye.y - height) * 0.33f;
}
