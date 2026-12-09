/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

typedef struct {
    s32 count;
    Record80102288 **keys;
    s32 *times;
    s32 *durations;
} KeyTrack;

extern s32 gCameraView;
extern s32 gFrameTicks;
extern s32 gCameraKeyIndex[];
extern s32 gCameraKeyClock[];
extern Record80102288 gCameraKeyParams[];
extern float FloatRecipSafe(float);

/* Advance the current player's keyframe track: step to the next key when
   the clock passes its time (wrapping at `count`), then interpolate the
   gCameraKeyParams record between the current and next keys and advance the
   clock by gFrameTicks. */
void CameraKeyframeStep(KeyTrack *track)
{
    s32 *times = track->times;
    s32 *durations = track->durations;
    s32 k;
    Record80102288 *from;
    Record80102288 *to;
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
    d = (s32)((float)(to->value - from->value) * f);
    gCameraKeyParams[gCameraView].value = from->value + d;
    d = (s32)((float)(to->unk4 - from->unk4) * f);
    gCameraKeyParams[gCameraView].unk4 = from->unk4 + d;
    d = (s32)((float)(to->unk8 - from->unk8) * f);
    gCameraKeyParams[gCameraView].unk8 = from->unk8 + d;
    d = (s32)((to->unkC - from->unkC) * f);
    gCameraKeyParams[gCameraView].unkC = from->unkC + d;
    d = (s32)((to->unk10 - from->unk10) * f);
    gCameraKeyParams[gCameraView].unk10 = from->unk10 + d;
    gCameraKeyClock[gCameraView] += gFrameTicks;
}
