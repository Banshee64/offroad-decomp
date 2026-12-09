/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18;
    u8 unk19;
    u8 unk1A[0x3C - 0x1A];
    u32 angle[3];
} Obj;

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x14 - 0x8];
    Obj *obj;
    u32 unk18;
    float unk1C;
    u32 timer;
    u32 unk24;
    u32 unk28;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderDone;
extern void ObjToppleDelay(void);

void ObjToppleTask(void)
{
    if (gPathLeaderDone != 0) {
        Obj *object = gCurrentTask->obj;

        object->flags &= ~0x11;
        gCurrentTask->unk24 = gCurrentTask->obj->unk19;
        gCurrentTask->unk18 = 0;
        gCurrentTask->unk1C = (s32)gCurrentTask->obj->angle[0];
        gCurrentTask->unk28 = 0;
        gCurrentTask->timer = 58;
        TaskSetNext((u32)ObjToppleDelay, 1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
