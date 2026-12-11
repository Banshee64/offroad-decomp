/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern s32 gFrameTicks;
extern s32 gCameraKeyIndex[];
extern s32 gCameraKeyClock[];
extern CameraParams gCameraKeyParams[];
extern float FloatRecipSafe(float);

/* Advance the current player's keyframe track: step to the next key when
   the clock passes its time (wrapping at `count`), then interpolate the
   gCameraKeyParams record between the current and next keys and advance the
   clock by gFrameTicks. dist and height are interpolated through the s32 d as
   well, so they step in whole units (as in retail). */
void CameraKeyframeStep(CameraKeyTrack *track)
{
    s32 *times = track->times;
    s32 *durations = track->durations;
    s32 k;
    CameraParams *from;
    CameraParams *to;
    s32 elapsed;
    float f;
    s32 d;

    if (gCameraKeyClock[gCameraView] >= times[gCameraKeyIndex[gCameraView]]) {
        gCameraKeyIndex[gCameraView]++;
    }
    if (gCameraKeyIndex[gCameraView] == track->count) {
        gCameraKeyClock[gCameraView] -= times[gCameraKeyIndex[gCameraView] - 1];
        gCameraKeyIndex[gCameraView] = 0;
    }
    k = gCameraKeyIndex[gCameraView];
    from = track->keys[k];
    to = track->keys[k + 1];
    if (k > 0) {
        elapsed = gCameraKeyClock[gCameraView] - times[k - 1];
    } else {
        elapsed = gCameraKeyClock[gCameraView];
    }
    f = (float)elapsed * FloatRecipSafe((float)durations[gCameraKeyIndex[gCameraView]]);
    d = (s32)((float)(to->pitch - from->pitch) * f);
    gCameraKeyParams[gCameraView].pitch = from->pitch + d;
    d = (s32)((float)(to->yaw - from->yaw) * f);
    gCameraKeyParams[gCameraView].yaw = from->yaw + d;
    d = (s32)((float)(to->roll - from->roll) * f);
    gCameraKeyParams[gCameraView].roll = from->roll + d;
    d = (s32)((to->dist - from->dist) * f);
    gCameraKeyParams[gCameraView].dist = from->dist + d;
    d = (s32)((to->height - from->height) * f);
    gCameraKeyParams[gCameraView].height = from->height + d;
    gCameraKeyClock[gCameraView] += gFrameTicks;
}
