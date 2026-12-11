/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern float RandSignedA(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjRiseDelay(void);

void ObjRiseReset(void)
{
    float t;

    gCurrentTask->obj->pos.y = gCurrentTask->points[gCurrentTask->idx].pos.y;
    gCurrentTask->obj->slot = 0;
    t = (RandSignedA() * 0.5f + 1.0f) * 31.288889f;
    gCurrentTask->timer = 1;
    gCurrentTask->speed = t;
    TaskSetNext((u32)ObjRiseDelay, 0);
}
