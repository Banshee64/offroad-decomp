/* kmc-flags: -g */
#include "offroad_object.h"
extern float RandSignedA(void);
extern void ObjRiseDelay(void);

/* Put the object back at its point's height with no ground slot, pick a rise speed
   of 31.29 +- 50% and a 1-tick delay, then ObjRiseDelay. */
void ObjRiseReset(void)
{
    float speed;

    TASK_CTX(ObjRiseCtx)->obj->pos.y = TASK_CTX(ObjRiseCtx)->points[TASK_CTX(ObjRiseCtx)->idx].pos.y;
    TASK_CTX(ObjRiseCtx)->obj->slot = 0;
    speed = (RandSignedA() * 0.5f + 1.0f) * 31.288889f;
    TASK_CTX(ObjRiseCtx)->timer = 1;
    TASK_CTX(ObjRiseCtx)->speed = speed;
    TaskSetNext((u32)ObjRiseDelay, 0);
}
