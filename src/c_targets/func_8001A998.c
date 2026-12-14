/* kmc-flags: -g */
#include "offroad_scene.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

extern float gFltMaxRoll;
extern u32 gPadEnableMask;
extern s32 gCameraMode[];
extern float FloatRecipSafe(float);
extern float RandSigned(void);
extern s32 RacerPlayerIndex(Racer *);
extern u32 *TaskCreateRaw(void (*)(void), u32);
extern void RacerCrashPhysics(Racer *), CameraMode1Task(void);

/* Crash setup (rolling variant): derives a tumble strength from the
   racer's vertical speed (vel.y) and how far the wheels sank, then sets the roll
   rate (angVel.x, toward the nearest rollTurns*360 degrees with a random direction),
   the pitch rate (angVel.z) and the target roll (spinAngle), and switches the
   racer to the crash handler RacerCrashPhysics. See also RacerStartFlip. */
void RacerStartRoll(Racer *racer, s32 rollTurns, s32 pitchTurns)
{
    struct RacerBody *obj = racer->body;
    float strength;
    float min;
    float v;
    float ang;
    s32 i;
    s32 player;

    if (racer->vel.y > 0.0f) {
        strength = (racer->vel.y + racer->vel.y) * 1.21212113f;
    } else {
        strength = 0.0f;
    }
    min = gFltMaxRoll;
    for (i = 0; i < 4; i++) {
        v = racer->wheel[i].worldPos.y - racer->wheel[i].groundHeight;
        if (v < min) {
            min = v;
        }
    }
    v = 0.0f;
    while (v < min) {
        strength += 1.0f;
        v += 0.825000048f;
        min -= v;
    }
    strength = FloatRecipSafe(strength - 20.0f);
    ang = (obj->angle[0] - obj->chassisAngle[0]) * 8.381903e-8f;
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang += rollTurns * v * 360.0f;
    if (ang < 0.0f) {
        ang += 22.5f;
    } else {
        ang -= 22.5f;
    }
    racer->angVel.x = ang * 0.017453292f * strength;
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang = obj->angle[2] * -0.75f * 1.4629181e-9f;
    racer->angVel.z = (ang + pitchTurns * v * 2.0f * 3.1415927f) * strength;
    racer->spinAngle = -((rollTurns - 1) * 360.0f);
    racer->physicsFunc = RacerCrashPhysics;
    racer->flags |= 0x20;
    if (racer->flags & 2) {
        player = RacerPlayerIndex(racer);
        if (gCameraMode[player] == 0) {
            TaskCreateRaw(CameraMode1Task, 0xC00)[5] = player;
        }
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
