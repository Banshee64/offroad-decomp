/* kmc-flags: -g */
#include "offroad_racer.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

struct RacerBody {
    u8 pad0[0x3C];
    s32 rotX;
    u8 pad40[0x4];
    s32 rotZ;
    u8 pad48[0x98];
    s32 unkE0;
}; /* 0xE4 bytes */

extern float gFltMaxFlip;
extern s32 gAnnouncerEvents;
extern u32 gPadEnableMask;
extern s32 gCameraMode[];
extern float FloatRecipSafe(float);
extern float RandSigned(void);
extern s32 RacerPlayerIndex(Racer *);
extern u32 *TaskCreateRaw(void (*)(void), u32);
extern void RacerCrashPhysics(Racer *), CameraMode1Task(void);

/* Crash setup (flipping variant): like RacerStartRoll, derives a tumble
   strength k from vertical speed (vel.y) and wheel sink, sets the roll rate toward
   the nearest a*360 degrees (angVel.x), a randomly signed pitch rate (angVel.z)
   and the target roll (unk110), then switches the racer to the crash
   handler RacerCrashPhysics and, for human racers, starts CameraMode1Task. */
void RacerStartFlip(Racer *p, s32 a, s32 b)
{
    struct RacerBody *obj = p->body;
    float k;
    float min;
    float v;
    float ang;
    s32 i;
    s32 pad;

    if (p->vel.y > 0.0f) {
        k = (p->vel.y + p->vel.y) * 1.21212113f;
    } else {
        k = 0.0f;
    }
    min = gFltMaxFlip;
    for (i = 0; i < 4; i++) {
        v = p->wheel[i].worldPos.y - p->wheel[i].groundHeight;
        if (v < min) {
            min = v;
        }
    }
    v = 0.0f;
    while (v < min) {
        k += 1.0f;
        v += 0.825000048f;
        min -= v;
    }
    k = FloatRecipSafe(k - 20.0f);
    ang = (obj->rotX - obj->unkE0) * 8.381903e-8f;
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    ang += a * 360.0f;
    if (ang < 0.0f) {
        ang += 22.5f;
    } else {
        ang -= 22.5f;
    }
    p->angVel.x = ang * 0.017453292f * k;
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang = obj->rotZ * -0.75f * 1.4629181e-9f;
    p->angVel.z = (ang + b * v * 2.0f * 3.1415927f) * k;
    if (a >= 0) {
        p->unk110 = -((a - 1) * 360.0f);
    } else {
        p->unk110 = -((-a - 1) * 360.0f);
    }
    p->physicsFunc = RacerCrashPhysics;
    p->flags |= 0x20;
    if (p->flags & 2) {
        pad = RacerPlayerIndex(p);
        gAnnouncerEvents |= 0x2000;
        if (gCameraMode[pad] == 0) {
            TaskCreateRaw(CameraMode1Task, 0xC00)[5] = pad;
        }
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
