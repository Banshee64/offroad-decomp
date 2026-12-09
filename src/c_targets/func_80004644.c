/* kmc-flags: -g */
/* Camera follow step for the current view slot: eases the pitch, yaw, roll,
   distance and height record toward the target (0.6 and 0.3 for distance
   and height), blends the camera angles, clamps the pitch in two-player
   modes, rebuilds the view matrix and places the eye behind the target.
   The delta updates run dist, pitch, yaw, height, roll; the slot address is
   `base + gCameraView` through a local base, which emits the symbol load
   before the index shift (so it takes v0, as in retail). */
#include "offroad_scene.h"

typedef struct {
    s32 pitch;
    s32 yaw;
    s32 roll;
    float height;
    float dist;
    float blendPitch;
    float blendYaw;
    float blendRoll;
    float scalePitch;
    float scaleYaw;
    float scaleRoll;
} Record80102288; /* 44 bytes */

extern s32 gNumPlayers;
extern float *gScratchMtx;
extern Camera *gCamera;
extern s32 gCameraRacer[];
extern s32 gCameraView;
extern s32 gCameraMode[];
extern Racer gRacers[];
extern SceneObject *gCameraTargets[];
extern s32 gCameraEasing[];
extern Record80102288 gCameraSmoothed[];
extern float CameraNitroPullback(void);
extern s32 MathAngleFromFloat(float *);
extern void MtxEuler(Camera *, float *);

void CameraFollow(Record80102288 *target)
{
    s32 *moving;
    s32 *base;
    s32 dpitch;
    s32 dyaw;
    s32 droll;
    float ddist;
    float dheight;
    float h;
    float tmp;
    Racer *racer;

    base = gCameraEasing;
    moving = base + gCameraView;
    if (*moving != 0) {
        dpitch = target->pitch - gCameraSmoothed[gCameraView].pitch;
        dyaw = target->yaw - gCameraSmoothed[gCameraView].yaw;
        ddist = (target->dist - gCameraSmoothed[gCameraView].dist) * 0.6f;
        droll = target->roll - gCameraSmoothed[gCameraView].roll;
        dheight = (target->height - gCameraSmoothed[gCameraView].height) * 0.3f;
        gCameraSmoothed[gCameraView].dist += ddist;
        gCameraSmoothed[gCameraView].pitch += dpitch;
        gCameraSmoothed[gCameraView].yaw += dyaw;
        gCameraSmoothed[gCameraView].height += dheight;
        gCameraSmoothed[gCameraView].roll += droll;
        *moving = (s32)ddist | (s32)dheight | dpitch | dyaw | droll;
    } else {
        gCameraSmoothed[gCameraView].dist = target->dist;
        gCameraSmoothed[gCameraView].height = target->height;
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
        dpitch = ((gCameraSmoothed[gCameraView].pitch + gCameraTargets[gCameraView]->angle[0]) - gCamera->angle[0]) * target->scalePitch;
        droll = ((gCameraSmoothed[gCameraView].roll + gCameraTargets[gCameraView]->angle[2]) - gCamera->angle[2]) * target->scaleRoll;
        dyaw = ((gCameraSmoothed[gCameraView].yaw + gCameraTargets[gCameraView]->angle[1]) - gCamera->angle[1]) * target->scaleYaw;
    }
    tmp = (gCamera->angle[0] + dpitch) * target->blendPitch + (1.0f - target->blendPitch) * gCameraSmoothed[gCameraView].pitch;
    gCamera->angle[0] = MathAngleFromFloat(&tmp);
    tmp = (gCamera->angle[2] + droll) * target->blendRoll + (1.0f - target->blendRoll) * gCameraSmoothed[gCameraView].roll;
    gCamera->angle[2] = MathAngleFromFloat(&tmp);
    tmp = (gCamera->angle[1] + dyaw) * target->blendYaw + (1.0f - target->blendYaw) * gCameraSmoothed[gCameraView].yaw;
    gCamera->angle[1] = MathAngleFromFloat(&tmp);
    if (!(racer->flags & 0x30) && (u32)(gCameraMode[gCameraView] - 1) < 2 && gNumPlayers < 2) {
        if (gCamera->angle[0] > target->pitch) {
            gCamera->angle[0] = target->pitch;
        }
    }
    MtxEuler(gCamera, gScratchMtx);
    h = gCameraSmoothed[gCameraView].height + CameraNitroPullback();
    gCamera->eye.x = gScratchMtx[1] * gCameraSmoothed[gCameraView].dist - gScratchMtx[2] * h + gCameraTargets[gCameraView]->pos.x;
    gCamera->eye.y = gScratchMtx[5] * gCameraSmoothed[gCameraView].dist - gScratchMtx[6] * h + gCameraTargets[gCameraView]->pos.y;
    gCamera->eye.z = gScratchMtx[9] * gCameraSmoothed[gCameraView].dist - gScratchMtx[10] * h + gCameraTargets[gCameraView]->pos.z;
}
