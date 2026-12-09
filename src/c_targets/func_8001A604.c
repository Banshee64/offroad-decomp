/* kmc-flags: -g */
#include "offroad_types.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

typedef struct {
    float unk0;
    u8 pad4[0x20 - 4];
    float unk20;
    u8 pad24[0x68 - 0x24];
} Wheel; /* 0x68 bytes */

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x3C];
    s32 rotX;
    u8 pad40[0x4];
    s32 rotZ;
    u8 pad48[0x98];
    s32 unkE0;
}; /* 0xE4 bytes */

typedef struct Player Player;
struct Player {
    u32 flags;
    u8 pad4[0xC];
    Obj *obj;
    void *callback;
    u8 pad18[0x68];
    float velY;
    u8 pad84[0x1C];
    float angVelX;
    u8 padA4[0x4];
    float angVelZ;
    u8 padAC[0x64];
    float unk110;
    u8 pad114[0x1E0];
}; /* 0x2F4 bytes */

#define WHEEL(p, i) ((Wheel *)((u8 *)(p) + 0x138) + (i))

extern float gFltMaxFlip;
extern s32 gAnnouncerEvents;
extern u32 gPadEnableMask;
extern s32 gCameraMode[];
extern float FloatRecipSafe(float);
extern float RandSigned(void);
extern s32 RacerPlayerIndex(Player *);
extern u32 *TaskCreateRaw(void (*)(void), u32);
extern void RacerCrashPhysics(void), CameraMode1Task(void);

/* Crash setup (flipping variant): like RacerStartRoll, derives a tumble
   strength k from speed (unk80) and wheel sink, sets the roll rate toward
   the nearest a*360 degrees (unkA0), a randomly signed pitch rate (unkA8)
   and the target roll (unk110), then switches the player to the crash
   handler RacerCrashPhysics and, for human players, starts CameraMode1Task. */
void RacerStartFlip(Player *p, s32 a, s32 b)
{
    Obj *obj = p->obj;
    float k;
    float min;
    float v;
    float ang;
    s32 i;
    s32 pad;

    if (p->velY > 0.0f) {
        k = (p->velY + p->velY) * 1.21212113f;
    } else {
        k = 0.0f;
    }
    min = gFltMaxFlip;
    for (i = 0; i < 4; i++) {
        v = WHEEL(p, i)->unk0 - WHEEL(p, i)->unk20;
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
    p->angVelX = ang * 0.017453292f * k;
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang = obj->rotZ * -0.75f * 1.4629181e-9f;
    p->angVelZ = (ang + b * v * 2.0f * 3.1415927f) * k;
    if (a >= 0) {
        p->unk110 = -((a - 1) * 360.0f);
    } else {
        p->unk110 = -((-a - 1) * 360.0f);
    }
    p->callback = RacerCrashPhysics;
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
