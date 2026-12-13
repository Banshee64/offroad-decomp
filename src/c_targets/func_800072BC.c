/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_camera.h"

extern CameraParams gCameraPreset1;
extern CameraParams gCameraPreset2;
extern CameraParams gCameraPreset4; /* gCameraPresets[4] */
extern CameraParams *gCameraPresets[];
extern s32 gNumPlayers;
extern u32 gObjFlagCameraSettled;
extern u8 gCabinetLamps;
extern s32 gContinuing;
extern Camera gCameras[];
extern SceneObject *gRacerObjs[];
extern s32 gPadViewFlag;
extern s32 D_80097124;
extern s32 gCameraModeChoice[];
extern s32 gPlayerRacers[];
extern Camera *gCamera;
extern s32 gCameraRacer[];
extern s32 gCameraView;
extern s32 gCameraMode[];
extern CameraParams gCameraTarget[];
extern SceneObject *gCameraTargets[];
extern s32 gCameraEasing[];
extern s32 gTrack;
extern s32 gSavedCameraModes[];
extern CameraParams gCameraSmoothed[];
extern void CameraTask(void);
extern void CameraFollow(CameraParams *);
extern void CameraSnapFollower(void);
extern void CameraUpdateFollower(void);
extern void CameraLoadParams(CameraParams *, s32);
extern u32 *TaskCreate(void (*)(void), u32);
extern void TrackSettleSections(void);

/* Race camera setup: pick the follow-camera constants for one or two
   players, then for each player bind its camera and car object, choose the
   camera mode (from gSavedCameraModes, or 2 when gContinuing is clear), load that
   mode's preset and seed the camera from it, and start its task. The
   per-branch stores cross-jump into the shared tail retail has. */
void CameraStartRace(void)
{
    s32 i;
    SceneObject *obj;

    gCabinetLamps &= 0xF1;
    if (gNumPlayers < 2) {
        gCameraPreset1.pitch = 0xFDDDDDDD;
        gCameraPreset2.pitch = 0xF8E38E36;
        gCameraPreset1.dist = 896.0f;
        gCameraPreset1.followRate[0] = 0.2f;
        gCameraPreset2.dist = 1408.0f;
        gCameraPreset2.followRate[0] = 0.15f;
        gCameraPreset4.dist = 896.0f;
    } else {
        gCameraPreset1.pitch = 0xFE93E93E;
        gCameraPreset1.dist = 1568.0f;
        if (gTrack == 3) {
            gCameraPreset1.followRate[0] = 0.4f;
            gCameraPreset2.followRate[0] = 0.4f;
        } else {
            gCameraPreset1.followRate[0] = 0.2f;
            gCameraPreset2.followRate[0] = 0.2f;
        }
        gCameraPreset2.pitch = 0xFDDDDDDD;
        gCameraPreset2.dist = 2208.0f;
        gCameraPreset4.dist = 1568.0f;
    }
    for (i = 0; i < gNumPlayers; i++) {
        gCameraRacer[i] = gPlayerRacers[i];
        obj = gRacerObjs[gPlayerRacers[i]];
        gCamera = &gCameras[i];
        gCameraTargets[i] = obj;
        gCameraView = i;
        obj->flags &= ~gObjFlagCameraSettled;
        gCameraEasing[i] = 1;
        if (gContinuing != 0) {
            gCameraMode[i] = gSavedCameraModes[i];
        } else {
            gCameraMode[i] = 2;
            D_80097124 = 0x400000;
            gPadViewFlag = 0x400000;
        }
        switch (gCameraMode[gCameraView]) {
        case 0:
            gCabinetLamps |= 2;
            break;
        case 2:
            gCabinetLamps |= 8;
            break;
        default:
            gCameraMode[gCameraView] = 1;
            gCabinetLamps |= 4;
            break;
        }
        gCameraModeChoice[gCameraView] = gCameraMode[gCameraView];
        gSavedCameraModes[gCameraView] = gCameraMode[gCameraView];
        CameraLoadParams(gCameraPresets[gCameraMode[gCameraView]], 1);
        gCameraSmoothed[gCameraView] = gCameraTarget[gCameraView];
        gCamera->angle[0] = gCameraTargets[gCameraView]->angle[0] + gCameraSmoothed[gCameraView].pitch;
        gCamera->angle[1] = gCameraTargets[gCameraView]->angle[1];
        CameraFollow(&gCameraTarget[gCameraView]);
        CameraSnapFollower();
        CameraUpdateFollower();
        TaskCreate(CameraTask, 0xC00)[5] = gCameraView;
    }
    TrackSettleSections();
}
