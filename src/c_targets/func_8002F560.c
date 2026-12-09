/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u8 unk0[0x19];
    u8 unk19;
} Obj;

typedef struct {
    u8 unk0[0x14];
    Obj *obj;
    u32 unk18;
    u32 unk1C;
    u32 section;
    u32 unk24;
    u32 unk28;
    float unk2C;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern float RandSigned(void);
extern void ObjHoverRunWait(void);

void ObjHoverRunTask(void)
{
    gCurrentTask->unk18 = 0;
    gCurrentTask->section = gCurrentTask->obj->unk19;
    gCurrentTask->unk2C = (RandSigned() * 0.5f + 1.25f) * -46.933334f;
    gCurrentTask->unk24 = 0;
    gCurrentTask->unk28 = -1;
    gCurrentTask->unk1C = 0;
    TaskSetNext((u32)ObjHoverRunWait, 0);
}
