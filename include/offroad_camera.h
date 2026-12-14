#ifndef OFFROAD_CAMERA_H
#define OFFROAD_CAMERA_H

#include "offroad_scene.h"
#include "offroad_object.h"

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
    /* 0x0C */ float dist; /* behind the object; gCameraModeDistAdj adds an offset by the object's kind */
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

/* The per-view camera tasks: CameraTask and the CameraPickMode0/1/2 tasks
 * keep the view they serve (the player slot in two-player races) in the
 * first task word. */
typedef struct CameraViewTask {
    GAME_TASK_HEAD
    /* 0x14 */ s32 view;
} CameraViewTask;

#endif
