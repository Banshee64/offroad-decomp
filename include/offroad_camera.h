#ifndef OFFROAD_CAMERA_H
#define OFFROAD_CAMERA_H

#include "offroad_scene.h"

/*
 * Camera controllers and followers. The view's Camera (0x48: angles, matrix,
 * eye) is in offroad_scene.h. The per-view camera follower gCameraFollower
 * (D_80096AA0) is a Racer: CameraUpdateFollower copies the eye into its pos
 * and runs the racer path code (PathSelectCurrent, PathUpdateProgress,
 * PathRoadFraction) on it, so its section, path points, pathDist, progress,
 * laneTarget and roadPos have the racer meanings. D_80096AD4/D_80096ADC are
 * gCameraFollower + 0x34 (section) and + 0x3C (prevPathPoint).
 */

/* A camera mode's parameters (0x2C bytes): the presets (gCameraPresets[mode],
 * gCameraPreset0..8) and the per-view gCameraTarget, gCameraSmoothed and
 * gCameraKeyParams records. CameraFollow places the eye at the followed
 * object's pos + up * height - forward * dist (forward is the camera matrix
 * z column, up the y column), with CameraNitroPullback added to dist;
 * CameraModeAutoPitch sets pitch = -atan2(height, dist). The angle offsets
 * are added to the followed object's angles; per axis (pitch, yaw, roll, the
 * Camera.angle order), the camera turns toward that sum by followRate and
 * the result is mixed with the offset alone by blend:
 *   angle = (angle + (offset + objAngle - angle) * followRate) * blend
 *           + (1 - blend) * offset */
typedef struct CameraParams {
    /* 0x00 */ s32 pitch; /* clamps the camera pitch in 1P modes 1 and 2 */
    /* 0x04 */ s32 yaw;
    /* 0x08 */ s32 roll;
    /* 0x0C */ float dist; /* behind the object; gCameraModeAdjC adds an offset by the object's kind */
    /* 0x10 */ float height; /* above the object; road clearance = height + 9000 (mode 7) */
    /* 0x14 */ float blend[3];
    /* 0x20 */ float followRate[3];
} CameraParams; /* 0x2C bytes */

/* A keyframe track for CameraKeyframeStep (gCameraKeysMode7): segment k
 * runs from keys[k] to keys[k + 1], ends when the view's key clock reaches
 * times[k] and lasts durations[k]; after count segments the clock wraps.
 * The step interpolates the angles, dist and height into gCameraKeyParams. */
typedef struct CameraKeyTrack {
    /* 0x00 */ s32 count;
    /* 0x04 */ CameraParams **keys;
    /* 0x08 */ s32 *times;
    /* 0x0C */ s32 *durations;
} CameraKeyTrack; /* 0x10 bytes */

/* An object animation state (0x14 bytes): AnimInitPool links 200 of them
 * into gAnimFreeList; AnimStart pushes one onto gAnimActiveList for an
 * object and script, AnimTask runs the script, and AnimFind/AnimStop look
 * one up by its object. */
typedef struct AnimState {
    /* 0x00 */ struct AnimState *next;
    /* 0x04 */ struct SceneObject *obj;
    /* 0x08 */ s32 timer; /* ticks until the next op; while negative the script holds */
    /* 0x0C */ s32 pc; /* current (op, arg) pair */
    /* 0x10 */ s32 *script; /* [0] = count, then (op, arg) pairs */
} AnimState; /* 0x14 bytes */

#endif
