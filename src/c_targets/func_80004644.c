/* kmc-flags: -g */
/* Camera follow step for the current view slot: eases the yaw, pitch, roll,
   distance and height record toward the target (0.6 and 0.3 for distance
   and height), blends the camera angles, clamps the yaw in two-player
   modes, rebuilds the view matrix and places the eye behind the target.
   The delta updates run dist, yaw, pitch, height, roll; the slot address is
   `base + gCameraView` through a local base, which emits the symbol load
   before the index shift (so it takes v0, as in retail). */
#include "offroad_types.h"

typedef struct {
    s32 yaw;
    s32 pitch;
    s32 roll;
    float height;
    float dist;
    float blendYaw;
    float blendPitch;
    float blendRoll;
    float scaleYaw;
    float scalePitch;
    float scaleRoll;
} Record80102288; /* 44 bytes */

typedef struct {
    s32 yaw;
    s32 pitch;
    s32 roll;
    u8 unkC[0x3C - 0xC];
    float x;
    float y;
    float z;
} Camera;

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
    s32 yaw;
    s32 pitch;
    s32 roll;
} Object;

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 0x4];
} Racer; /* 0x2F4 bytes */

extern s32 gNumPlayers;
extern float *gScratchMtx;
extern Camera *gCamera;
extern s32 gCameraRacer[];
extern s32 gCameraView;
extern s32 gCameraMode[];
extern Racer gRacers[];
extern Object *gCameraTargets[];
extern s32 gCameraEasing[];
extern Record80102288 gCameraSmoothed[];
extern float CameraNitroPullback(void);
extern s32 MathAngleFromFloat(float *);
extern void MtxEuler(Camera *, float *);

void CameraFollow(Record80102288 *target)
{
    s32 *moving;
    s32 *base;
    s32 dyaw;
    s32 dpitch;
    s32 droll;
    float ddist;
    float dheight;
    float h;
    float tmp;
    Racer *racer;

    base = gCameraEasing;
    moving = base + gCameraView;
    if (*moving != 0) {
        dyaw = target->yaw - gCameraSmoothed[gCameraView].yaw;
        dpitch = target->pitch - gCameraSmoothed[gCameraView].pitch;
        ddist = (target->dist - gCameraSmoothed[gCameraView].dist) * 0.6f;
        droll = target->roll - gCameraSmoothed[gCameraView].roll;
        dheight = (target->height - gCameraSmoothed[gCameraView].height) * 0.3f;
        gCameraSmoothed[gCameraView].dist += ddist;
        gCameraSmoothed[gCameraView].yaw += dyaw;
        gCameraSmoothed[gCameraView].pitch += dpitch;
        gCameraSmoothed[gCameraView].height += dheight;
        gCameraSmoothed[gCameraView].roll += droll;
        *moving = (s32)ddist | (s32)dheight | dyaw | dpitch | droll;
    } else {
        gCameraSmoothed[gCameraView].dist = target->dist;
        gCameraSmoothed[gCameraView].height = target->height;
        gCameraSmoothed[gCameraView].yaw = target->yaw;
        gCameraSmoothed[gCameraView].pitch = target->pitch;
        gCameraSmoothed[gCameraView].roll = target->roll;
    }
    racer = &gRacers[gCameraRacer[gCameraView]];
    if (racer->flags & 0x30) {
        dyaw = 0;
        droll = 0;
        dpitch = 0;
    } else {
        dyaw = ((gCameraSmoothed[gCameraView].yaw + gCameraTargets[gCameraView]->yaw) - gCamera->yaw) * target->scaleYaw;
        droll = ((gCameraSmoothed[gCameraView].roll + gCameraTargets[gCameraView]->roll) - gCamera->roll) * target->scaleRoll;
        dpitch = ((gCameraSmoothed[gCameraView].pitch + gCameraTargets[gCameraView]->pitch) - gCamera->pitch) * target->scalePitch;
    }
    tmp = (gCamera->yaw + dyaw) * target->blendYaw + (1.0f - target->blendYaw) * gCameraSmoothed[gCameraView].yaw;
    gCamera->yaw = MathAngleFromFloat(&tmp);
    tmp = (gCamera->roll + droll) * target->blendRoll + (1.0f - target->blendRoll) * gCameraSmoothed[gCameraView].roll;
    gCamera->roll = MathAngleFromFloat(&tmp);
    tmp = (gCamera->pitch + dpitch) * target->blendPitch + (1.0f - target->blendPitch) * gCameraSmoothed[gCameraView].pitch;
    gCamera->pitch = MathAngleFromFloat(&tmp);
    if (!(racer->flags & 0x30) && (u32)(gCameraMode[gCameraView] - 1) < 2 && gNumPlayers < 2) {
        if (gCamera->yaw > target->yaw) {
            gCamera->yaw = target->yaw;
        }
    }
    MtxEuler(gCamera, gScratchMtx);
    h = gCameraSmoothed[gCameraView].height + CameraNitroPullback();
    gCamera->x = gScratchMtx[1] * gCameraSmoothed[gCameraView].dist - gScratchMtx[2] * h + gCameraTargets[gCameraView]->x;
    gCamera->y = gScratchMtx[5] * gCameraSmoothed[gCameraView].dist - gScratchMtx[6] * h + gCameraTargets[gCameraView]->y;
    gCamera->z = gScratchMtx[9] * gCameraSmoothed[gCameraView].dist - gScratchMtx[10] * h + gCameraTargets[gCameraView]->z;
}
