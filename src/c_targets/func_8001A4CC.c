/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(Racer *);
extern PlayerTask *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode4Task(void);

/* Start a spin-out: spinAngle is the heading error to the track, turned the way the
   racer is already rotating, plus (turns - 1) full turns; for a player also start
   CameraMode4Task and switch some pad input off. */
void RacerStartSpinOut(Racer *racer, s32 turns)
{
    s32 player = RacerPlayerIndex();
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
    racer->spinAngle -= (float)(turns - 1) * 360.0f;
    if (racer->flags & 2) {
        PlayerTask *task = TaskCreateRaw(CameraMode4Task, 0xC00);

        task->player = player;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
