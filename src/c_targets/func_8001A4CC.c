/* kmc-flags: -g */
#include "offroad_racer.h"

typedef struct {
    u8 pad0[0x14];
    s32 player;
} Task;

extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(Racer *);
extern Task *TaskCreateRaw(void (*)(void), u32);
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
        Task *task = TaskCreateRaw(CameraMode4Task, 0xC00);

        task->player = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
