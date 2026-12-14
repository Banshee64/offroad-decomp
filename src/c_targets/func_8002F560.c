/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjHoverCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern float RandSigned(void);
extern void ObjHoverRunWait(void);

/* Hover-run setup: run distance 0, section from the tag, speed -46.9 * (1.25 +- 0.5
   random), no ground hit or sound; then ObjHoverRunWait. */
void ObjHoverRunTask(void)
{
    gCurrentTask->dist = 0;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->speed = (RandSigned() * 0.5f + 1.25f) * -46.933334f;
    gCurrentTask->groundHit = 0;
    gCurrentTask->groundKey = -1;
    gCurrentTask->sound = 0;
    TaskSetNext((u32)ObjHoverRunWait, 0);
}
