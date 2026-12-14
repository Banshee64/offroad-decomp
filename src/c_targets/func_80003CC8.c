/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(Racer *);
extern PlayerTask *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode1Task(void);

/* Start a wrong-way turn: spin the racer round (spinAngle and yaw rate from its
   heading against the track), reverse a quarter of the velocity when it was going
   backwards, and for a player start the CameraMode1Task with some pad input off. */
void RacerStartWrongWayTurn(Racer *racer)
{
    s32 player = RacerPlayerIndex();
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

        task->player = player;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
