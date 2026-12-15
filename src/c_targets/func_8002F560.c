/* kmc-flags: -g */
#include "offroad_object.h"

extern float RandSigned(void);
extern void ObjHoverRunWait(void);

/* Hover-run setup: run distance 0, section from the tag, speed -46.9 * (1.25 +- 0.5
   random), no ground hit or sound; then ObjHoverRunWait. */
void ObjHoverRunTask(void)
{
    TASK_CTX(ObjHoverCtx)->dist = 0;
    TASK_CTX(ObjHoverCtx)->section = OBJ_SECTION(TASK_CTX(ObjHoverCtx)->obj);
    TASK_CTX(ObjHoverCtx)->speed = (RandSigned() * 0.5f + 1.25f) * -46.933334f;
    TASK_CTX(ObjHoverCtx)->groundHit = 0;
    TASK_CTX(ObjHoverCtx)->groundKey = -1;
    TASK_CTX(ObjHoverCtx)->sound = 0;
    TaskSetNext((u32)ObjHoverRunWait, 0);
}
