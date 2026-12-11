/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjHoverCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern float RandSigned(void);
extern void ObjHoverRunWait(void);

void ObjHoverRunTask(void)
{
    gCurrentTask->unk18 = 0;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->speed = (RandSigned() * 0.5f + 1.25f) * -46.933334f;
    gCurrentTask->groundHit = 0;
    gCurrentTask->groundKey = -1;
    gCurrentTask->unk1C = 0;
    TaskSetNext((u32)ObjHoverRunWait, 0);
}
