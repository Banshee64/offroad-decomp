/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 pad4[0xA0 - 0x4];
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
extern void CameraMode4Task(void);

void RacerStartSpinOut(Racer *racer, s32 lap)
{
    s32 value = RacerPlayerIndex();
    float angle;

    racer->flags |= 0x10;
    angle = RacerTrackHeadingDiff(racer);
    racer->unk110 = angle;
    if ((racer->angVel.y < 0.0f) != (angle < 0.0f)) {
        float magnitude = angle;

        if (angle < 0.0f) {
            magnitude = -angle;
        }
        racer->unk110 = magnitude;
    } else {
        if (!(angle < 0.0f)) {
            angle = -angle;
        }
        racer->unk110 = angle;
    }
    racer->unk110 -= (float)(lap - 1) * 360.0f;
    if (racer->flags & 2) {
        Task *task = TaskCreateRaw(CameraMode4Task, 0xC00);

        task->player = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
