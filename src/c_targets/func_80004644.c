/* kmc-flags: -g */
/* Camera follow step for the current view slot: eases the pitch, yaw, roll,
   distance and height record toward the target (0.6 and 0.3 for height
   and distance), blends the camera angles, clamps the pitch in 1P modes 1
   and 2, rebuilds the view matrix and places the eye behind the target.
   The delta updates run height, pitch, yaw, dist, roll; the slot address is
   `base + gCameraView` through a local base, which emits the symbol load
   before the index shift (so it takes v0, as in retail). */
#include "offroad_camera.h"

extern s32 gNumPlayers;
extern float *gScratchMtx;
extern Camera *gCamera;
extern s32 gCameraRacer[];
extern s32 gCameraView;
extern s32 gCameraMode[];
extern Racer gRacers[];
extern SceneObject *gCameraTargets[];
extern s32 gCameraEasing[];
extern CameraParams gCameraSmoothed[];
extern float CameraNitroPullback(void);
extern s32 MathAngleFromFloat(float *);
extern void MtxEuler(Camera *, float *);

void CameraFollow(CameraParams *target)
{
    s32 *moving;
    s32 *base;
    s32 dpitch;
    s32 dyaw;
    s32 droll;
    float dheight;
    float ddist;
    float back;
    float angle;
    Racer *racer;

    base = gCameraEasing;
    moving = base + gCameraView;
    if (*moving != 0) {
        dpitch = target->pitch - gCameraSmoothed[gCameraView].pitch;
        dyaw = target->yaw - gCameraSmoothed[gCameraView].yaw;
        dheight = (target->height - gCameraSmoothed[gCameraView].height) * 0.6f;
        droll = target->roll - gCameraSmoothed[gCameraView].roll;
        ddist = (target->dist - gCameraSmoothed[gCameraView].dist) * 0.3f;
        gCameraSmoothed[gCameraView].height += dheight;
        gCameraSmoothed[gCameraView].pitch += dpitch;
        gCameraSmoothed[gCameraView].yaw += dyaw;
        gCameraSmoothed[gCameraView].dist += ddist;
        gCameraSmoothed[gCameraView].roll += droll;
        *moving = (s32)dheight | (s32)ddist | dpitch | dyaw | droll;
    } else {
        gCameraSmoothed[gCameraView].height = target->height;
        gCameraSmoothed[gCameraView].dist = target->dist;
        gCameraSmoothed[gCameraView].pitch = target->pitch;
        gCameraSmoothed[gCameraView].yaw = target->yaw;
        gCameraSmoothed[gCameraView].roll = target->roll;
    }
    racer = &gRacers[gCameraRacer[gCameraView]];
    if (racer->flags & 0x30) {
        dpitch = 0;
        droll = 0;
        dyaw = 0;
    } else {
        dpitch = ((gCameraSmoothed[gCameraView].pitch + gCameraTargets[gCameraView]->angle[0]) - gCamera->angle[0]) * target->followRate[0];
        droll = ((gCameraSmoothed[gCameraView].roll + gCameraTargets[gCameraView]->angle[2]) - gCamera->angle[2]) * target->followRate[2];
        dyaw = ((gCameraSmoothed[gCameraView].yaw + gCameraTargets[gCameraView]->angle[1]) - gCamera->angle[1]) * target->followRate[1];
    }
    angle = (gCamera->angle[0] + dpitch) * target->blend[0] + (1.0f - target->blend[0]) * gCameraSmoothed[gCameraView].pitch;
    gCamera->angle[0] = MathAngleFromFloat(&angle);
    angle = (gCamera->angle[2] + droll) * target->blend[2] + (1.0f - target->blend[2]) * gCameraSmoothed[gCameraView].roll;
    gCamera->angle[2] = MathAngleFromFloat(&angle);
    angle = (gCamera->angle[1] + dyaw) * target->blend[1] + (1.0f - target->blend[1]) * gCameraSmoothed[gCameraView].yaw;
    gCamera->angle[1] = MathAngleFromFloat(&angle);
    if (!(racer->flags & 0x30) && (u32)(gCameraMode[gCameraView] - 1) < 2 && gNumPlayers < 2) {
        if (gCamera->angle[0] > target->pitch) {
            gCamera->angle[0] = target->pitch;
        }
    }
    MtxEuler(gCamera, gScratchMtx);
    back = gCameraSmoothed[gCameraView].dist + CameraNitroPullback();
    gCamera->eye.x = gScratchMtx[1] * gCameraSmoothed[gCameraView].height - gScratchMtx[2] * back + gCameraTargets[gCameraView]->pos.x;
    gCamera->eye.y = gScratchMtx[5] * gCameraSmoothed[gCameraView].height - gScratchMtx[6] * back + gCameraTargets[gCameraView]->pos.y;
    gCamera->eye.z = gScratchMtx[9] * gCameraSmoothed[gCameraView].height - gScratchMtx[10] * back + gCameraTargets[gCameraView]->pos.z;
}
