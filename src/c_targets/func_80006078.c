/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern s32 gCameraMode[];
extern CameraParams gCameraTarget[];
extern SceneObject *gCameraTargets[];
extern s32 *gCameraModeDistAdj[];
extern s32 *gCameraModePitchAdj[];

/* Copy src into the current player's record (gCameraView), adding the
   per-kind offsets from gCameraModeDistAdj (to dist) and, when `withPitchYaw` is
   set, gCameraModePitchAdj (to pitch) for the player's gCameraMode entry; the
   tables are indexed by the followed object's kind. */
void CameraLoadParams(CameraParams *src, s32 withPitchYaw)
{
    s32 *table;
    float dist;
    s32 pitch;

    gCameraTarget[gCameraView].height = src->height;
    gCameraTarget[gCameraView].roll = src->roll;
    gCameraTarget[gCameraView].blend[0] = src->blend[0];
    gCameraTarget[gCameraView].blend[1] = src->blend[1];
    gCameraTarget[gCameraView].blend[2] = src->blend[2];
    gCameraTarget[gCameraView].followRate[0] = src->followRate[0];
    gCameraTarget[gCameraView].followRate[1] = src->followRate[1];
    gCameraTarget[gCameraView].followRate[2] = src->followRate[2];
    gCameraTarget[gCameraView].dist = dist = src->dist;
    table = gCameraModeDistAdj[gCameraMode[gCameraView]];
    if (table != 0) {
        gCameraTarget[gCameraView].dist = dist + (float)table[gCameraTargets[gCameraView]->kind];
    }
    if (withPitchYaw) {
        gCameraTarget[gCameraView].yaw = src->yaw;
        gCameraTarget[gCameraView].pitch = pitch = src->pitch;
        table = gCameraModePitchAdj[gCameraMode[gCameraView]];
        if (table != 0) {
            gCameraTarget[gCameraView].pitch = pitch + table[gCameraTargets[gCameraView]->kind];
        }
    }
}
