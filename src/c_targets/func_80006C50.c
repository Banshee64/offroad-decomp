/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 w[11];
} Record44; /* 44 bytes */

typedef struct {
    s32 x;
    float y;
    s32 z;
} Position;

typedef struct {
    u32 unk0;
    s32 unk4;
    s32 unk8;
    u8 unkC[0x3C - 0xC];
    Position pos;
    u8 unk48[72 - 0x48];
} Record80094A70; /* 72 bytes */

extern Record80094A70 gCameras[];
extern s32 gCameraMode[];
extern s32 gCameraModeChoice[];
extern Record80094A70 *gCamera;
extern Record44 *gCameraPresets[];
extern Record44 gCameraSmoothed[];
extern Record44 gCameraTarget[];
extern Record44 gCameraKeyParams[];
extern Record44 gCameraPreset5;
extern s32 gCameraTrackDist[];
extern s32 gCameraPitchDist[];
extern s32 gCameraGroundCell[];
extern s32 gCameraGroundHit[];
extern s32 gCameraTerrainFlags[];
extern s32 gCameraNitroPull[];
extern s32 gCameraTargets[];
extern s32 gCameraRacer[];
extern s32 gCameraEasing[];
extern s32 gCameraRoadClearance[];
extern s32 gNitroCamFrames;
extern Position gCameraPrevPos[];

/* Reset both players' state records and per-player tables. */
void CameraResetAll(void)
{
    s32 i;
    Record80094A70 *obj;

    for (i = 0; i < 2; i++) {
        obj = &gCameras[i];
        obj->pos.x = 0;
        obj->pos.z = 0;
        obj->pos.y = 1280.0f;
        obj->unk4 = 0;
        obj->unk0 = 0xFD27D27C;
        obj->unk8 = 0;
        gCameraMode[i] = 1;
        gCameraModeChoice[i] = 1;
        gCamera = obj;
        gCameraSmoothed[i] = *gCameraPresets[gCameraMode[i]];
        gCameraTarget[i] = gCameraPreset5;
        gCameraKeyParams[i] = gCameraPreset5;
        gCameraTrackDist[i] = 0;
        gCameraPitchDist[i] = 0;
        gCameraGroundCell[i] = 0;
        gCameraGroundHit[i] = -1;
        gCameraTerrainFlags[i] = 0;
        gCameraNitroPull[i] = 0;
        gCameraTargets[i] = 0;
        gCameraRacer[i] = 0;
        gCameraEasing[i] = 0;
        gCameraRoadClearance[i] = 0;
        gNitroCamFrames = 0;
        gCameraPrevPos[i] = gCamera->pos;
    }
}
