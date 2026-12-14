/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern float RandSignedA(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjRiseDelay(void);

/* Put the object back at its point's height with no ground slot, pick a rise speed
   of 31.29 +- 50% and a 1-tick delay, then ObjRiseDelay. */
void ObjRiseReset(void)
{
    float speed;

    gCurrentTask->obj->pos.y = gCurrentTask->points[gCurrentTask->idx].pos.y;
    gCurrentTask->obj->slot = 0;
    speed = (RandSignedA() * 0.5f + 1.0f) * 31.288889f;
    gCurrentTask->timer = 1;
    gCurrentTask->speed = speed;
    TaskSetNext((u32)ObjRiseDelay, 0);
}
