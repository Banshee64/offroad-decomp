/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u8 unk0[0x8];
    s32 unk8;
    u8 unkC[0x30 - 0xC];
    float pos[3];
} Obj;

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x14 - 0x8];
    Obj *obj;
    u32 section;
    u8 unk1C[0x24 - 0x1C];
    float speed;
    s32 timer;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 ObjFindTagged(s32, s32);
extern void ObjRiseReset(void);

void ObjRiseStep(void)
{
    s32 remaining = gCurrentTask->timer - gFrameTicks;
    s32 value;

    gCurrentTask->timer = remaining;
    if (remaining <= 0) {
        TaskSetNext((u32)ObjRiseReset, 0);
        return;
    }
    gCurrentTask->obj->pos[1] += (float)gFrameTicks * gCurrentTask->speed;
    value = gCurrentTask->obj->unk8;
    if (value >= 0) {
        gCurrentTask->obj->unk8 = ObjFindTagged(value, gCurrentTask->section);
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
