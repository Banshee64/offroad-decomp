/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 angle[3];
    u8 unkC[0x3C - 0xC];
    Vec3f pos;
} Camera;

typedef struct {
    u32 flags;
    u8 unk4[0x8 - 0x4];
    s32 unk8;
    u8 unkC[0x34 - 0xC];
    s32 key;
    u8 unk38[0x50 - 0x38];
    s32 distance;
    u8 unk54[0x58 - 0x54];
    float laneTarget;
    float roadPos;
    u8 unk60[0x70 - 0x60];
    Vec3f pos;
    Vec3f vel;
    u8 unk88[0x94 - 0x88];
    float angle[3];
    u8 unkA0[0x2F4 - 0xA0];
} Record80096AA0; /* 0x2F4 bytes */

extern s32 gCameraView;
extern Camera *gCamera;
extern Record80096AA0 gCameraFollower[];
extern Vec3f gCameraPrevPos[];
extern s32 gCameraRoadWidth[];
extern s32 gCameraRoadHeading[];
extern s32 gCameraTrackDist[];
extern s32 gWindowForward[];
extern s32 gPathDirection;
extern void PathSelectCurrent(Record80096AA0 *);
extern void PathUpdateProgress(Record80096AA0 *);
extern float PathRoadFraction(Record80096AA0 *);
extern float PathRoadFractionEx(Record80096AA0 *, s32 *, s32 *);
extern s32 TrackSectionAt(float, float, s32);
extern void CameraUpdateRoadClear(void);

/* Refresh the current player's camera record from the camera: position,
   velocity since last frame (gCameraPrevPos), angles, path state (via
   PathSelectCurrent/80000A94/800004C0/8000067C), distance and lookup key,
   then remember the camera position for the next frame. */
void CameraUpdateFollower(void)
{
    gCameraFollower[gCameraView].flags = 12;
    gCameraFollower[gCameraView].unk8 = -1;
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
    gCameraTrackDist[gCameraView] = gCameraFollower[gCameraView].distance;
    gCameraFollower[gCameraView].key = TrackSectionAt(gCamera->pos.x, gCamera->pos.z,
                                               gCameraFollower[gCameraView].key);
    if (gCameraFollower[gCameraView].flags & 0x100) {
        gWindowForward[gCameraView] = gPathDirection ^ 1;
    } else {
        gWindowForward[gCameraView] = gPathDirection;
    }
    CameraUpdateRoadClear();
    gCameraPrevPos[gCameraView] = gCamera->pos;
}
