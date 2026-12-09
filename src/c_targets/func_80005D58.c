/* kmc-flags: -g */
#include "offroad_racer.h"

typedef struct {
    s32 angle[3];
    u8 unkC[0x3C - 0xC];
    RacerVec3 pos;
} Camera;

extern s32 gCameraView;
extern Camera *gCamera;
extern Racer gCameraFollower[];
extern RacerVec3 gCameraPrevPos[];
extern s32 gCameraRoadWidth[];
extern s32 gCameraRoadHeading[];
extern s32 gCameraTrackDist[];
extern s32 gWindowForward[];
extern s32 gPathDirection;
extern void PathSelectCurrent(Racer *);
extern void PathUpdateProgress(Racer *);
extern float PathRoadFraction(Racer *);
extern float PathRoadFractionEx(Racer *, s32 *, s32 *);
extern s32 TrackSectionAt(float, float, s32);
extern void CameraUpdateRoadClear(void);

/* Refresh the current player's camera record from the camera: position,
   velocity since last frame (gCameraPrevPos), angles, path state (via
   PathSelectCurrent/80000A94/800004C0/8000067C), distance and lookup key,
   then remember the camera position for the next frame. */
void CameraUpdateFollower(void)
{
    gCameraFollower[gCameraView].flags = 12;
    gCameraFollower[gCameraView].index = -1;
    gCameraFollower[gCameraView].pos = gCamera->pos;
    gCameraFollower[gCameraView].vel.x = gCamera->pos.x - gCameraPrevPos[gCameraView].x;
    gCameraFollower[gCameraView].vel.y = gCamera->pos.y - gCameraPrevPos[gCameraView].y;
    gCameraFollower[gCameraView].vel.z = gCamera->pos.z - gCameraPrevPos[gCameraView].z;
    gCameraFollower[gCameraView].angle[0] = gCamera->angle[0];
    gCameraFollower[gCameraView].angle[1] = gCamera->angle[1];
    gCameraFollower[gCameraView].angle[2] = gCamera->angle[2];
    PathSelectCurrent(&gCameraFollower[gCameraView]);
    PathUpdateProgress(&gCameraFollower[gCameraView]);
    gCameraFollower[gCameraView].roadPos = PathRoadFraction(&gCameraFollower[gCameraView]);
    gCameraFollower[gCameraView].laneTarget = PathRoadFractionEx(&gCameraFollower[gCameraView], &gCameraRoadWidth[gCameraView], &gCameraRoadHeading[gCameraView]);
    gCameraTrackDist[gCameraView] = gCameraFollower[gCameraView].pathDist;
    gCameraFollower[gCameraView].section = TrackSectionAt(gCamera->pos.x, gCamera->pos.z,
                                               gCameraFollower[gCameraView].section);
    if (gCameraFollower[gCameraView].flags & 0x100) {
        gWindowForward[gCameraView] = gPathDirection ^ 1;
    } else {
        gWindowForward[gCameraView] = gPathDirection;
    }
    CameraUpdateRoadClear();
    gCameraPrevPos[gCameraView] = gCamera->pos;
}
