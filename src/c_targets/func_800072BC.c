/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_scene.h"

typedef struct {
    s32 pitch;
    s32 yaw;
    s32 roll;
    float height;
    float dist;
    float blend[3];
    float scale[3];
} Record80102288; /* 44 bytes */

extern s32 gCameraPreset1;
extern float D_8006C244;
extern float D_8006C258;
extern s32 gCameraPreset2;
extern float D_8006C270;
extern float D_8006C284;
extern float D_8006C2C8;
extern Record80102288 *gCameraPresets[];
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
extern Record80102288 gCameraTarget[];
extern SceneObject *gCameraTargets[];
extern s32 gCameraEasing[];
extern s32 gTrack;
extern s32 gSavedCameraModes[];
extern Record80102288 gCameraSmoothed[];
extern void CameraTask(void);
extern void CameraFollow(Record80102288 *);
extern void CameraSnapFollower(void);
extern void CameraUpdateFollower(void);
extern void CameraLoadParams(Record80102288 *, s32);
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
        gCameraPreset1 = 0xFDDDDDDD;
        gCameraPreset2 = 0xF8E38E36;
        D_8006C244 = 896.0f;
        D_8006C258 = 0.2f;
        D_8006C270 = 1408.0f;
        D_8006C284 = 0.15f;
        D_8006C2C8 = 896.0f;
    } else {
        gCameraPreset1 = 0xFE93E93E;
        D_8006C244 = 1568.0f;
        if (gTrack == 3) {
            D_8006C258 = 0.4f;
            D_8006C284 = 0.4f;
        } else {
            D_8006C258 = 0.2f;
            D_8006C284 = 0.2f;
        }
        gCameraPreset2 = 0xFDDDDDDD;
        D_8006C270 = 2208.0f;
        D_8006C2C8 = 1568.0f;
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
