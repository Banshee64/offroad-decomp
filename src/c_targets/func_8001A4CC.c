/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(u32 *);
extern u32 *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode4Task(void);

void RacerStartSpinOut(u32 *object, s32 lap)
{
    s32 value = RacerPlayerIndex();
    float angle;

    object[0] |= 0x10;
    angle = RacerTrackHeadingDiff(object);
    ((float *)object)[68] = angle;
    if ((((float *)object)[41] < 0.0f) != (angle < 0.0f)) {
        float magnitude = angle;

        if (angle < 0.0f) {
            magnitude = -angle;
        }
        ((float *)object)[68] = magnitude;
    } else {
        if (!(angle < 0.0f)) {
            angle = -angle;
        }
        ((float *)object)[68] = angle;
    }
    ((float *)object)[68] -= (float)(lap - 1) * 360.0f;
    if (object[0] & 2) {
        u32 *task = TaskCreateRaw(CameraMode4Task, 0xC00);

        task[5] = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
