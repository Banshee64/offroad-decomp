/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(Racer *);
extern PlayerTask *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode1Task(void);

void RacerStartWrongWayTurn(Racer *racer)
{
    s32 value = RacerPlayerIndex();
    float angle;

    racer->flags |= 0x10;
    angle = RacerTrackHeadingDiff(racer);
    racer->spinAngle = angle;
    if (angle < 0.0f) {
        racer->angVel.y = -0.36f;
        racer->spinAngle = angle + 360.0f;
    } else {
        racer->angVel.y = 0.36f;
        racer->spinAngle = 360.0f - angle;
    }
    if (racer->flags & 0x800) {
        racer->vel.x *= -0.25f;
        racer->vel.z *= -0.25f;
    }
    if (racer->flags & 2) {
        PlayerTask *task = TaskCreateRaw(CameraMode1Task, 0xC00);

        task->player = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
