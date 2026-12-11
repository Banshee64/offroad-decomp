/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(Racer *);
extern PlayerTask *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode4Task(void);

void RacerStartSpinOut(Racer *racer, s32 lap)
{
    s32 value = RacerPlayerIndex();
    float angle;

    racer->flags |= 0x10;
    angle = RacerTrackHeadingDiff(racer);
    racer->spinAngle = angle;
    if ((racer->angVel.y < 0.0f) != (angle < 0.0f)) {
        float magnitude = angle;

        if (angle < 0.0f) {
            magnitude = -angle;
        }
        racer->spinAngle = magnitude;
    } else {
        if (!(angle < 0.0f)) {
            angle = -angle;
        }
        racer->spinAngle = angle;
    }
    racer->spinAngle -= (float)(lap - 1) * 360.0f;
    if (racer->flags & 2) {
        PlayerTask *task = TaskCreateRaw(CameraMode4Task, 0xC00);

        task->player = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
