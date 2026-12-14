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
   clock by gFrameTicks. dist and height are interpolated through the s32 delta as
   well, so they step in whole units (as in retail). */
void CameraKeyframeStep(CameraKeyTrack *track)
{
    s32 *times = track->times;
    s32 *durations = track->durations;
    s32 key;
    CameraParams *from;
    CameraParams *to;
    s32 elapsed;
    float fraction;
    s32 delta;

    if (gCameraKeyClock[gCameraView] >= times[gCameraKeyIndex[gCameraView]]) {
        gCameraKeyIndex[gCameraView]++;
    }
    if (gCameraKeyIndex[gCameraView] == track->count) {
        gCameraKeyClock[gCameraView] -= times[gCameraKeyIndex[gCameraView] - 1];
        gCameraKeyIndex[gCameraView] = 0;
    }
    key = gCameraKeyIndex[gCameraView];
    from = track->keys[key];
    to = track->keys[key + 1];
    if (key > 0) {
        elapsed = gCameraKeyClock[gCameraView] - times[key - 1];
    } else {
        elapsed = gCameraKeyClock[gCameraView];
    }
    fraction = (float)elapsed * FloatRecipSafe((float)durations[gCameraKeyIndex[gCameraView]]);
    delta = (s32)((float)(to->pitch - from->pitch) * fraction);
    gCameraKeyParams[gCameraView].pitch = from->pitch + delta;
    delta = (s32)((float)(to->yaw - from->yaw) * fraction);
    gCameraKeyParams[gCameraView].yaw = from->yaw + delta;
    delta = (s32)((float)(to->roll - from->roll) * fraction);
    gCameraKeyParams[gCameraView].roll = from->roll + delta;
    delta = (s32)((to->dist - from->dist) * fraction);
    gCameraKeyParams[gCameraView].dist = from->dist + delta;
    delta = (s32)((to->height - from->height) * fraction);
    gCameraKeyParams[gCameraView].height = from->height + delta;
    gCameraKeyClock[gCameraView] += gFrameTicks;
}
