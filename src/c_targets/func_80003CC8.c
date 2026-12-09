/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 pad4[0x7C - 0x4];
    Vec3f vel;
    u8 pad88[0xA0 - 0x88];
    Vec3f angVel;
    u8 padAC[0x110 - 0xAC];
    float unk110;
    u8 pad114[0x2F4 - 0x114];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u8 pad0[0x14];
    s32 player;
} Task;

extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(Racer *);
extern Task *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode1Task(void);

void func_80003CC8(Racer *racer)
{
    s32 value = RacerPlayerIndex();
    float angle;

    racer->flags |= 0x10;
    angle = RacerTrackHeadingDiff(racer);
    racer->unk110 = angle;
    if (angle < 0.0f) {
        racer->angVel.y = -0.36f;
        racer->unk110 = angle + 360.0f;
    } else {
        racer->angVel.y = 0.36f;
        racer->unk110 = 360.0f - angle;
    }
    if (racer->flags & 0x800) {
        racer->vel.x *= -0.25f;
        racer->vel.z *= -0.25f;
    }
    if (racer->flags & 2) {
        Task *task = TaskCreateRaw(CameraMode1Task, 0xC00);

        task->player = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
